#include "stripe.h"
#include "class/datakart.h"
#include "class/tuser.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minCurl/mincurl.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/mustache/extra.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QMessageAuthenticationCode>
#include <QUrl>
#include <cstdio>
#include <cstdlib>
#include <fstream>

using namespace std;
extern DB* mainDB;

namespace {

string paddleApiRoot() {
	if (conf().paddle.environment == "production") {
		return "https://api.paddle.com";
	}
	return "https://sandbox-api.paddle.com";
}

string jsonText(const bj::value* value) {
	if (value == nullptr || value->is_null()) {
		return {};
	}
	if (value->is_string()) {
		return string(asString(value->as_string()));
	}
	if (value->is_int64()) {
		return std::to_string(value->as_int64());
	}
	if (value->is_uint64()) {
		return std::to_string(value->as_uint64());
	}
	return {};
}

i64 paddleUnix(const bj::value* value) {
	auto text = jsonText(value);
	if (text.empty()) {
		return 0;
	}
	auto when = QString::fromStdString(text);
	auto dot  = when.indexOf('.');
	if (dot > 0) {
		auto zone = when.indexOf('Z', dot);
		if (zone < 0) {
			zone = when.indexOf('+', dot);
		}
		if (zone < 0) {
			zone = when.indexOf('-', dot + 1);
		}
		if (zone > dot) {
			when = when.left(dot) + when.mid(zone);
		}
	}
	auto parsed = QDateTime::fromString(when, Qt::ISODate);
	if (!parsed.isValid()) {
		return 0;
	}
	return parsed.toSecsSinceEpoch();
}

bool sameBytes(const QByteArray& left, const QByteArray& right) {
	if (left.size() != right.size()) {
		return false;
	}
	unsigned char diff = 0;
	for (qsizetype i = 0; i < left.size(); ++i) {
		diff |= static_cast<unsigned char>(left.at(i) ^ right.at(i));
	}
	return diff == 0;
}

bool paddleSignatureOk(const PMFCGI& status) {
	const auto& secret = conf().paddle.webhookSecret;
	if (secret.empty()) {
		return false;
	}
	auto header = status.headers.find("paddle-signature");
	if (header == status.headers.end()) {
		return false;
	}
	QString ts;
	QString h1;
	const auto parts = QString(header->second).split(';');
	for (const auto& part : parts) {
		const auto cut = part.indexOf('=');
		if (cut < 1) {
			continue;
		}
		const auto key = part.left(cut).trimmed();
		const auto val = part.mid(cut + 1).trimmed();
		if (key == "ts") {
			ts = val;
		} else if (key == "h1") {
			h1 = val;
		}
	}
	if (ts.isEmpty() || h1.isEmpty()) {
		return false;
	}
	bool ok        = false;
	const auto stamped = ts.toLongLong(&ok);
	if (!ok) {
		return false;
	}
	const auto now = QDateTime::currentSecsSinceEpoch();
	if (std::llabs(now - stamped) > 300) {
		return false;
	}
	const auto payload = ts.toUtf8() + ":" + QByteArray::fromStdString(status.body);
	const auto mac     = QMessageAuthenticationCode::hash(payload, QByteArray::fromStdString(secret), QCryptographicHash::Sha256).toHex();
	return sameBytes(mac, h1.toUtf8().toLower());
}

string paddleErrorDetail(const bj::value& json) {
	if (!json.is_object()) {
		return {};
	}
	auto err = json.as_object().if_contains("error");
	if (err == nullptr || !err->is_object()) {
		return {};
	}
	return jsonText(err->as_object().if_contains("detail"));
}

struct PaddleCall {
	bool      ok   = false;
	long      http = 0;
	bj::value json;
	string    error;
};

PaddleCall paddleCall(const string& method, const string& path, const string& body) {
	PaddleCall out;
	if (conf().paddle.apiKey.empty()) {
		out.error = "Paddle API key is not set.";
		return out;
	}
	CurlKeeper curl;
	curl.header.add(QByteArray("Authorization: Bearer ") + QByteArray::fromStdString(conf().paddle.apiKey));
	curl.header.add("Content-Type: application/json");
	const auto url = paddleApiRoot() + path;
	CurlCallResult res;
	if (method == "POST") {
		res = urlPostContent(url, QByteArray::fromStdString(body), true, curl);
	} else {
		res = urlGetContent2(url, true, curl);
	}
	out.http    = res.httpCode;
	auto parsed = parseJson(res.result.toStdString(), false);
	if (!parsed.failed()) {
		out.json = std::move(parsed.json);
	}
	if (res.httpCode >= 200 && res.httpCode < 300 && !parsed.failed()) {
		out.ok = true;
		return out;
	}
	out.error = paddleErrorDetail(out.json);
	if (out.error.empty()) {
		out.error = "Paddle request failed (" + std::to_string(out.http) + ").";
	}
	return out;
}

bool loadPaddleUser(const bj::object& data, TUser& user) {
	if (auto custom = data.if_contains("custom_data"); custom && custom->is_object()) {
		if (auto idValue = custom->as_object().if_contains("userId"); idValue) {
			bool ok  = false;
			auto id  = QString::fromStdString(jsonText(idValue)).toULongLong(&ok);
			if (ok && id > 0 && user.loadFromId(id) == ErrorCode::ok) {
				return true;
			}
		}
	}
	string sub = jsonText(data.if_contains("subscription_id"));
	if (sub.rfind("sub_", 0) != 0) {
		auto id = jsonText(data.if_contains("id"));
		if (id.rfind("sub_", 0) == 0) {
			sub = id;
		} else {
			sub.clear();
		}
	}
	if (!sub.empty()) {
		SqlComposer sql(mainDB);
		sql.setTable("user");
		sql.where->push("stripeSubscriptionId", sub);
		auto row = mainDB->queryCacheLine2(sql.composeSelectAll(), 0, false);
		if (!row.empty()) {
			user.fromRow(row);
			return true;
		}
	}
	auto customer = jsonText(data.if_contains("customer_id"));
	if (!customer.empty()) {
		SqlComposer sql(mainDB);
		sql.setTable("user");
		sql.where->push("stripeCustomerId", customer);
		auto row = mainDB->queryCacheLine2(sql.composeSelectAll(), 0, false);
		if (!row.empty()) {
			user.fromRow(row);
			return true;
		}
	}
	return false;
}

void recordPaddlePayment(const TUser& user, const bj::object& data, bool paid) {
	auto paymentId = jsonText(data.if_contains("id"));
	if (paymentId.rfind("txn_", 0) != 0) {
		return;
	}
	SqlComposer existing(mainDB);
	existing.setTable("payments");
	existing.where->push("paymentId", paymentId);
	if (!mainDB->queryCacheLine2(existing.composeSelectAll(), 0, false).empty()) {
		return;
	}
	double amount = 0;
	if (auto details = data.if_contains("details"); details && details->is_object()) {
		if (auto totals = details->as_object().if_contains("totals"); totals && totals->is_object()) {
			auto total = totals->as_object().if_contains("grand_total");
			if (total == nullptr) {
				total = totals->as_object().if_contains("total");
			}
			auto text = jsonText(total);
			if (!text.empty()) {
				amount = std::strtod(text.c_str(), nullptr);
				if (text.find('.') == string::npos) {
					amount /= 100.0;
				}
			}
		}
	}
	SqlComposer insert(mainDB);
	insert.setTable("payments");
	insert.push("userId", user.getId());
	insert.push("paymentId", paymentId);
	insert.push("amount", amount);
	insert.push("ts", QDateTime::currentSecsSinceEpoch());
	insert.push("status", paid ? "complete" : "failed");
	insert.push("response", "");
	mainDB->query(insert.composeInsert());
}

void writePaddleSubscription(TUser& user, const bj::object& data) {
	auto id = jsonText(data.if_contains("id"));
	if (id.rfind("sub_", 0) == 0) {
		user.setStripeSubscriptionId(id);
	}
	auto customer = jsonText(data.if_contains("customer_id"));
	if (!customer.empty()) {
		user.setStripeCustomerId(customer);
	}
	auto status = jsonText(data.if_contains("status"));
	i64  until  = 0;
	if (auto period = data.if_contains("current_billing_period"); period && period->is_object()) {
		until = paddleUnix(period->as_object().if_contains("ends_at"));
	}
	if (until == 0) {
		until = paddleUnix(data.if_contains("next_billed_at"));
	}
	if (status == "active" || status == "trialing") {
		user.setStripeSubscriptionStatus(StripeSubscription::active);
		if (until > 0) {
			user.setSubscriptionValidUntil(until);
		}
	} else if (status == "canceled" || status == "paused") {
		user.setStripeSubscriptionStatus(StripeSubscription::notActive);
		if (until > static_cast<i64>(user.getSubscriptionValidUntil())) {
			user.setSubscriptionValidUntil(until);
		}
	} else if (until > static_cast<i64>(user.getSubscriptionValidUntil())) {
		user.setSubscriptionValidUntil(until);
	}
}

void applyPaddleEvent(const string& event, const bj::object& data) {
	TUser user;
	if (!loadPaddleUser(data, user)) {
		return;
	}
	if (event.rfind("subscription.", 0) == 0) {
		writePaddleSubscription(user, data);
		return;
	}
	if (event != "transaction.completed" && event != "transaction.paid" && event != "transaction.payment_failed") {
		return;
	}
	const bool paid = event != "transaction.payment_failed";
	auto       sub  = jsonText(data.if_contains("subscription_id"));
	if (sub.rfind("sub_", 0) == 0) {
		user.setStripeSubscriptionId(sub);
	}
	auto customer = jsonText(data.if_contains("customer_id"));
	if (!customer.empty()) {
		user.setStripeCustomerId(customer);
	}
	if (paid) {
		user.setStripeSubscriptionStatus(StripeSubscription::active);
		i64 until = 0;
		if (auto period = data.if_contains("billing_period"); period && period->is_object()) {
			until = paddleUnix(period->as_object().if_contains("ends_at"));
		}
		if (until == 0) {
			until = QDateTime::currentSecsSinceEpoch() + 32LL * 24 * 3600;
		}
		if (until > static_cast<i64>(user.getSubscriptionValidUntil())) {
			user.setSubscriptionValidUntil(until);
		}
	}
	recordPaddlePayment(user, data, paid);
}

const bj::object* paddleSubscription(const bj::value& json, bj::object& holder) {
	if (!json.is_object()) {
		return nullptr;
	}
	auto data = json.as_object().if_contains("data");
	if (data == nullptr) {
		return nullptr;
	}
	if (data->is_object()) {
		holder = data->as_object();
		return &holder;
	}
	if (!data->is_array()) {
		return nullptr;
	}
	const bj::object* chosen = nullptr;
	for (const auto& item : data->as_array()) {
		if (!item.is_object()) {
			continue;
		}
		holder         = item.as_object();
		chosen         = &holder;
		auto status    = jsonText(holder.if_contains("status"));
		if (status == "active" || status == "trialing" || status == "past_due") {
			return chosen;
		}
	}
	return chosen;
}

StripeSubscription refreshFromPaddle(TUser& user, string& error) {
	if (conf().paddle.apiKey.empty()) {
		error = "Paddle API key is not set.";
		if (user.isSubscriptionActive()) {
			return StripeSubscription::active;
		}
		if (user.storedSubscriptionId().empty() && user.storedCustomerId().empty()) {
			return StripeSubscription::userNotFound;
		}
		return StripeSubscription::notActive;
	}
	string     sub = user.storedSubscriptionId();
	PaddleCall call;
	if (sub.rfind("sub_", 0) == 0) {
		call = paddleCall("GET", "/subscriptions/" + sub, {});
	} else {
		string customer = user.storedCustomerId();
		if (customer.rfind("ctm_", 0) != 0) {
			auto email = QUrl::toPercentEncoding(user.getEmail()).toStdString();
			auto found = paddleCall("GET", "/customers?email=" + email, {});
			if (!found.ok) {
				error = found.error;
				return StripeSubscription::error;
			}
			if (found.json.is_object()) {
				auto data = found.json.as_object().if_contains("data");
				if (data != nullptr && data->is_array()) {
					for (const auto& item : data->as_array()) {
						if (!item.is_object()) {
							continue;
						}
						auto id = jsonText(item.as_object().if_contains("id"));
						if (id.rfind("ctm_", 0) == 0) {
							customer = id;
							break;
						}
					}
				}
			}
			if (customer.rfind("ctm_", 0) != 0) {
				customer.clear();
			}
		}
		if (customer.empty()) {
			error = "No Paddle customer for this account.";
			return StripeSubscription::userNotFound;
		}
		call = paddleCall("GET", "/subscriptions?customer_id=" + customer + "&order_by=id[DESC]&per_page=10", {});
	}
	if (!call.ok) {
		error = call.error;
		return StripeSubscription::error;
	}
	bj::object holder;
	auto       subscription = paddleSubscription(call.json, holder);
	if (subscription == nullptr) {
		error = "No Paddle subscription for this account.";
		return StripeSubscription::subscriptionNotFound;
	}
	writePaddleSubscription(user, *subscription);
	auto status = jsonText(subscription->if_contains("status"));
	if (status == "active" || status == "trialing") {
		return StripeSubscription::active;
	}
	return StripeSubscription::notActive;
}

bool manageWithPaddle(const TUser& user) {
	if (!conf().paddle.apiKey.empty()) {
		return true;
	}
	return user.storedCustomerId().rfind("ctm_", 0) == 0;
}

const int investorTotal = 100000;
const int investorPrice = 1000;
const char* investorFile = "/srv/www/loupi/content/loom-private/investor-spaces.json";

string htmlEscape(string_view in) {
	string out;
	for (char ch : in) {
		switch (ch) {
		case '&':
			out += "&amp;";
			break;
		case '<':
			out += "&lt;";
			break;
		case '>':
			out += "&gt;";
			break;
		default:
			out += ch;
			break;
		}
	}
	return out;
}

string thousands(int value) {
	string digits = to_string(value < 0 ? 0 : value);
	string out;
	for (size_t i = 0; i < digits.size(); ++i) {
		if (i > 0 && (digits.size() - i) % 3 == 0) {
			out += ',';
		}
		out += digits[i];
	}
	return out;
}

struct InvestorBook {
	bj::array holders;
	int       left = investorTotal;
};

InvestorBook loadInvestorSpaces() {
	InvestorBook book;
	ifstream     in(investorFile);
	if (!in) {
		return book;
	}
	string raw((istreambuf_iterator<char>(in)), istreambuf_iterator<char>());
	bj::value value;
	try {
		value = bj::parse(raw);
	} catch (const std::exception&) {
		return book;
	}
	if (!value.is_object()) {
		return book;
	}
	if (auto holders = value.as_object().if_contains("holders"); holders && holders->is_array()) {
		book.holders = holders->as_array();
	}
	int sold = static_cast<int>(book.holders.size());
	if (sold > investorTotal) {
		sold = investorTotal;
	}
	book.left = investorTotal - sold;
	return book;
}

string investorNote(const InvestorBook& book) {
	return "There are " + thousands(investorTotal) + " investor spaces. Each space costs €" + thousands(investorPrice) + ". You have to be a subscriber to buy one. " + thousands(book.left) + " spaces left.";
}

bool saveInvestorSpaces(const bj::array& holders) {
	string json = "{\n  \"total\": " + to_string(investorTotal) + ",\n  \"priceEuros\": " + to_string(investorPrice) + ",\n  \"holders\": [\n";
	bool   first = true;
	for (auto& holder : holders) {
		if (!holder.is_object()) {
			continue;
		}
		auto id = jsonText(holder.as_object().if_contains("userId"));
		auto at = jsonText(holder.as_object().if_contains("at"));
		if (id.empty() || at.empty()) {
			continue;
		}
		if (!first) {
			json += ",\n";
		}
		first = false;
		json += "    {\"userId\": " + id + ", \"at\": \"" + at + "\"}";
	}
	json += "\n  ]\n}\n";
	string   temp = string(investorFile) + ".tmp";
	ofstream file(temp, ios::trunc);
	if (!file) {
		return false;
	}
	file << json;
	file.close();
	if (std::rename(temp.c_str(), investorFile) != 0) {
		std::remove(temp.c_str());
		return false;
	}
	return true;
}

bool recordInvestorSpace(u64 userId, string& error) {
	auto book = loadInvestorSpaces();
	if (book.left <= 0) {
		error = "No investor spaces left.";
		return false;
	}
	bj::object holder;
	holder["userId"] = userId;
	holder["at"]     = QDateTime::currentDateTimeUtc().toString(Qt::ISODate).toStdString();
	book.holders.push_back(bj::value(holder));
	if (!saveInvestorSpaces(book.holders)) {
		error = "The space list could not be saved.";
		return false;
	}
	return true;
}

string investorBuy(bool subscriber, int left, const string& error) {
	string html;
	if (!error.empty()) {
		html += "<p class=\"paddle-note\">" + htmlEscape(error) + "</p>";
	}
	if (!subscriber || left <= 0) {
		return html;
	}
	html += "<form method=\"post\" action=\"/enableSubscription\">";
	html += "<input type=\"hidden\" name=\"op\" value=\"buy_space\">";
	html += "<button type=\"submit\" class=\"fade-button button\">Buy a space — €1,000</button>";
	html += "</form>";
	return html;
}

} // namespace

