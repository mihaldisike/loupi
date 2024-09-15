#ifndef STRIPE_H
#define STRIPE_H

#include "class/tuser.h"

class PMFCGI;
class Payload;

class StripeSubscriptionStatus {
      public:
	enum Status {
		active,
        userNotFound,
        subscriptionNotFound,
		notActive
	} status;
	StripeSubscriptionStatus(StripeSubscriptionStatus::Status state_) {
		status = state_;
	}
	std::string toString();
};

std::string stripeCustomerIdFetch(const std::string& email);

void enableSubscription(PMFCGI& status, Payload& payload);
void checkSubscription(PMFCGI& status, Payload& payload);
//void saveCustomer(PMFCGI& status, Payload& payload);
void                     requestPayment(PMFCGI& status, Payload& payload);
void                     activateSubscription(PMFCGI& status, Payload& payload);
StripeSubscriptionStatus hasActiveSubscription(TUser& user);
//void createCheckoutSession ();

class Stripe {
      public:
	Stripe();
};

#endif // STRIPE_H
