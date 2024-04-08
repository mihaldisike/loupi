#ifndef HOME_ROY_PUBLIC_DITER_MAIL_MAILACCOUNTMANAGER_H
#define HOME_ROY_PUBLIC_DITER_MAIL_MAILACCOUNTMANAGER_H

#include "class/ErrorCode.h"
#include "rbk/log/log.h"
#include <QString>

class Container;
class MailAccountManager {
      public:
	ErrorCode createEmail(const Container& container, const QString& user, const QString& password);
	bool      updatePassword(const Container& container, const QString& username, const QString& password);
	bool      isDomainIsRegistered(const Container& container);
	bool      registerDomain(const Container& container);
	bool      deleteEmail(const Container& container, const QString& user);
	bool      checkDuplicate(const Container& container, const QString& user);

	Log logs;

      private:
};
QByteArray crypt2(const QString& password);

#endif // HOME_ROY_PUBLIC_DITER_MAIL_MAILACCOUNTMANAGER_H
