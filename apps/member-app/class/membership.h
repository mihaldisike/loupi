#pragma once

#include "rbk/misc/intTypes.h"
#include <string>

class TUser;
class PMFCGI;
class Payload;

// Where a member's membership stands, with the text shown to them.
class MembershipStatus {
      public:
	enum Status {
		active,
		userNotFound,
		subscriptionNotFound,
		subscriptionNotActive,
		rebillingNotActive,
		notActive,
		error,
		NA
	} status;
	MembershipStatus();
	MembershipStatus(MembershipStatus::Status state_);
	bool        isActive() const;
	std::string toString() const;
};

/**
 * A member's monthly membership, kept in step with Paddle (PaddleClient).
 * The user row stores the result (subscriptionValidUntil and the status column).
 *
 *   Membership m;
 *   if (m.refresh(user).isActive()) ...
 */
class Membership {
      public:
	std::string      error; // set when Paddle couldn't be asked
	MembershipStatus state;

	MembershipStatus refresh(TUser& user);       // ask Paddle and update the user row
	u32              nextPaymentAt(TUser& user); // unix time of the next payment, 0 if none
	MembershipStatus cancel(TUser& user);        // stop renewing; access lasts until the paid period ends

	// Background loop: memberships whose paid period ended are checked twice a day.
	static void expiryWatch();
};

void enableSubscription(PMFCGI& status, Payload& payload);
