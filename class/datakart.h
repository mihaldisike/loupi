#ifndef HOME_ROY_PUBLIC_DITER_CLASS_DATAKART_H
#define HOME_ROY_PUBLIC_DITER_CLASS_DATAKART_H

#include "class/diteruser.h"

class Payload;

class DK {
      public:
	void         reset();
	DiterUserPtr user    = nullptr;
	Payload*     payload = nullptr;
};
DK& dk();

#endif // HOME_ROY_PUBLIC_DITER_CLASS_DATAKART_H
