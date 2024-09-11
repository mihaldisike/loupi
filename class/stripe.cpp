#include "stripe.h"
#include "class/datakart.h"
#include "class/tuser.h"
#include "config.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/mustache/extra.h"
#include "rbk/minCurl/mincurl.h"

using namespace std;

Stripe::Stripe() {
}

void enableSubscription(PMFCGI& status, Payload& payload) {
    payload.setStandardHeaders();

    bj::object json;
    json["DEFAULT_HEADER"] = defaultHeader();
    json["BASE_PATH"]      = conf().http.basePath;
    json["USER_EMAIL"]      = dk().user->getEmail().toStdString();

    (void)status;
    payload.statusCode = 200;
    payload.html = mustache("pages/enableSubscription.html"_p, json);
}


string stripeCustomerIdFetch (const string& email){
   // Replace with your Stripe secret key
    CurlKeeper curl;
    curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());
    auto postData = "email=" + email;

    auto getCustomerUrl = "https://api.stripe.com/v1/customers?" + postData;
    auto res = urlGetContent2(getCustomerUrl, true, curl);
    auto json = parseJson(res.result,false).json.as_object();
    if (!json.contains("data")) {
        return {};
    }

    // Access the "data" array
    auto dataArray = json["data"].as_array();

    // Access the first customer object and fetch the "id"
    auto customerId = dataArray[0].as_object()["id"].as_string().c_str();

    // Return the customer ID
    return string(customerId);


    //return std::string(customerId);
}


StripeSubscriptionStatus hasActiveSubscription(TUser& user) {

    // Step 1: Find customer by email
    auto customerId = user.getStripeCustomerId();

    if (customerId.empty()) {
    customerId = stripeCustomerIdFetch(user.getEmail().toStdString());
        if (customerId.empty()){
           // if (customerId == "0") i had zero in the db
        return StripeSubscriptionStatus::notFound;
        }
        user.setStripeCustomerId(customerId);
    }

    // Step 2: Check subscriptions for the customer
    CurlKeeper curl;
    curl_easy_setopt(curl, CURLOPT_USERPWD, conf().stripeKey.c_str());
    auto subscriptionUrl = "https://api.stripe.com/v1/subscriptions?customer=" + customerId;
    auto resSub = urlGetContent2(subscriptionUrl, false,curl);

    auto subJson = parseJson(resSub.result,true).json.as_object();
    auto dataArray = subJson["data"].as_array();
    auto status =  dataArray[0].as_object()["status"].as_string().c_str();
    //auto status =  subJson["status"].as_string().c_str();
    if (string(status).empty()){
        return StripeSubscriptionStatus::notActive;
    }

    if (string(status) == "active"){
            return StripeSubscriptionStatus::active;  // Active subscription found
    }


    /*
    if (subJson.contains("status")){
        if(subJson["status"].as_string() == "active") {

        return StripeSubscriptionStatus::active;  // Active subscription found
        }
    }
*/
    return StripeSubscriptionStatus::notActive; // No active subscriptions found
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

string StripeSubscriptionStatus::toString()
{
    switch (status) {
    case active:
        return R"EOD(
the user is active!
)EOD";
        break;
    case notActive:
        return R"EOD(
Are you trying to Rob us, we hope you are not!
)EOD";
        break;
    case notFound:
        return R"EOD(
Remake Payment!
)EOD";
    }
    return {};
}
