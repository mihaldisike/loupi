#ifndef HOME_ROY_PUBLIC_DITER_HANDLER_CONTAINER_H
#define HOME_ROY_PUBLIC_DITER_HANDLER_CONTAINER_H

#include "class/container.h"
#include "rbk/HTTP/router.h"

class PMFCGI;
class Payload;

void createContainer(PMFCGI& status, Payload& payload);
void manageContainer(PMFCGI& status, Payload& payload);
void getContainerStatus(PMFCGI& status, Payload& payload);
void removeContainer(PMFCGI& status, Payload& payload);
void regenHTAccess(PMFCGI& status, Payload& payload);

class CreateContainerFromJson : public RequestBase {
      public:
	Container                    container;
	std::shared_ptr<RequestBase> create() const override;
	void                         immediate(PMFCGI& status, Payload& payload) override;
	void                         deferred() override;
};

#endif // HOME_ROY_PUBLIC_DITER_HANDLER_CONTAINER_H
