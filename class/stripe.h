#ifndef STRIPE_H
#define STRIPE_H

class PMFCGI;
class Payload;
void enableSubscription(PMFCGI& status, Payload& payload);
void checkSubscription(PMFCGI& status, Payload& payload);
//void saveCustomer(PMFCGI& status, Payload& payload);
void requestPayment(PMFCGI& status, Payload& payload);
void activateSubscription(PMFCGI& status, Payload& payload);
//void createCheckoutSession ();

class Stripe {
      public:
	Stripe();
};

#endif // STRIPE_H
