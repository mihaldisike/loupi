#ifndef STRIPE_H
#define STRIPE_H

class PMFCGI;
class Payload;
void enableSubscription(PMFCGI& status, Payload& payload);

class Stripe {
      public:
	Stripe();
};

#endif // STRIPE_H
