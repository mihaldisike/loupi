#ifndef STRIPE_H
#define STRIPE_H

#include "rbk/misc/intTypes.h"
#include <string>

class TUser;
class PMFCGI;
class Payload;

class StripeSubscription {
      public:
	enum Status {
		active,
		userNotFound,
		subscriptionNotFound,
		notActive,
		error,
		NA
	} status;
	StripeSubscription(StripeSubscription::Status state_) {
		status = state_;
	}
	std::string toString();
};

//TODO wrap in a class, so we can pass better error etc
class Stripe {
      public:
	std::string lastError;
	std::string lastResponse;

	StripeSubscription disableSubscription(TUser* user);
};

std::string stripeCustomerIdFetch(const std::string& email);

void enableSubscription(PMFCGI& status, Payload& payload);
void checkSubscription(PMFCGI& status, Payload& payload);
//void saveCustomer(PMFCGI& status, Payload& payload);
void               requestPayment(PMFCGI& status, Payload& payload);
void               activateSubscription(PMFCGI& status, Payload& payload);
StripeSubscription hasActiveSubscription(TUser& user);

u32 getNextInvoiceTs(TUser* user);
//void createCheckoutSession ();

void stripeSubscriptionCheck();

#endif // STRIPE_H
