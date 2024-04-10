#include "datakart.h"

static thread_local DK dataKart;

void DK::reset() {
	*this = DK();
	this->user = std::make_shared<TUser>();
}

DK& dk() {
	return dataKart;
}
