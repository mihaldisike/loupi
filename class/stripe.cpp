#include "stripe.h"
#include "class/datakart.h"
#include "config.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/mustache/extra.h"
#include "curl/curl.h"

using namespace std;

Stripe::Stripe() {
}

void enableSubscription(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
    auto       res = fileGetContents2("pages/enableSubscription.html"s, false, 0);
	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["BASE_PATH"]      = conf().http.basePath;

	(void)status;
	payload.statusCode = 200;
	mustache(res.content, payload.html, json);
}
