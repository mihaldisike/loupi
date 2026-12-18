#ifndef STRIPE_H
#define STRIPE_H

#include "rbk/misc/intTypes.h"
#include <string>

class TUser;
class PMFCGI;
class Payload;
class QByteArray;

class StripeSubscription {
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
	StripeSubscription();
	StripeSubscription(StripeSubscription::Status state_);
	bool        isActive() const;
	std::string toString() const;
};

//TODO wrap in a class, so we can pass better error etc
class Stripe {
      public:
	std::string        error;
	std::string        response;
	StripeSubscription state;
	StripeSubscription disableSubscription(TUser* user);
	u32                getNextInvoiceTs(TUser* user);
	void               saveResponse(const QByteArray& res, u64 userId, std::string_view name);
	StripeSubscription hasActiveSubscription(TUser& user);
	std::string        stripeCustomerIdFetch(const TUser* user);
};

void enableSubscription(PMFCGI& status, Payload& payload);
void checkSubscription(PMFCGI& status, Payload& payload);
//void saveCustomer(PMFCGI& status, Payload& payload);
void requestPayment(PMFCGI& status, Payload& payload);
void activateSubscription(PMFCGI& status, Payload& payload);

//void createCheckoutSession ();

void stripeSubscriptionCheck();
void paddleWebhook(PMFCGI& status, Payload& payload);

#endif // STRIPE_H
