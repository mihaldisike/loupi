#include "paddle.h"
#include "class/ErrorCode.h"
#include "class/countrylock.h"
#include "class/eliteseat.h"
#include "class/pageview.h"
#include "class/points.h"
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
#include <QCryptographicHash>
#include <QDateTime>
#include <QMessageAuthenticationCode>
#include <QUrl>
#include <cstdlib>

extern DB* mainDB;

namespace bj = boost::json;
using std::string;

namespace {

string apiRoot() {
	if (conf().paddle.environment == "production") {
		return "https://api.paddle.com";
	}
	return "https://sandbox-api.paddle.com";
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

string errorDetail(const bj::value& json) {
	if (!json.is_object()) {
		return {};
	}
	auto err = json.as_object().if_contains("error");
	if (err == nullptr || !err->is_object()) {
		return {};
	}
	return jsonText(err->as_object().if_contains("detail"));
}

// Paddle sends money as a string of minor units ("1000" = €10.00).
i64 cents(const bj::value* value) {
	auto text = jsonText(value);
	if (text.empty()) {
		return 0;
	}
	if (text.find('.') != string::npos) {
		return static_cast<i64>(std::llround(std::strtod(text.c_str(), nullptr) * 100.0));
	}
	return std::strtoll(text.c_str(), nullptr, 10);
}

const bj::object* objectAt(const bj::object& parent, std::string_view key) {
	auto value = parent.if_contains(key);
	return value && value->is_object() ? &value->as_object() : nullptr;
}

struct Ordered {
	i64 cents    = 0; // unit price x quantity, before tax: the amount the member chose
	i64 quantity = 0;
};

Ordered ordered(const bj::object& transaction) {
	Ordered out;
	auto    items = transaction.if_contains("items");
	if (items == nullptr || !items->is_array()) {
		return out;
	}
	for (const auto& item : items->as_array()) {
		if (!item.is_object()) {
			continue;
		}
		const auto& line  = item.as_object();
		auto        price = objectAt(line, "price");
		auto        unit  = price ? objectAt(*price, "unit_price") : nullptr;
		if (unit == nullptr) {
			continue;
		}
		auto qty = std::strtoll(jsonText(line.if_contains("quantity")).c_str(), nullptr, 10);
		qty      = qty > 0 ? qty : 1;
		out.cents += cents(unit->if_contains("amount")) * qty;
		out.quantity += qty;
	}
	return out;
}

string customField(const bj::object& data, std::string_view key) {
	auto custom = objectAt(data, "custom_data");
	return custom ? jsonText(custom->if_contains(key)) : string();
}

bool loadUser(const bj::object& data, TUser& user) {
	auto idText = customField(data, "userId");
	if (!idText.empty()) {
		bool ok = false;
		auto id = QString::fromStdString(idText).toULongLong(&ok);
		if (ok && id > 0 && user.loadFromId(id) == ErrorCode::ok) {
			return true;
		}
	}
	string sub = jsonText(data.if_contains("subscription_id"));
	if (sub.rfind("sub_", 0) != 0) {
		auto id = jsonText(data.if_contains("id"));
		sub     = id.rfind("sub_", 0) == 0 ? id : string();
	}
	auto findBy = [&user](const char* column, const string& value) {
		if (value.empty()) {
			return false;
		}
		SqlComposer sql(mainDB);
		sql.setTable("user");
		sql.where->push(column, value);
		auto row = mainDB->queryCacheLine2(sql.composeSelectAll(), 0, false);
		if (row.empty()) {
			return false;
		}
		user.fromRow(row);
		return true;
	};
	return findBy("stripeSubscriptionId", sub) || findBy("stripeCustomerId", jsonText(data.if_contains("customer_id")));
}

// custom_data.kind is set when we create the transaction; renewals made by a
// Paddle subscription may lack it, but always carry subscription_id.
std::optional<PaddleClient::Kind> kindOf(const bj::object& data) {
	if (auto kind = PaddleClient::kindFrom(customField(data, "kind")); kind) {
		return kind;
	}
	if (jsonText(data.if_contains("subscription_id")).rfind("sub_", 0) == 0) {
		return PaddleClient::Kind::membership;
	}
	return std::nullopt;
}

// note: why a payment was not accepted ("refused: ..."), shown to the member.
// One row per Paddle transaction (UNIQUE paymentId): a payment that failed and was
// paid later is updated, except a refusal, which stays as the record.
void recordPayment(const TUser& user, const bj::object& data, bool paid, const string& note = {}) {
	auto paymentId = jsonText(data.if_contains("id"));
	if (paymentId.rfind("txn_", 0) != 0) {
		return;
	}
	i64 amount = 0;
	if (auto details = objectAt(data, "details")) {
		if (auto totals = objectAt(*details, "totals")) {
			auto total = totals->if_contains("grand_total");
			amount     = cents(total ? total : totals->if_contains("total"));
		}
	}
	SqlComposer row(mainDB);
	row.setTable("payments");
	row.push("userId", user.getId());
	row.push("paymentId", paymentId);
	row.push("amount", static_cast<double>(amount) / 100.0);
	row.push("ts", QDateTime::currentSecsSinceEpoch());
	row.push("status", paid ? "complete" : "failed");
	row.push("response", note);
	auto sql = row.composeInsert();
	sql.resize(sql.rfind(';')); // composeInsert ends the statement; continue it
	mainDB->query(sql
	              + string(" ON DUPLICATE KEY UPDATE amount = IF(response LIKE 'refused:%', amount, VALUES(amount)),"
	                  " status = IF(response LIKE 'refused:%', status, VALUES(status)),"
	                  " response = IF(response LIKE 'refused:%', response, VALUES(response))"));
}

// No accepted payment from this member before this transaction.
bool firstPayment(const TUser& user, const string& txn) {
	SqlComposer sql(mainDB);
	sql.setTable("payments");
	sql.where->push("userId", user.getId());
	sql.where->push("status", "complete");
	for (auto& row : mainDB->query(sql.composeSelectAll())) {
		if (row.rq<string>("paymentId") != txn) {
			return false;
		}
	}
	return true;
}

// The member's only payments were refused (country lock): Paddle's subscription
// events must not turn the membership on.
bool onlyRefused(const TUser& user) {
	auto row = mainDB->queryCacheLine2(F("SELECT COALESCE(SUM(status = 'complete'), 0) AS paid, COALESCE(SUM(response LIKE 'refused:%'), 0) AS refused FROM payments WHERE userId = {}", user.getId()), 0, false);
	return !row.empty() && row.rq<i64>("refused") > 0 && row.rq<i64>("paid") == 0;
}

bool alreadyRefused(const string& txn) {
	SqlComposer sql(mainDB);
	sql.setTable("payments");
	sql.where->push("paymentId", txn);
	auto row = mainDB->queryCacheLine2(sql.composeSelectAll(), 0, false);
	return !row.empty() && row.rq<string>("response").rfind("refused:", 0) == 0;
}

// Billing address country of a transaction: from the payload when present,
// otherwise from Paddle's address API (webhooks carry only address_id).
string billingCountry(const bj::object& data) {
	if (auto address = objectAt(data, "address")) {
		return jsonText(address->if_contains("country_code"));
	}
	const auto customer = jsonText(data.if_contains("customer_id"));
	const auto address  = jsonText(data.if_contains("address_id"));
	if (customer.empty() || address.empty()) {
		return {};
	}
	auto res = PaddleClient::call("GET", "/customers/" + customer + "/addresses/" + address, {});
	if (!res.ok || !res.json.is_object()) {
		return {};
	}
	auto found = objectAt(res.json.as_object(), "data");
	return found ? jsonText(found->if_contains("country_code")) : string();
}

// Billing country doesn't match: stop the subscription, refund in full, tell the member.
void refuseMembership(TUser& user, const bj::object& data, const string& why) {
	const auto txn = jsonText(data.if_contains("id"));
	const auto sub = jsonText(data.if_contains("subscription_id"));
	string     problems;
	if (sub.rfind("sub_", 0) == 0) {
		if (auto res = PaddleClient::call("POST", "/subscriptions/" + sub + "/cancel", R"({"effective_from":"immediately"})"); !res.ok) {
			problems += " cancel failed: " + res.error;
		}
	}
	bj::object refund{{"action", "refund"}, {"type", "full"}, {"transaction_id", txn}, {"reason", "Billing country is not the member's country (country lock)"}};
	if (auto res = PaddleClient::call("POST", "/adjustments", bj::serialize(refund)); !res.ok) {
		problems += " refund failed: " + res.error;
	}
	user.setMembershipStatus(MembershipStatus::notActive);
	user.setSubscriptionValidUntil(0); // no grace days either
	recordPayment(user, data, false, "refused: " + why);
	userAuditTrail(user.getId(), "", "", F("membership payment {} refused ({}){}", txn, why, problems), ErrorCode::invalidState);
}

void extendMembership(TUser& user, const bj::object& data) {
	auto sub = jsonText(data.if_contains("subscription_id"));
	if (sub.rfind("sub_", 0) == 0) {
		user.setSubscriptionId(sub);
	}
	user.setMembershipStatus(MembershipStatus::active);
	i64 until = 0;
	if (auto period = objectAt(data, "billing_period")) {
		until = PaddleClient::unixTime(period->if_contains("ends_at"));
	}
	if (until == 0) {
		until = QDateTime::currentSecsSinceEpoch() + 32LL * 24 * 3600;
	}
	if (until > static_cast<i64>(user.getSubscriptionValidUntil())) {
		user.setSubscriptionValidUntil(static_cast<u64>(until));
	}
}

Points::Reason reasonOf(PaddleClient::Kind kind) {
	switch (kind) {
	case PaddleClient::Kind::seat:
		return Points::Reason::seat;
	case PaddleClient::Kind::membership:
		break;
	}
	return Points::Reason::membership;
}

const string& productId(PaddleClient::Kind kind) {
	switch (kind) {
	case PaddleClient::Kind::seat:
		return conf().paddle.seatProductId;
	case PaddleClient::Kind::membership:
		break;
	}
	return conf().paddle.membershipProductId;
}

const bj::object* pickSubscription(const bj::value& json, bj::object& holder) {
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
		holder      = item.as_object();
		chosen      = &holder;
		auto status = jsonText(holder.if_contains("status"));
		if (status == "active" || status == "trialing" || status == "past_due") {
			return chosen;
		}
	}
	return chosen;
}

} // namespace

