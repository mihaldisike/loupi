#include "mail.h"
#include "class/container.h"
#include "class/diteruser.h"
#include "mail/MailAccountManager.h"
#include "rbk/minMysql/min_mysql.h"
#include "test/container.h"
#include "test/user.h"

using namespace std;

extern DB* mainDB;

void mailTest() {

	MailAccountManager mail;
	auto               m = crypt2("bau");
	qDebug() << "password:" << m;

	return;
	clearDBFromUser();
	clearDBFromContainer();
	clearDBFromEmail();

	createUser();
	registerAdminSession();
	//createContainer();
	associateContainerOK();

	auto container = Container::fromDomain("geppetto.com");

	// DiterUser admin;
	// admin.fromEmail("admin");

	// DiterUser user;
	// user.fromEmail("geppetto");

	//admin try to create the email
	MailAccountManager manager;
	if (manager.createEmail(container, "geppetto", "malinky") != ErrorCode::ok) {
		qCritical() << "admin could not create the email";
	}

	//user try to create an email
	registerUserSession();
	if (manager.createEmail(container, "geppetto2", "malinky") != ErrorCode::ok) {
		qCritical() << "user could not create the email";
	}

	//user try to create a duplicated email
	if (manager.createEmail(container, "geppetto2", "malinky") != ErrorCode::emailAlreadyExists) {
		qCritical() << "user could create a duplicated email";
	}

	//a foreign user try to create an email
	registerUserSession("pinocchio");
	if (manager.createEmail(container, "geppetto3", "malinky") != ErrorCode::privilegeError) {
		qCritical() << "foreign user could create an email";
	}

	//connect via IMAP and SMTP to check if is working

	//user update the password

	//user delete the email
}

void clearDBFromEmail() {
	auto sql = "DELETE FROM postfix.alias";
	mainDB->query(sql);

	sql = "DELETE FROM postfix.mailbox";
	mainDB->query(sql);
}
