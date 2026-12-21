#pragma once

#include "rbk/number/intTypes.h"
#include <array>
#include <string>
#include <string_view>

class TUser;

/**
 * Members must live in an allowed country, and their country never changes
 * by accident (Phase 6, docs/streamlining-plan.md). One place for every rule:
 *
 *   - which countries may join            allowed()
 *   - sign-up: IP country and network     signupRefusal()
 *   - first payment: billing country      paymentRefusal()
 *   - changing it                         CountryRequest (member asks, a manager decides),
 *                                         or change() in an emergency (top admin, with a reason)
 *
 * The database backs the lock: a trigger on user.country refuses any update
 * that doesn't come through change() (schema/migrations/03-2026-12-country-lock.sql).
 */
class CountryLock {
      public:
	static const std::array<std::string_view, 11>& allowed();
	static bool                                     isAllowed(std::string_view code);
	static std::string                              allowedList(); // "CA,CI,..." for the join page

	// Why a sign-up from this IP, for this chosen country, must be refused; empty when fine.
	static std::string signupRefusal(const std::string& ip, const std::string& chosen);

	// Why a first payment with this billing country must be refused; empty when fine.
	static std::string paymentRefusal(const TUser& user, const std::string& billingCountry);

	// Emergency change: top admin only. Returns an error message, empty on success.
	static std::string change(const TUser& admin, u64 userId, const std::string& country, const std::string& reason);

	// The one write past the database lock; callers have already decided it is allowed
	// (change() above, or an approved CountryRequest).
	static void write(u64 userId, const std::string& country);
};
