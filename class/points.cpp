#include "points.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include <QDateTime>

extern DB* mainDB;

namespace {
constexpr std::string_view table = "points_ledger";
}

std::string_view Points::toString(Reason reason) {
	switch (reason) {
	case Reason::membership:
		return "membership";
	case Reason::donation:
		return "donation";
	case Reason::seat:
		return "seat";
	}
	return "membership";
}

Points::Reason Points::fromString(std::string_view reason) {
	if (reason == "donation") {
		return Reason::donation;
	}
	if (reason == "seat") {
		return Reason::seat;
	}
	return Reason::membership;
}

bool Points::award(u64 userId, i64 delta, Reason reason, std::string_view ref) {
	if (userId == 0 || delta == 0 || ref.empty()) {
		return false;
	}
	SqlComposer insert(mainDB);
	insert.setTable(std::string(table));
	insert.push("user_id", userId);
	insert.push("delta", delta);
	insert.push("reason", std::string(toString(reason)));
	insert.push("ref", std::string(ref));
	insert.push("created_at", static_cast<u64>(QDateTime::currentSecsSinceEpoch()));
	// INSERT IGNORE: the UNIQUE `ref` turns a replayed webhook into a no-op.
	mainDB->query(insert.composeInsert(true));
	return mainDB->getAffectedRows() == 1;
}

i64 Points::balance(u64 userId) {
	auto row = mainDB->queryCacheLine2(F("SELECT COALESCE(SUM(delta), 0) AS total FROM {} WHERE user_id = {}", table, userId), 0, false);
	return row.empty() ? 0 : row.rq<i64>("total");
}

std::vector<Points::Entry> Points::history(u64 userId, unsigned limit) {
	auto rows = mainDB->query(F("SELECT delta, reason, ref, created_at FROM {} WHERE user_id = {} ORDER BY id DESC LIMIT {}", table, userId, limit));

	std::vector<Entry> out;
	out.reserve(static_cast<size_t>(rows.size()));
	for (auto& row : rows) {
		Entry e;
		e.delta     = row.rq<i64>("delta");
		e.reason    = fromString(row.rq<std::string>("reason"));
		e.ref       = row.rq<std::string>("ref");
		e.createdAt = row.rq<u64>("created_at");
		out.push_back(std::move(e));
	}
	return out;
}
