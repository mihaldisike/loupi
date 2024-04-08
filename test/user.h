#ifndef HOME_ROY_PUBLIC_DITER_TEST_USER_H
#define HOME_ROY_PUBLIC_DITER_TEST_USER_H

#include <QString>

void clearDBFromUser();
void userTest();
void createUser();

void registerAdminSession();
void registerUserSession(const QString& mail = QString());

#endif // HOME_ROY_PUBLIC_DITER_TEST_USER_H
