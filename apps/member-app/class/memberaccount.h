#pragma once

#include "rbk/number/intTypes.h"
#include <boost/json/array.hpp>

class PageView;
class TUser;

/**
 * What the member panel shows about one member: membership state, points,
 * Elite Seats and payment history. Every panel page reads it from here:
 *
 *   PageView page("subs", PageView::Chrome::panel);
 *   MemberAccount::describe(page, *dk().user);
 */
class MemberAccount {
      public:
	// MEMBER_ACTIVE, MEMBER_UNTIL, POINTS, SEATS_HELD, SEATS_TEXT, TWOFA_ON.
	static void describe(PageView& page, const TUser& user);

	// [{DATE, AMOUNT, STATUS, PAID}] newest first.
	static boost::json::array payments(u64 userId, unsigned limit = 50);

	// [{DATE, DELTA, REASON}] newest first.
	static boost::json::array pointsHistory(u64 userId, unsigned limit = 50);
};