void enableSubscription(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	string buyError;
	if (auto op = status.post.get("op"); op && op.val->trimmed() == "buy_space") {
		if (!dk().user->isSubscriptionActive()) {
			buyError = "You have to be a subscriber to buy an investor space.";
		} else {
			string saved;
			if (recordInvestorSpace(dk().user->getId(), saved)) {
				payload.redirect("/enableSubscription");
				return;
			}
			buyError = saved;
		}
	}
	auto book = loadInvestorSpaces();
	bool subscriber = dk().user->isSubscriptionActive();
	Stripe s;
	if (dk().user->getStripeCustomerId().empty()) {
		if (s.hasActiveSubscription(*dk().user).status == StripeSubscription::Status::active) {
			userAuditTrail("user tried enabling again subscription!", ErrorCode::invalidState);
			payload.statusCode = 200;
			payload.html       = "<p>You already have an active subscription.</p><p>" + htmlEscape(investorNote(book)) + "</p>" + investorBuy(true, book.left, buyError);
			return;
		}
	}

	bj::object json;
	json["DEFAULT_HEADER"]        = defaultHeader();
	json["BASE_PATH"]             = conf().http.basePath;
	json["USER_EMAIL"]            = dk().user->getEmail().toStdString();
	json["PADDLE_CLIENT_TOKEN"]   = conf().paddle.clientToken;
	json["PADDLE_ENV"]            = conf().paddle.environment;
	json["PADDLE_MONTHLY_PRICE"]  = conf().paddle.monthlyPriceId;
	json["PADDLE_YEARLY_PRICE"]   = conf().paddle.yearlyPriceId;
	json["USER_ID"]               = std::to_string(dk().user->getId());
	json["INVESTOR_NOTE"]         = investorNote(book);
	json["INVESTOR_BUY"]          = investorBuy(subscriber, book.left, buyError);

	(void)status;
	payload.statusCode = 200;
	if (conf().devel.useTestSubscription) {
		payload.html = mustache("pages/enableSubscriptionTEST.html"_p, json);
	} else {
		payload.html = mustache("pages/enableSubscription.html"_p, json);
	}
}

