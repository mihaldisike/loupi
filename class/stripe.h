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
		NA
	} status;
	StripeSubscription(StripeSubscription::Status state_) {
		status = state_;
	}
	std::string toString();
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

class Stripe {
      public:
	Stripe();
};

#endif // STRIPE_H
