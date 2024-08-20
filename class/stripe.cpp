#include "stripe.h"
#include "class/datakart.h"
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

	(void)status;
	payload.statusCode = 200;
    payload.html = mustache("pages/enableSubscription.html"_p, json);
}

void saveCustomer(PMFCGI& status, Payload& payload) {
    auto json = parseJson(status.body,true).json.as_object();
    json["token"].as_string();

    string key = "sk_test_REMOVED";

    CurlKeeper curl;
    curl_easy_setopt(curl, CURLOPT_USERPWD, key.c_str());

    urlPostContent("https://api.stripe.com/v1/customers",post,false,curl);

}

void requestPayment(PMFCGI& status, Payload& payload) {

}

void activateSubscription(PMFCGI& status, Payload& payload) {

}