string Stripe::stripeCustomerIdFetch(const TUser* user) {
	// Replace with your Stripe secret key
	CurlKeeper curl;
	curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());
	auto postData = "email=" + user->getEmail();

	auto getCustomerUrl = "https://api.stripe.com/v1/customers?" + postData;
	auto res            = urlGetContent2(getCustomerUrl, true, curl);
	saveResponse(res.result, user->getId(), "hasActiveSubscription");
	auto json = parseJson(res.result.toStdString(), false).json;

	auto                      ptr = "/data/0/id";
	boost::system::error_code ec;
	if (auto val = json.find_pointer(ptr, ec); !val) {
		return {};
	} else {
		auto s = val->as_string();
		return std::string(s.data(), s.size());
	}
}

StripeSubscription Stripe::hasActiveSubscription(TUser& user) {
	if (manageWithPaddle(user)) {
		auto result = refreshFromPaddle(user, error);
		state       = result;
		return result;
	}
	if (user.storedCustomerId().empty() && user.isSubscriptionActive()) {
		state = StripeSubscription::active;
		return state;
	}
	bj::value      json;
	string         subscriptionUrl;
	CurlCallResult res;
	{
		// Step 1: Find customer by email
		auto customerId = user.getStripeCustomerId();
		if (customerId.empty()) {
			return StripeSubscription::userNotFound;
		}

		// Step 2: Check subscriptions for the customer
		CurlKeeper curl;
		curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());
		subscriptionUrl = "https://api.stripe.com/v1/subscriptions?customer=" + customerId;
		res             = urlGetContent2(subscriptionUrl, false, curl);

		json = parseJson(res.result.toStdString(), true).json;
		saveResponse(res.result, user.getId(), "hasActiveSubscription");
	}

	boost::system::error_code ec;
	bj::value *               data, *sub, *subId, *statusPtr;
	//For the moment we assume a user has ONLY one active subscription
	if (data = json.find_pointer("/data", ec); !data) {
		return StripeSubscription::subscriptionNotFound;
	}
	if (!data->is_array() || data->as_array().empty()) {
		return StripeSubscription::subscriptionNotFound;
	}

	sub = &data->as_array()[0];

	if (subId = sub->find_pointer("/id", ec); !subId) {
		//should not happen ?
		qCritical() << F16(R"(
mangled response for stripe, impossible to find the id for the subscription!
json path is /data/0/id
requested {}
got {}
)",
		                   subscriptionUrl, res.result);
		return StripeSubscription::subscriptionNotFound;
	} else {
		user.setStripeSubscriptionId(asString(subId->as_string()));
	}

	if (statusPtr = sub->find_pointer("/status", ec); !statusPtr) {
		qCritical() << F16(R"(
mangled response for stripe, impossible to find the status for the subscription!
json path is /data/0/status
requested {}
got {}
)",
		                   subscriptionUrl, res.result);
		return StripeSubscription::subscriptionNotFound;
	} else {
		if (statusPtr->as_string() == "active") {
			user.setStripeSubscriptionStatus(StripeSubscription::Status::active);
			if (auto end = sub->find_pointer("/current_period_end", ec); end) {
				auto current_period_end = end->to_number<uint>();
				user.setSubscriptionValidUntil(current_period_end);
			} else {
				auto current_period_end = QDateTime::currentSecsSinceEpoch();
				user.setSubscriptionValidUntil(current_period_end);
				//this should not happen! record an error or something !
				qCritical() << F16("for user {} current_period_end not found", user.getEmail());
			}
			return StripeSubscription::active; // Active subscription found
		}
		return StripeSubscription::notActive;
	}
}

