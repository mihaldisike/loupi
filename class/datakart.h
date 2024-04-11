#ifndef HOME_ROY_PUBLIC_DITER_CLASS_DATAKART_H
#define HOME_ROY_PUBLIC_DITER_CLASS_DATAKART_H

#include "class/tuser.h"

class Payload;
class PMFCGI;

class DK {
      public:
	void         reset();
	DiterUserPtr user    = nullptr;
	Payload*     payload = nullptr;
	PMFCGI*      status  = nullptr;
};
DK& dk();

#endif // HOME_ROY_PUBLIC_DITER_CLASS_DATAKART_H
