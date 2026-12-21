#include "ajax.h"
#include "class/datakart.h"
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

} // namespace ajax