u32 Stripe::getNextInvoiceTs(TUser* user) {
	if (manageWithPaddle(*user)) {
		auto result = refreshFromPaddle(*user, error);
		state       = result;
		if (conf().paddle.apiKey.empty()) {
			return 0;
		}
		auto sub = user->storedSubscriptionId();
		if (sub.rfind("sub_", 0) != 0) {
			return 0;
		}
		auto call = paddleCall("GET", "/subscriptions/" + sub, {});
		if (!call.ok || !call.json.is_object()) {
			error = call.error;
			state = StripeSubscription::error;
			return 0;
		}
		auto data = call.json.as_object().if_contains("data");
		if (data == nullptr || !data->is_object()) {
			state = StripeSubscription::subscriptionNotFound;
			return 0;
		}
		const auto& obj = data->as_object();
		if (auto change = obj.if_contains("scheduled_change"); change && change->is_object()) {
			if (jsonText(change->as_object().if_contains("action")) == "cancel") {
				state = StripeSubscription::rebillingNotActive;
				return 0;
			}
		}
		auto when = paddleUnix(obj.if_contains("next_billed_at"));
		if (when <= 0) {
			state = StripeSubscription::rebillingNotActive;
			return 0;
		}
		state = StripeSubscription::active;
		return static_cast<u32>(when);
	}
	auto customerId = user->getStripeCustomerId();
	if (customerId.empty()) {
		state = StripeSubscription::userNotFound;
		return 0;
	}
	CurlKeeper curl;
	curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());
	auto url = "https://api.stripe.com/v1/invoices/upcoming?customer=" + customerId;
	auto res = urlGetContent2(url, false, curl);

	saveResponse(res.result, user->getId(), "getNextInvoiceTs");

	auto json = parseJson(res.result.toStdString(), true).json;

	bj::value *               err, *code, *next;
	boost::system::error_code ec;

	if (next = json.find_pointer("/next_payment_attempt", ec), next) {
		state = StripeSubscription::active;
		return next->to_number<u32>();
	}

	if (err = json.find_pointer("/error", ec); !err) {
		state = StripeSubscription::error;
		return 0;
	}

	if (code = err->find_pointer("/code", ec); !code) {
		state = StripeSubscription::error;
		return 0;
	}

	if (code->as_string() == "invoice_upcoming_none") {
		state = StripeSubscription::rebillingNotActive;
		return 0;
	}
	return 0;
}

