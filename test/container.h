#ifndef HOME_ROY_PUBLIC_DITER_TEST_CONTAINER_H
#define HOME_ROY_PUBLIC_DITER_TEST_CONTAINER_H

#include "class/ErrorCode.h"

void      clearDBFromContainer();
ErrorCode createContainer();
ErrorCode createContainerDBOnly();
void      associateContainerOK();
void      containerTest();
#endif // HOME_ROY_PUBLIC_DITER_TEST_CONTAINER_H