PaddleClient::Range PaddleClient::range(Kind kind) {
	switch (kind) {
	case Kind::seat:
		return {EliteSeat::priceEuros * 100, EliteSeat::priceEuros * 100};
	case Kind::membership:
		break;
	}
	// Upper bound guards against typos (an extra zero); raise it if needed.
	return {500, 1'000'000};
}

std::string_view PaddleClient::toString(Kind kind) {
	switch (kind) {
	case Kind::seat:
		return "seat";
	case Kind::membership:
		break;
	}
	return "membership";
}

std::optional<PaddleClient::Kind> PaddleClient::kindFrom(std::string_view text) {
	if (text == "membership") {
		return Kind::membership;
	}
	if (text == "seat") {
		return Kind::seat;
	}
	return std::nullopt;
}

bool PaddleClient::ready() {
	return !conf().paddle.clientToken.empty() && !conf().paddle.apiKey.empty();
}

void PaddleClient::describe(PageView& page) {
	page.set("PADDLE_CLIENT_TOKEN", conf().paddle.clientToken)
	    .set("PADDLE_ENV", conf().paddle.environment)
	    .set("PADDLE_READY", ready());
}

PaddleClient::Call PaddleClient::call(const string& method, const string& path, const string& body) {
	Call out;
	if (conf().paddle.apiKey.empty()) {
		out.error = "Paddle API key is not set.";
		return out;
	}
	CurlKeeper curl;
	curl.header.add(QByteArray("Authorization: Bearer ") + QByteArray::fromStdString(conf().paddle.apiKey));
	curl.header.add("Content-Type: application/json");
	const auto     url = apiRoot() + path;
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
	out.error = errorDetail(out.json);
	if (out.error.empty()) {
		out.error = "Paddle request failed (" + std::to_string(out.http) + ").";
	}
	return out;
}

