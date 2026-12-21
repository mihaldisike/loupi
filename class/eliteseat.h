#pragma once

#include "rbk/number/intTypes.h"
#include <string>

class PageView;
class TUser;

/**
 * Elite Seats: 100,000 seats at €1,000 each, 300 bonus points per seat.
 * A member may hold several. The `elite_seat` table (one row per seat) is the
 * source of truth; after every sale the public seat count is rewritten to
 * elite-seats.json, which the public site reads.
 *
 * Seats are only recorded from a paid Paddle transaction:
 *
 *   EliteSeat::recordPaid(userId, 2, "txn_01h...");   // 2 rows, +600 points, once
 */
class EliteSeat {
      public:
	static constexpr i64 total       = 100'000;
	static constexpr i64 priceEuros  = 1'000;
	static constexpr i64 bonusPoints = 300;
	static constexpr i64 maxPerOrder = 10;

	static i64 sold();
	static i64 left();
	static i64 heldBy(u64 userId);

	// Why `user` can't buy `quantity` seats now; empty when they can.
	static std::string refusal(const TUser& user, i64 quantity);

	// Idempotent per transaction: seats and points are written once, in one DB transaction.
	static bool recordPaid(u64 userId, i64 quantity, const std::string& paddleTxn);

	// Rewrites the public seat count file from the DB.
	static bool writeSnapshot();

	// SEAT_* values for the Elite Seats page (seats held come from MemberAccount).
	static void describe(PageView& page, const TUser& user);
};
