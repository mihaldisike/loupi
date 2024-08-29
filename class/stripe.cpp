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

void checkSubscription(PMFCGI& status, Payload& payload) {
    payload.setStandardHeaders();

    bj::object json;
    json["DEFAULT_HEADER"] = defaultHeader();
    json["BASE_PATH"]      = conf().http.basePath;
    json["USER_EMAIL"]      = dk().user->getEmail().toStdString();

    (void)status;
    payload.statusCode = 200;
    payload.html = mustache("pages/checkSubscription.html"_p, json);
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
