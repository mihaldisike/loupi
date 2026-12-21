#include "stripe.h"
#include "class/datakart.h"
#include "class/eliteseat.h"
#include "class/pageview.h"
#include "class/paddle.h"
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

void enableSubscription(PMFCGI& status, Payload& payload) {
	(void)status;
	payload.setStandardHeaders();
	bool subscriber = dk().user->isSubscriptionActive();
	if (!subscriber && dk().user->getStripeCustomerId().empty()) {
		Stripe s;
		subscriber = s.hasActiveSubscription(*dk().user).isActive();
	}
	if (subscriber) {
		userAuditTrail("subscriber opened the payment page", ErrorCode::ok);
	}

	PageView page("enableSubscription", PageView::Chrome::gate);
	page.set("SUBSCRIBED", subscriber)
	    .set("USER_EMAIL", dk().user->getEmail().toStdString())
	    .set("PADDLE_CLIENT_TOKEN", conf().paddle.clientToken)
	    .set("PADDLE_ENV", conf().paddle.environment)
	    .set("PADDLE_READY", PaddleClient::ready())
	    .set("MEMBERSHIP_MIN", PaddleClient::range(PaddleClient::Kind::membership).minCents / 100)
	    .set("DONATION_MIN", PaddleClient::range(PaddleClient::Kind::donation).minCents / 100)
	    .set("AMOUNT_PRESETS", "5,10,100");
	EliteSeat::describe(page, *dk().user);
	page.render(payload);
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
	if (PaddleClient::manages(user)) {
		auto result = PaddleClient::refresh(user, error);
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
	if (PaddleClient::manages(*user)) {
		auto result = PaddleClient::refresh(*user, error);
		state       = result;
		if (conf().paddle.apiKey.empty()) {
			return 0;
		}
		auto sub = user->storedSubscriptionId();
		if (sub.rfind("sub_", 0) != 0) {
			return 0;
		}
		auto call = PaddleClient::call("GET", "/subscriptions/" + sub, {});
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
		auto when = PaddleClient::unixTime(obj.if_contains("next_billed_at"));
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


StripeSubscription::StripeSubscription() {
	status = NA;
}

StripeSubscription::StripeSubscription(Status state_) {
	status = state_;
}

bool StripeSubscription::isActive() const {
	return status == active;
}

string StripeSubscription::toString() const {
	switch (status) {
	case active:
		return "Your membership is active. Welcome to the Loupi Club.";
	case userNotFound:
		return "We couldn't find a payment for your account yet.";
	case subscriptionNotFound:
		return "We couldn't find your membership payment.";
	case notActive:
	case subscriptionNotActive:
		return "Your membership isn't active.";
	case rebillingNotActive:
		return "Your membership won't renew.";
	default:
		return "We couldn't check your membership right now.";
	}
}

StripeSubscription Stripe::disableSubscription(TUser* user) {
	if (PaddleClient::manages(*user)) {
		if (conf().paddle.apiKey.empty()) {
			error = "Paddle API key is not set.";
			return StripeSubscription::error;
		}
		PaddleClient::refresh(*user, error);
		auto sub = user->storedSubscriptionId();
		if (sub.rfind("sub_", 0) != 0) {
			error = "No Paddle subscription found for this account.";
			return StripeSubscription::subscriptionNotFound;
		}
		auto call = PaddleClient::call("POST", "/subscriptions/" + sub + "/cancel", R"({"effective_from":"next_billing_period"})");
		if (!call.ok) {
			if (call.error.find("scheduled") != string::npos || call.error.find("cancel") != string::npos) {
				return StripeSubscription::notActive;
			}
			error = call.error;
			return StripeSubscription::error;
		}
		if (call.json.is_object()) {
			if (auto data = call.json.as_object().if_contains("data"); data && data->is_object()) {
				PaddleClient::writeSubscription(*user, data->as_object());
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
