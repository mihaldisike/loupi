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
#include "rbk/mustache/extra.h"

using namespace std;
extern DB* mainDB;

void enableSubscription(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	Stripe s;
	if (dk().user->getStripeCustomerId().empty()) {
		if (s.hasActiveSubscription(*dk().user).status == StripeSubscription::Status::active) {
			userAuditTrail("user tried enabling again subscription!", ErrorCode::invalidState);
			payload.statusCode = 200;
			payload.html       = "You already have an active subscription";
			return;
		}
	}

	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["BASE_PATH"]      = conf().http.basePath;
	json["USER_EMAIL"]     = dk().user->getEmail().toStdString();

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
	auto json = parseJson(res.result, false).json;

	auto                      ptr = "/data/0/id";
	boost::system::error_code ec;
	if (auto val = json.find_pointer(ptr, ec); !val) {
		return {};
	} else {
		return asStdString(val->as_string());
	}
}

StripeSubscription Stripe::hasActiveSubscription(TUser& user) {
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

		json = parseJson(res.result, true).json;
		saveResponse(res.result, user.getId(), "hasActiveSubscription");
	}

	boost::system::error_code ec;
	bj::value *               data, *sub, *subId, *statusPtr;
	//For the moment we assume a user has ONLY one active subscription
	if (data = json.find_pointer("/data", ec); !data) {
		return StripeSubscription::subscriptionNotFound;
	}
	if (!data->is_array()) {
		//maybe some error who know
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
	auto customerId = user->getStripeCustomerId();
	if (customerId.empty()) { //impossible to arrive here if the customer is not yet working etc
		throw ExceptionV2(F("No stripe customer ID found for user {}", user->getEmail()));
	}
	CurlKeeper curl;
	curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());
	auto url = "https://api.stripe.com/v1/invoices/upcoming?customer=" + customerId;
	auto res = urlGetContent2(url, false, curl);

	saveResponse(res.result, user->getId(), "getNextInvoiceTs");

	auto json = parseJson(res.result, true).json;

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
    auto json = parseJson(res.result,true).json.as_object();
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
Welcome to ttheK Club!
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

	auto json = parseJson(res.result, true).json.as_object();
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
	auto path = conf().path.log / "stripe" / F("u_{}_{}_ts_{}.json", userId, name, dt);
	filePutContents(res, path, true);
}