PaddleClient::Checkout PaddleClient::createTransaction(const TUser& user, Kind kind, i64 amountCents, i64 quantity) {
	Checkout out;
	if (!ready() || productId(kind).empty()) {
		out.error = "Online payment isn't open yet. Please check back soon.";
		qWarning() << "Paddle checkout is off: set paddle.clientToken, paddle.apiKey and the" << toString(kind).data() << "product id in config.json";
		return out;
	}
	const auto limits = range(kind);
	if (amountCents < limits.minCents || amountCents > limits.maxCents || amountCents % 100 != 0) {
		out.error = F("Choose a whole-euro amount from €{} to €{}.", limits.minCents / 100, thousands(limits.maxCents / 100));
		return out;
	}
	if (quantity < 1 || (kind != Kind::seat && quantity != 1)) {
		out.error = "Choose how many you want.";
		return out;
	}
	const auto euros = amountCents / 100;

	bj::object price;
	price["product_id"]  = productId(kind);
	price["tax_mode"]    = "account_setting";
	price["unit_price"]  = bj::object{{"amount", std::to_string(amountCents)}, {"currency_code", "EUR"}};
	if (kind == Kind::membership) {
		price["description"]   = F("Loupi Club membership, €{} a month", euros);
		price["name"]          = F("Membership €{}/month", euros);
		price["billing_cycle"] = bj::object{{"interval", "month"}, {"frequency", 1}};
	} else if (kind == Kind::seat) {
		price["description"] = F("Elite Seat in the Loupi Club, €{}", thousands(euros));
		price["name"]        = "Elite Seat";
		price["quantity"]    = bj::object{{"minimum", 1}, {"maximum", EliteSeat::maxPerOrder}};
	}

	bj::object body;
	body["items"]           = bj::array{bj::object{{"quantity", quantity}, {"price", std::move(price)}}};
	body["currency_code"]   = "EUR";
	body["collection_mode"] = "automatic";
	body["custom_data"]     = bj::object{{"club", "loupi"}, {"userId", std::to_string(user.getId())}, {"kind", toString(kind)}};
	if (auto customer = user.storedCustomerId(); customer.rfind("ctm_", 0) == 0) {
		body["customer_id"] = customer;
	}

	auto res = call("POST", "/transactions", bj::serialize(body));
	if (!res.ok) {
		out.error = res.error;
		return out;
	}
	if (res.json.is_object()) {
		if (auto data = objectAt(res.json.as_object(), "data")) {
			out.transactionId = jsonText(data->if_contains("id"));
		}
	}
	out.ok = out.transactionId.rfind("txn_", 0) == 0;
	if (!out.ok) {
		out.error = "Paddle didn't return a transaction.";
	}
	return out;
}

