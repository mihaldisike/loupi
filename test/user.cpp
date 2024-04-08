#include "user.h"
#include "class/datakart.h"
#include "class/diteruser.h"
#include "config.h"
#include "rbk/caching/apcu2.h"
#include "rbk/minMysql/min_mysql.h"

using namespace std;

extern DB* mainDB;

void clearDBFromUser() {
	//you CAN NOT truncate a table with foreign key -.-
	mainDB->query("DELETE FROM user_has_container;");
	mainDB->query("DELETE FROM users;");
	//so we have to reset the next autoinc
	mainDB->query("ALTER TABLE users AUTO_INCREMENT = 1;");
}

void createUser() {
	clearDBFromUser();
	DiterAdmin admin;
	admin.initialAdminSetup("admin", "123");

	admin.login("admin", "123");
	admin.createUser("geppetto", "malinky", DiterUser::manager);

	admin.createUser("pinocchio", "malinky", DiterUser::manager);

	DiterUser user;
	user.login("geppetto", "malinky");

	if (user.getId() != 2) {
		qCritical() << "invalid user id assigned, expected 2 got " << user.getId();
	}
	if (user.getErrorCode() != ErrorCode::ok) {
		qCritical() << "invalid error code, expected ok got" << user.getErrorString(QString());
	}
};

void registerUserDuplicationError() {
	clearDBFromUser();

	DiterAdmin admin;
	admin.initialAdminSetup("admin", "123");

	admin.login("admin", "123");
	auto user1 = admin.createUser("geppetto", "malinky",DiterUser::manager);
	if (user1.getId() != 2) {
		qCritical() << "invalid user id assigned exptected 1 got" << user1.getId();
	}

	auto user2 = admin.createUser("geppetto", "malinky2",DiterUser::manager);
	if (user2.getId() != 0) {
		qCritical() << "USer should not have been created";
	}
	if (user2.getErrorCode() != ErrorCode::emailAlreadyExists) {
		qCritical() << "invalid error code expected emailAlreadyExists got" << user2.getErrorString(QString());
	}
}

void deleteUser() {
	DiterUser u;
	u.fromEmail("geppetto");
	u.deleteUser();

	auto sql = "SELECT COUNT(*) as c FROM users WHERE email = 'geppetto' "s;
	auto row = mainDB->queryCacheLine2(sql, 0);
	if (row["c"] != "0") { //we can not delete the admin user, which is the actor
		qCritical() << "user not deleted";
	}
};

std::string loginUser() {
	DiterUser user;
	auto      errorCode = user.login("geppetto", "malinky");
	if (user.getId() != 2) {
		qCritical() << "invalid user id assigned expected 2 got " << user.getId();
	}
	if (errorCode != ErrorCode::ok) {
		qCritical() << "invalid error code expected ok got" << user.getErrorString(QString());
	}
	return user.registerSession();
};

void checkSession(const std::string& sessionId, bool success) {
	auto user = apcuFetch<DiterUser>(sessionId);
	if (success) {
		if (user->getId() != 2) {
			qCritical() << "invalid user id reloaded from session";
		}
		if (user->isManager()) {
			qCritical() << "invalid admin flag reloaded from session, should be false";
		}
		if (!user->isLogged()) {
			qCritical() << "invalid logged flag reloaded from session, should be true";
		}
	} else {
		if (user) {
			qCritical() << "invalid user session, should be null";
		}
	}
}

void logoutUser(const std::string& sessionId) {
	auto user = apcuFetch<DiterUser>(sessionId);
	user->logout();
};

void userTest() {
	//test block 1
	{
		registerUserDuplicationError();
	}
	//test block 2
	{
		createUser();
		auto sessionId = loginUser();
		checkSession(sessionId, true);
		logoutUser(sessionId);
		deleteUser();
	}
}

void registerAdminSession() {
	DiterUser user;
    if(user.fromEmail(conf().mainAdmin) != ErrorCode::ok){
        throw ExceptionV2("Ma che fai mi prendi in giro ? L'utente admin nel config non esiste nel db !!!");
    }
	user.setIP("127.0.0.1");
	user.setUA("test UA");
	dk().user = std::make_shared<DiterUser>(user);
}

void registerUserSession(const QString& mail) {
	DiterUser user;
	if (mail.isEmpty()) {
		user.fromEmail("geppetto");
	} else {
		user.fromEmail(mail);
	}

	user.setIP("127.0.0.1");
	user.setUA("test UA");
	dk().user = std::make_shared<DiterUser>(user);
}
