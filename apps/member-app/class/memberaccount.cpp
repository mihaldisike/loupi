#include "memberaccount.h"
#include "class/eliteseat.h"
#include "class/paddle.h"
#include "class/pageview.h"
#include "class/points.h"
#include "class/tuser.h"
#include "function.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include <QDateTime>
#include <boost/json.hpp>

extern DB* mainDB;

namespace bj = boost::json;
using std::string;

namespace {
string euros(double amount) {
	const auto cents = static_cast<i64>(amount * 100.0 + (amount < 0 ? -0.5 : 0.5));
	return F("€{}.{:02}", thousands(cents / 100), cents % 100);
}

string reasonLabel(Points::Reason reason) {
	switch (reason) {
	case Points::Reason::seat:
		return "Elite Seat bonus";
	case Points::Reason::membership:
		break;
	}
	return "Membership";
}
} // namespace

void MemberAccount::describe(PageView& page, const TUser& user) {
	const auto seats = EliteSeat::heldBy(user.getId());
	page.set("MEMBER_ACTIVE", user.isSubscriptionActive())
	    .set("MEMBER_UNTIL", user.getSubscriptionValidUntil() ? day(static_cast<i64>(user.getSubscriptionValidUntil())) : string())
	    .set("POINTS", thousands(Points::balance(user.getId())))
	    .set("SEATS_HELD", seats)
	    .set("TWOFA_ON", user.isEnabled2Fa());
	prices(page);
}

void MemberAccount::prices(PageView& page) {
	page.set("MEMBERSHIP_MIN", PaddleClient::range(PaddleClient::Kind::membership).minCents / 100)
	    .set("SEAT_PRICE", thousands(EliteSeat::priceEuros))
	    .set("SEAT_BONUS", EliteSeat::bonusPoints);
}

bj::array MemberAccount::payments(u64 userId, unsigned limit) {
	bj::array out;
	for (auto& row : mainDB->query(F("SELECT amount, ts, status FROM payments WHERE userId = {} ORDER BY id DESC LIMIT {}", userId, limit))) {
		const bool paid = row.rq<string>("status") == "complete";
		bj::object item;
		item["DATE"]   = day(row.rq<i64>("ts"));
		item["AMOUNT"] = euros(row.rq<double>("amount"));
		item["STATUS"] = paid ? "Paid" : "Failed";
		item["PAID"]   = paid;
		out.push_back(std::move(item));
	}
	return out;
}

bj::array MemberAccount::pointsHistory(u64 userId, unsigned limit) {
	bj::array out;
	for (const auto& entry : Points::history(userId, limit)) {
		bj::object item;
		item["DATE"]   = day(static_cast<i64>(entry.createdAt));
		item["DELTA"]  = (entry.delta >= 0 ? "+" : "-") + thousands(entry.delta >= 0 ? entry.delta : -entry.delta);
		item["REASON"] = reasonLabel(entry.reason);
		out.push_back(std::move(item));
	}
	return out;
}