void PaddleClient::saveLog(const string& body, std::string_view name) {
	const auto stamp = QDateTime::currentDateTime().toString(fileDateTimeFormat);
	filePutContents(QByteArray::fromStdString(body), conf().path.log / "paddle" / F("{}_{}_{}.json", name, stamp, QDateTime::currentMSecsSinceEpoch() % 1000), true);
}

i64 PaddleClient::unixTime(const bj::value* isoDate) {
	auto text = jsonText(isoDate);
	if (text.empty()) {
		return 0;
	}
	// Paddle uses microseconds ("…T10:00:00.123456Z"); Qt only reads milliseconds.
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
	return parsed.isValid() ? parsed.toSecsSinceEpoch() : 0;
}

void PaddleClient::writeSubscription(TUser& user, const bj::object& data) {
	auto id = jsonText(data.if_contains("id"));
	if (id.rfind("sub_", 0) == 0) {
		user.setSubscriptionId(id);
	}
	auto customer = jsonText(data.if_contains("customer_id"));
	if (!customer.empty()) {
		user.setCustomerId(customer);
	}
	auto status = jsonText(data.if_contains("status"));
	i64  until  = 0;
	if (auto period = objectAt(data, "current_billing_period")) {
		until = unixTime(period->if_contains("ends_at"));
	}
	if (until == 0) {
		until = unixTime(data.if_contains("next_billed_at"));
	}
	const bool later = until > static_cast<i64>(user.getSubscriptionValidUntil());
	if (status == "active" || status == "trialing") {
		if (onlyRefused(user)) {
			return;
		}
		user.setMembershipStatus(MembershipStatus::active);
		if (until > 0) {
			user.setSubscriptionValidUntil(static_cast<u64>(until));
		}
		return;
	}
	if (status == "canceled" || status == "paused") {
		user.setMembershipStatus(MembershipStatus::notActive);
		return; // a stopped subscription never extends the paid period
	}
	if (later) {
		user.setSubscriptionValidUntil(static_cast<u64>(until));
	}
}

