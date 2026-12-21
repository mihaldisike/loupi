#include "eliteseat.h"
#include "class/pageview.h"
#include "class/points.h"
#include "class/tuser.h"
#include "function.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include <QDateTime>
#include <QTimeZone>
#include <algorithm>
#include <boost/json.hpp>
#include <cstdio>
#include <fstream>

extern DB* mainDB;

namespace bj = boost::json;
using std::string;

namespace {
constexpr const char* table = "elite_seat";
// Read by the public site (apps/loupi-shared/src/elite-seats.ts).
constexpr const char* snapshotFile = "/srv/www/loupi/content/loom-private/elite-seats.json";

i64 count(const string& where) {
	auto row = mainDB->queryCacheLine2(F("SELECT COUNT(*) AS c FROM {} {}", table, where), 0, false);
	return row.empty() ? 0 : row.rq<i64>("c");
}
} // namespace

i64 EliteSeat::sold() {
	return std::min(count(""), total);
}

i64 EliteSeat::left() {
	return total - sold();
}

i64 EliteSeat::heldBy(u64 userId) {
	return count(F("WHERE user_id = {}", userId));
}

string EliteSeat::refusal(const TUser& user, i64 quantity) {
	if (!user.isSubscriptionActive()) {
		return "Elite Seats are for members. Become a member first.";
	}
	const auto available = left();
	if (available <= 0) {
		return F("All {} Elite Seats are taken.", thousands(total));
	}
	if (quantity < 1 || quantity > maxPerOrder) {
		return F("Choose 1 to {} seats per order.", maxPerOrder);
	}
	if (quantity > available) {
		return F("Only {} seats are left.", thousands(available));
	}
	return {};
}

bool EliteSeat::recordPaid(u64 userId, i64 quantity, const string& paddleTxn) {
	if (userId == 0 || quantity <= 0 || paddleTxn.empty()) {
		return false;
	}
	// The unique points ref is the gate: Paddle sends both transaction.paid and
	// transaction.completed, and only the first may create seats.
	mainDB->query("START TRANSACTION");
	try {
		if (!Points::award(userId, quantity * bonusPoints, Points::Reason::seat, paddleTxn + ":seat")) {
			mainDB->query("ROLLBACK");
			return false;
		}
		const auto now = static_cast<u64>(QDateTime::currentSecsSinceEpoch());
		for (i64 i = 0; i < quantity; ++i) {
			SqlComposer seat(mainDB);
			seat.setTable(table);
			seat.push("user_id", userId);
			seat.push("amount_eur", priceEuros);
			seat.push("paddle_txn", paddleTxn);
			seat.push("bought_at", now);
			mainDB->query(seat.composeInsert());
		}
		mainDB->query("COMMIT");
	} catch (...) {
		mainDB->query("ROLLBACK");
		throw;
	}
	if (!writeSnapshot()) {
		qCritical() << "Elite Seat snapshot could not be written to" << snapshotFile;
	}
	return true;
}

bool EliteSeat::writeSnapshot() {
	bj::array holders;
	for (auto& row : mainDB->query(F("SELECT user_id, bought_at FROM {} ORDER BY id", table))) {
		auto at = QDateTime::fromSecsSinceEpoch(row.rq<i64>("bought_at"), QTimeZone::UTC).toString(Qt::ISODate).toStdString();
		bj::object holder;
		holder["userId"] = row.rq<u64>("user_id");
		holder["at"]     = at;
		holders.push_back(std::move(holder));
	}
	bj::object doc{{"total", total}, {"priceEuros", priceEuros}, {"holders", std::move(holders)}};

	const string temp = string(snapshotFile) + ".tmp";
	{
		std::ofstream file(temp, std::ios::trunc);
		if (!file) {
			return false;
		}
		file << bj::serialize(doc) << '\n';
		if (!file) {
			return false;
		}
	}
	if (std::rename(temp.c_str(), snapshotFile) != 0) {
		std::remove(temp.c_str());
		return false;
	}
	return true;
}

void EliteSeat::describe(PageView& page, const TUser& user) {
	const auto available = left();
	const auto held      = heldBy(user.getId());
	const auto reason    = refusal(user, 1);
	page.set("SEAT_TOTAL", thousands(total))
	    .set("SEAT_PRICE", thousands(priceEuros))
	    .set("SEAT_BONUS", bonusPoints)
	    .set("SEAT_LEFT", thousands(available))
	    .set("SEAT_HELD", held > 0)
	    .set("SEAT_HELD_TEXT", held == 1 ? string("You hold 1 Elite Seat.") : F("You hold {} Elite Seats.", held))
	    .set("SEAT_OPEN", reason.empty())
	    .set("SEAT_CLOSED", reason)
	    .set("SEAT_MAX", std::min(maxPerOrder, available))
	    .set("SEAT_PRESETS", "1,2,5");
}
