#pragma once

#include "rbk/number/intTypes.h"
#include <string>
#include <string_view>
#include <vector>

/**
 * Member points, kept in the append-only `points_ledger` table.
 *
 * Every award carries a unique `ref` (Paddle transaction id + line), so a
 * replayed webhook is a no-op:
 *
 *   Points::award(userId, 10, Points::Reason::membership, "txn_01h...:membership");
 *   i64 total = Points::balance(userId);
 */
class Points {
      public:
	enum class Reason {
		membership, // 1 point per €1 of each paid month
		donation,   // 1 point per €1 donated
		seat        // bonus per Elite Seat
	};

	struct Entry {
		i64         delta = 0;
		Reason      reason{};
		std::string ref;
		u64         createdAt = 0;
	};

	// Returns true when the points were added, false when `ref` was already used.
	static bool award(u64 userId, i64 delta, Reason reason, std::string_view ref);

	static i64                balance(u64 userId);
	static std::vector<Entry> history(u64 userId, unsigned limit = 50);

	static std::string_view toString(Reason reason);
	static Reason           fromString(std::string_view reason);
};