MembershipStatus PaddleClient::refresh(TUser& user, string& error) {
	if (conf().paddle.apiKey.empty()) {
		error = "Paddle API key is not set.";
		if (user.isSubscriptionActive()) {
			return MembershipStatus::active;
		}
		if (user.storedSubscriptionId().empty() && user.storedCustomerId().empty()) {
			return MembershipStatus::userNotFound;
		}
		return MembershipStatus::notActive;
	}
	string sub = user.storedSubscriptionId();
	Call   res;
	if (sub.rfind("sub_", 0) == 0) {
		res = call("GET", "/subscriptions/" + sub, {});
	} else {
		string customer = user.storedCustomerId();
		if (customer.rfind("ctm_", 0) != 0) {
			customer.clear();
			auto email = QUrl::toPercentEncoding(user.getEmail()).toStdString();
			auto found = call("GET", "/customers?email=" + email, {});
			if (!found.ok) {
				error = found.error;
				return MembershipStatus::error;
			}
			if (found.json.is_object()) {
				if (auto data = found.json.as_object().if_contains("data"); data && data->is_array()) {
					for (const auto& item : data->as_array()) {
						auto id = item.is_object() ? jsonText(item.as_object().if_contains("id")) : string();
						if (id.rfind("ctm_", 0) == 0) {
							customer = id;
							break;
						}
					}
				}
			}
		}
		if (customer.empty()) {
			error = "No Paddle customer for this account.";
			return MembershipStatus::userNotFound;
		}
		res = call("GET", "/subscriptions?customer_id=" + customer + "&order_by=id[DESC]&per_page=10", {});
	}
	if (!res.ok) {
		error = res.error;
		return MembershipStatus::error;
	}
	bj::object holder;
	auto       subscription = pickSubscription(res.json, holder);
	if (subscription == nullptr) {
		error = "No Paddle subscription for this account.";
		return MembershipStatus::subscriptionNotFound;
	}
	writeSubscription(user, *subscription);
	auto status = jsonText(subscription->if_contains("status"));
	return status == "active" || status == "trialing" ? MembershipStatus::active : MembershipStatus::notActive;
}

