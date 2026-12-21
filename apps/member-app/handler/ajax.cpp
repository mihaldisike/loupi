#include "ajax.h"
#include "class/datakart.h"
#include "class/countryrequest.h"
#include "class/eliteseat.h"
#include "class/paddle.h"
#include "class/stripe.h"
#include "config.h"
#include "function.h"

#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/HTTP/router.h"
#include "rbk/HTTP/select2.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/mustache/extra.h"

extern DB* mainDB;

namespace bj = boost::json;
using namespace std;

namespace ajax {
void userList(PMFCGI& status, Payload& payload) {
	if (!dk().user->can(Action::manageUser)) {
		dk().user->auditTrail("tried to access user list", ErrorCode::privilegeError);
		dk().user->logout();
		payload.statusCode = 403;
		payload.html       = "{\"error\":true,\"message\":\"privilegeError\"}";
		return;
	}
	string w;
	if (auto s = Select2::search(mainDB, "email", "email", status); !s.empty()) {
		w += F(" AND {}", s);
	}
	if (auto s = Select2::search(mainDB, "level", "level", status, Select2::SearchPattern::EXACT); !s.empty()) {
		w += F(" AND {}", s);
	}

	string sql = F("SELECT id, email as name FROM user WHERE 1 {} ORDER BY `email` {}", w, Select2::limits(status));
	auto   res = mainDB->queryCache2(sql, conf().devel.sqlCache, true);
	Select2::packer2(res, payload);
}

void regionList(PMFCGI& status, Payload& payload) {
	(void)status;
	string sql = "SELECT '' AS id, '' AS name WHERE 0";
	auto   res = mainDB->queryCache2(sql, 0, true);
	Select2::packer2(res, payload);
}

void cityList(PMFCGI& status, Payload& payload) {
	(void)status;
	string sql = "SELECT '' AS id, '' AS name WHERE 0";
	auto   res = mainDB->queryCache2(sql, 0, true);
	Select2::packer2(res, payload);
}

void getNextInvoiceTs(PMFCGI& status, Payload& payload) {
	(void)status;
	Stripe     s;
	auto       ts = s.getNextInvoiceTs(dk().user.get());
	bj::object json;

	if (ts) {
		json["success"] = true;
		json["ts"]      = ts;
		//TODO salvare nel db il tz, opzionalmente editabile bla bla bla
		//json["dateTime"] = QDateTime().fromSecsSinceEpoch(ts).toString("yyyy-MM-dd hh:mm:ss").toStdString();
		/** per adesso facciamo la conversione nel browser
		const timeZone = Intl.DateTimeFormat().resolvedOptions().timeZone;
		console.log(timeZone);

		const timestamp = 1695210400000; //(in milliseconds !)
		const localDate = new Date(timestamp);

		const formattedDate = localDate.toLocaleString();

		console.log(formattedDate);

		*/
	} else {
		json["success"] = false;
		json["message"] = s.error.empty() ? s.state.toString() : s.error;
	}

	payload.html = pretty_print(json);
}

void cancelSubscription(PMFCGI& status, Payload& payload) {
	(void)status;
	Stripe     stripe;
	auto       stripeSubscription = stripe.disableSubscription(dk().user.get());
	bj::object json;

	if (stripeSubscription.status == StripeSubscription::Status::notActive) {
		json["success"] = true;
		json["message"] = "Subscription cancelled. Access continues until the period you already paid for ends.";
	} else {
		json["success"]      = false;
		json["message"]      = stripe.error.empty() ? "Error cancelling subscription" : stripe.error;
		json["errorMessage"] = stripe.error;
	}
	payload.html = pretty_print(json);
}

void paddleTransaction(PMFCGI& status, Payload& payload) {
	bj::object out;
	auto       reply = [&](string error) {
		out["ok"]    = false;
		out["error"] = std::move(error);
		payload.html = bj::serialize(out);
	};
	auto wholeNumber = [](const bj::value* v) -> i64 {
		if (v == nullptr) {
			return 0;
		}
		if (v->is_int64()) {
			return v->as_int64();
		}
		return v->is_uint64() && v->as_uint64() <= 1'000'000 ? static_cast<i64>(v->as_uint64()) : 0;
	};
	auto parsed = parseJson(status.body, false);
	if (parsed.failed() || !parsed.json.is_object()) {
		return reply("The request was not readable.");
	}
	const auto& req  = parsed.json.as_object();
	auto        kind = PaddleClient::kindFrom(jsonText(req.if_contains("kind")));
	if (!kind) {
		return reply("Choose what you want to pay for.");
	}
	const auto& user = *dk().user;

	PaddleClient::Checkout checkout;
	if (*kind == PaddleClient::Kind::seat) {
		const i64 quantity = wholeNumber(req.if_contains("quantity"));
		if (auto why = EliteSeat::refusal(user, quantity); !why.empty()) {
			return reply(why);
		}
		checkout = PaddleClient::createTransaction(user, *kind, EliteSeat::priceEuros * 100, quantity);
	} else {
		if (*kind == PaddleClient::Kind::membership && user.isSubscriptionActive()) {
			return reply("Your membership is already active.");
		}
		const i64 euros = wholeNumber(req.if_contains("amount"));
		if (euros <= 0 || euros > 1'000'000) {
			return reply("Choose an amount in whole euros.");
		}
		checkout = PaddleClient::createTransaction(user, *kind, euros * 100);
	}
	if (!checkout.ok) {
		return reply(checkout.error);
	}
	out["ok"]            = true;
	out["transactionId"] = checkout.transactionId;
	payload.html         = bj::serialize(out);
}

namespace {
// Body of a country request call, or nullptr after answering the error.
const bj::object* requestBody(PMFCGI& status, Payload& payload, bj::value& holder) {
	auto parsed = parseJson(status.body, false);
	if (parsed.failed() || !parsed.json.is_object()) {
		payload.html = R"({"ok":false,"error":"The request was not readable."})";
		return nullptr;
	}
	holder = std::move(parsed.json);
	return &holder.as_object();
}

i64 numberOf(const bj::object& body, std::string_view key) {
	auto v = body.if_contains(key);
	return v == nullptr ? -1 : v->is_int64() ? v->as_int64() : v->is_uint64() ? static_cast<i64>(v->as_uint64()) : -1;
}

void answer(Payload& payload, const string& error, bj::object extra = {}) {
	extra["ok"] = error.empty();
	if (!error.empty()) {
		extra["error"] = error;
	}
	payload.html = bj::serialize(extra);
}
} // namespace

void countryRequestStart(PMFCGI& status, Payload& payload) {
	bj::value holder;
	auto      body = requestBody(status, payload, holder);
	if (body == nullptr) {
		return;
	}
	auto started = CountryRequest::start(*dk().user, jsonText(body->if_contains("country")), jsonText(body->if_contains("reason")),
	                                     jsonText(body->if_contains("name")), jsonText(body->if_contains("type")), numberOf(*body, "size"));
	answer(payload, started.error, {{"id", started.id}, {"pieceBytes", CountryRequest::pieceBytes}});
}

void countryRequestPiece(PMFCGI& status, Payload& payload) {
	bj::value holder;
	auto      body = requestBody(status, payload, holder);
	if (body == nullptr) {
		return;
	}
	answer(payload, CountryRequest::addPiece(*dk().user, static_cast<u64>(numberOf(*body, "id")), numberOf(*body, "offset"), jsonText(body->if_contains("data"))));
}

void countryRequestFinish(PMFCGI& status, Payload& payload) {
	bj::value holder;
	auto      body = requestBody(status, payload, holder);
	if (body == nullptr) {
		return;
	}
	answer(payload, CountryRequest::finish(*dk().user, static_cast<u64>(numberOf(*body, "id"))));
}

} // namespace ajax