/*
void createCheckoutSession (){
    // (void)status;
    // (void)payload;
    auto name

    string key = "sk_test_REMOVED";

    CurlKeeper curl;
    curl_easy_setopt(curl, CURLOPT_USERPWD, key.c_str());

    QUrlQuery query;
    query.addQueryItem("email", dk().user->getEmail());
    query.addQueryItem("name", dk().user->getName());
    query.addQueryItem("address[line1]", "123 Main St");
    query.addQueryItem("address[city]", "Paris");
    query.addQueryItem("address[postal_code]", "75001");
    query.addQueryItem("address[country]", "FR");

    auto post =  query.query(QUrl::FullyEncoded).toUtf8();
    auto res = urlPostContent("https://api.stripe.com/v1/customers", post ,false,curl);
    filePutContents(res.result, "request.dat");
    auto json = parseJson(res.result.toStdString(),true).json.as_object();
    if(json.contains("id")){
        auto customerId = asString(json["id"]);
        dk().user->setStripeCustomerId(customerId);

        // Add the VAT number to the customer
        if ()

    } else {
        throw ExceptionV2("Something went wrong somewhere, we have no customer ID");
    }




    //file_put_contents('customer_id.txt', $customer->id);


    // // Add the VAT number to the customer
    // $stripe->customers->createTaxId(
    //     $customer->id,
    //     [
    //         'type' => 'eu_vat', // Specify the type of tax ID, e.g., 'eu_vat'
    //         'value' => $vat_number,
    //     ]
    //     );

    // $checkout_session = $stripe->checkout->sessions->create([
    //     'payment_intent_data' => ['setup_future_usage' => 'off_session'],
    //     'customer' => $customer->id,
    //     'line_items' => [[
    //                        'price_data' => [
    //                            'currency' => 'eur',
    //                            'product_data' => [
    //                                'name' => 'TThek Monthly Subscription',
    //                            ],
    //                            'unit_amount' => 100,
    //                        ],
    //                        'quantity' => 1,
    //                    ]],
    //     'saved_payment_method_options' => ['payment_method_save' => 'enabled'],
    //     'mode' => 'payment',
    //     'success_url' => 'http://127.0.0.1/stripe/success.html',
    //     'cancel_url' => 'http://127.0.0.1/stripe/cancel.html',
    //     'tax_id_collection' => [
    //         'enabled' => true, // Enable tax ID collection
    //     ],
    //     'customer_update' => [
    //         'name' => 'auto', // Automatically update the customer's name
    //     ],
    // ]);

    // file_put_contents('session_id.txt', $checkout_session->id);

    // header("HTTP/1.1 303 See Other");
    // header("Location: " . $checkout_session->url);
}
*/
/*
void saveCustomer(PMFCGI& status, Payload& payload) {
(void)status;
(void)payload;
// auto json = parseJson(status.body,true).json.as_object();
// json["token"].as_string();

// string key = "sk_test_REMOVED";

// CurlKeeper curl;
// curl_easy_setopt(curl, CURLOPT_USERPWD, key.c_str());

// urlPostContent("https://api.stripe.com/v1/customers", post ,false,curl);

}*/
/*
void requestPayment(PMFCGI& status, Payload& payload) {

}

void activateSubscription(PMFCGI& status, Payload& payload) {

}
*/