void PaddleClient::apply(const string& event, const bj::object& data) {
	if (auto club = customField(data, "club"); !club.empty() && club != "loupi") {
		return; // another product on the same Paddle account
	}
	TUser user;
	if (!loadUser(data, user)) {
		return;
	}
	if (event.rfind("subscription.", 0) == 0) {
		writeSubscription(user, data);
		return;
	}
	if (event != "transaction.completed" && event != "transaction.paid" && event != "transaction.payment_failed") {
		return;
	}
	const bool paid = event != "transaction.payment_failed";
	if (auto customer = jsonText(data.if_contains("customer_id")); !customer.empty()) {
		user.setCustomerId(customer);
	}
	const auto kind = kindOf(data);
	const auto txnId = jsonText(data.if_contains("id"));
	if (paid && kind == Kind::membership && firstPayment(user, txnId)) {
		// Country lock: the first membership payment must be billed in the member's country.
		if (alreadyRefused(txnId)) {
			return; // the other event of this payment was already handled
		}
		if (auto why = CountryLock::paymentRefusal(user, billingCountry(data)); !why.empty()) {
			refuseMembership(user, data, why);
			return;
		}
	}
	if (paid && kind == Kind::membership) {
		extendMembership(user, data);
	}
	recordPayment(user, data, paid);

	// transaction.paid and transaction.completed both arrive; the ref makes the second a no-op.
	auto txn = jsonText(data.if_contains("id"));
	if (!paid || !kind || txn.rfind("txn_", 0) != 0) {
		return;
	}
	const auto order = ordered(data);
	if (*kind == Kind::seat) {
		EliteSeat::recordPaid(user.getId(), order.quantity, txn); // seats + bonus points
		return;
	}
	Points::award(user.getId(), order.cents / 100 * pointsPerEuro, reasonOf(*kind), txn + ":" + string(toString(*kind)));
}

string PaddleClient::lastRefusal(u64 userId) {
	auto row = mainDB->queryCacheLine2(F("SELECT response, status FROM payments WHERE userId = {} ORDER BY id DESC LIMIT 1", userId), 0, false);
	if (row.empty()) {
		return {};
	}
	const auto note = row.rq<string>("response");
	return note.rfind("refused: ", 0) == 0 ? note.substr(9) : string();
}

bool PaddleClient::signatureOk(const PMFCGI& status) {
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
	for (const auto& part : QString(header->second).split(';')) {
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
	bool       ok      = false;
	const auto stamped = ts.toLongLong(&ok);
	if (!ok || std::llabs(QDateTime::currentSecsSinceEpoch() - stamped) > 300) {
		return false;
	}
	const auto signedBody = ts.toUtf8() + ":" + QByteArray::fromStdString(status.body);
	const auto mac        = QMessageAuthenticationCode::hash(signedBody, QByteArray::fromStdString(secret), QCryptographicHash::Sha256).toHex();
	return sameBytes(mac, h1.toUtf8().toLower());
}

void PaddleClient::webhook(PMFCGI& status, Payload& payload) {
	if (conf().paddle.webhookSecret.empty()) {
		payload.statusCode = 503;
		payload.html       = "webhook secret is not set";
		return;
	}
	if (!signatureOk(status)) {
		userAuditTrail(0, "", "", "paddle webhook rejected", ErrorCode::invalidState);
		payload.statusCode = 403;
		payload.html       = "invalid signature";
		return;
	}
	saveLog(status.body, "webhook");
	auto parsed = parseJson(status.body, false);
	if (parsed.failed() || !parsed.json.is_object()) {
		payload.statusCode = 400;
		payload.html       = "invalid json";
		return;
	}
	const auto& body  = parsed.json.as_object();
	auto        event = jsonText(body.if_contains("event_type"));
	if (auto data = objectAt(body, "data"); data && !event.empty()) {
		apply(event, *data);
	}
	payload.statusCode = 200;
	payload.html       = "ok";
}