StripeSubscription::StripeSubscription() {
	status = NA;
}

StripeSubscription::StripeSubscription(Status state_) {
	status = state_;
}

string StripeSubscription::toString() {
	switch (status) {
	case active:
		return R"EOD(
Welcome to the Loupi Club!
)EOD";

	case userNotFound:
		return R"EOD(
You never finished your payment registration!
)EOD";

	case notActive:
		return R"EOD(
Are you trying to Rob us, we hope you are not!
)EOD";

	case subscriptionNotFound:
		return R"EOD(
Remake Payment!
)EOD";

	case subscriptionNotActive:
		return "Subscription not active";

	case rebillingNotActive:
		return "Rebilling not active";

	default:
		return "something went terribly wrong";
	}

	return {};
}

StripeSubscription Stripe::disableSubscription(TUser* user) {
	if (manageWithPaddle(*user)) {
		if (conf().paddle.apiKey.empty()) {
			error = "Paddle API key is not set.";
			return StripeSubscription::error;
		}
		refreshFromPaddle(*user, error);
		auto sub = user->storedSubscriptionId();
		if (sub.rfind("sub_", 0) != 0) {
			error = "No Paddle subscription found for this account.";
			return StripeSubscription::subscriptionNotFound;
		}
		auto call = paddleCall("POST", "/subscriptions/" + sub + "/cancel", R"({"effective_from":"next_billing_period"})");
		if (!call.ok) {
			auto detail = paddleErrorDetail(call.json);
			if (detail.find("scheduled") != string::npos || detail.find("cancel") != string::npos) {
				return StripeSubscription::notActive;
			}
			error = detail.empty() ? call.error : detail;
			return StripeSubscription::error;
		}
		if (call.json.is_object()) {
			if (auto data = call.json.as_object().if_contains("data"); data && data->is_object()) {
				writePaddleSubscription(*user, data->as_object());
			}
		}
		return StripeSubscription::notActive;
	}
	//https://docs.stripe.com/billing/subscriptions/cancel

	auto subId = user->getStripeSubscriptionId();
	if (subId.empty()) {
		error = F("No stripe subscription ID found for user {}", user->getEmail());
		return StripeSubscription::subscriptionNotFound;
	}

	auto url = F("https://api.stripe.com/v1/subscriptions/{}",
	             subId);

	CurlKeeper curl;
	curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());

	QUrlQuery query;
	query.addQueryItem("cancel_at_period_end", "true");
	auto post = query.query(QUrl::FullyEncoded).toUtf8();
	auto res  = urlPostContent(url, post, false, curl);
	saveResponse(res.result, user->getId(), "disableSubscription");

	auto json = parseJson(res.result.toStdString(), true).json.as_object();
	if (json.contains("cancel_at_period_end")) {
		if (json["cancel_at_period_end"].as_bool()) {
			user->setStripeSubscriptionStatus(StripeSubscription::notActive);
			return StripeSubscription::notActive;
		}
	} else {
		error    = F(R"(
mangled response for stripe, impossible to find the status for the subscription!
json path is /cancel_at_period_end
requested {}
got {}
)",
		             url, res.result);
		response = res.result;
		qCritical() << error;
	}

	return StripeSubscription::error;
}

void paddleWebhook(PMFCGI& status, Payload& payload) {
	if (conf().paddle.webhookSecret.empty()) {
		payload.statusCode = 503;
		payload.html       = "webhook secret is not set";
		return;
	}
	if (!paddleSignatureOk(status)) {
		userAuditTrail(0, "", "", "paddle webhook rejected", ErrorCode::invalidState);
		payload.statusCode = 403;
		payload.html       = "invalid signature";
		return;
	}
	Stripe s;
	s.saveResponse(QByteArray::fromStdString(status.body), 0, "paddleWebhook");
	auto parsed = parseJson(status.body, false);
	if (parsed.failed() || !parsed.json.is_object()) {
		payload.statusCode = 400;
		payload.html       = "invalid json";
		return;
	}
	const auto& body  = parsed.json.as_object();
	auto        event = jsonText(body.if_contains("event_type"));
	auto        data  = body.if_contains("data");
	if (data != nullptr && data->is_object() && !event.empty()) {
		applyPaddleEvent(event, data->as_object());
	}
	payload.statusCode = 200;
	payload.html       = "ok";
}

void stripeSubscriptionCheck() {
	while (true) {
		try {
			//Get all the user for which the subscription expired by 2 hour at least and status is active
			//We check AFTER the expire, as stripe perform the REBILLING 1 hour after normally
			//If the user is not enabled again after 24 hour we consider the subscription was cancelled
			auto sql = "SELECT * FROM user WHERE subscriptionValidUntil < UNIX_TIMESTAMP() - 7200 AND strypeSubscriptionStatus = 'active'";
			auto res = mainDB->queryV2(sql);
			for (auto& row : res) {
				TUser user;
				user.fromRow(row);
				Stripe s;
				auto   status = s.hasActiveSubscription(user).status;

				if (status == StripeSubscription::Status::notActive) {
					if (user.getSubscriptionValidUntil() < (u64)QDateTime::currentSecsSinceEpoch() - 86400) {
						user.setStripeSubscriptionStatus(StripeSubscription::Status::notActive);
					}
				}
			}
		} catch (ExceptionV2& e) {
			qCritical() << e.what();
		} catch (...) {
		}
		sleep(3600 * 12);
	}
}

void Stripe::saveResponse(const QByteArray& res, u64 userId, std::string_view name) {
	auto dt   = QDateTime::currentDateTime().toString(fileDateTimeFormat);
	auto folder = std::string(name).find("paddle") == 0 ? "paddle" : "stripe";
	auto path   = conf().path.log / folder / F("u_{}_{}_ts_{}.json", userId, name, dt);
	filePutContents(res, path, true);
}
