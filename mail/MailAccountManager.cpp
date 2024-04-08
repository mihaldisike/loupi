#include "MailAccountManager.h"
#include "class/container.h"
#include "class/datakart.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "rbk/QStacker/httpexception.h"
#include "rbk/fmtExtra/customformatter.h"
#include "rbk/hash/salt.h"
#include "rbk/hash/sha.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/executor.h"
#include <crypt.h>

extern DB* mainDB;
using namespace std;

//Similar to the one in user, but we do not have the pepper here, only salt, and they are based ONLY on the password

//result should be somethig like that
//{SHA256-CRYPT}$5$wpWyoiEXO8w9KYlz$HGecAmXnBsOchSMUXZg3rG474jVSgUXakzIjWAeS8LC
//https://doc.dovecot.org/configuration_manual/authentication/password_schemes/
//use to test
//doveadm pw -s SHA256-CRYPT -p geppetto

QByteArray crypt1(const QString& password, const std::string& salt) {
	crypt_data data;
	auto       le0 = sizeof(data);
	memset(&data, 0, le0);

	auto p8 = password.toUtf8();

	//printf("pass: %s \t Salt: %s \n", p8.constData(), salt.c_str());

	//For *REASON* some absolute idiot decided to export this function, so there is no error if you omit to link, until you execute and accede to 0x0
	auto sha = crypt_r(p8.constData(), salt.c_str(), &data);

	//because using a standard sintax was to difficult...
	auto final = F8("{{SHA256-CRYPT}}{}", sha);
	return final;
}

QByteArray crypt2(const QString& password) {
	auto sale = "$5$" + salt(16);
	return crypt1(password, sale);
}

ErrorCode MailAccountManager::createEmail(const Container& container, const QString& user, const QString& password) {

	if (!dk().user->canManage(container.id, F("user can not create email for {}", container.getDomain()))) {
		logs.used = true;
		dk().user->logout();
		if (!conf().devel.testMODE) {
			throw HttpException("The abuse has been reported");
		}
		return ErrorCode::privilegeError;
	}

	if (checkDuplicate(container, user)) {
		logs.used = true;
		return ErrorCode::emailAlreadyExists;
	}

	if (!isDomainIsRegistered(container)) {
		registerDomain(container);
	}

	auto username     = F16("{}@{}", user, container.getDomain());
	auto maildir      = F16("{}/{}/", container.getDomain(), user);
	auto passwordHash = crypt2(password);

	try {
		{
			SqlComposer c(mainDB);
			c.setTable("postfix.alias");
			c.push("domain", container.getDomain());
			c.push("address", username);
			c.push("goto", username);
			c.push("active", 1);
			auto sql = c.composeInsert();
			mainDB->query(sql);
		}
		{
			SqlComposer c(mainDB);
			c.setTable("postfix.mailbox");
			c.push("username", username);
			c.push("password", passwordHash);
			c.push("name", user);
			c.push("maildir", maildir);
			c.push("quota", 0); //unlimited
			c.push("local_part", user);
			c.push("domain", container.getDomain());
			c.push("active", 1);
			c.push("password_expiry", "2099-01-01 00:00:00");
			auto sql = c.composeInsert();
			mainDB->query(sql);
		}
	} catch (exception& e) {

		dk().user->auditTrail(F("failed to create email for {} - error : {} \n log: {}", username, e.what(), logs.serialize()), ErrorCode::invalidState);
		//something bad happened -.-
	}
	logs.used = true;
	userAuditTrail(dk().user->getId(), "created email " + username, ErrorCode::ok);
	return ErrorCode::ok;
}

bool MailAccountManager::updatePassword(const Container& container, const QString& username, const QString& password) {
	if (!dk().user->canManage(container.id, F("user can not update email password for {}", container.getDomain()))) {
		dk().user->logout();
		if (!conf().devel.testMODE) {
			throw HttpException("The abuse has been reported");
		}
		return false;
	}

	if (!username.contains("@" + container.getDomain())) {
		dk().user->auditTrail("user tried to access non owned domain", ErrorCode::privilegeError);
		dk().user->logout();
		if (!conf().devel.testMODE) {
			throw HttpException("The abuse has been reported");
		}
		return false;
	}

	auto passwordHash = crypt2(password);

	SqlComposer c(mainDB);
	c.setTable("postfix.mailbox");
	c.where->push("username", username);
	c.push("password", passwordHash);
	auto sql = c.composeUpdate();
	mainDB->query(sql);
	if (mainDB->getAffectedRows() == 0) {
		dk().user->auditTrail(F("user tried to update non existing email password for {}", username), ErrorCode::invalidEmail);
		return false;
	}
	dk().user->auditTrail(F("updated email password for {}", username), ErrorCode::ok);
	return true;
}

bool MailAccountManager::isDomainIsRegistered(const Container& container) {
	SqlComposer c(mainDB);
	c.setTable("postfix.domain");
	c.where->push("domain", container.getDomain());
	auto sql = c.composeSelect("domain");
	auto res = mainDB->queryCacheLine2(sql, 0, false);
	return !res.empty();
}

bool MailAccountManager::registerDomain(const Container& container) {
	Log log;
	log.section = __func__;

	SqlComposer c(mainDB);
	c.setTable("postfix.domain");
	c.push("domain", container.getDomain());
	c.push("description", "");
	c.push("aliases", 0);
	c.push("mailboxes", 0);
	c.push("maxquota", 0);
	c.push("quota", 100000000000);
	c.push("transport", "virtual");
	c.push("backupmx", 0);
	c.push("active", 1);
	c.push("password_expiry", -1);
	auto sql = c.composeInsert();
	mainDB->query(sql);

	log.subLogs.push_back(execute(F16("sudo mkdir -p /var/mail/{}", container.getDomain())));
	log.subLogs.push_back(execute(F16("sudo chown 501:501 /var/mail/{}", container.getDomain())));

	log.setEnd();

	logs.push(log);
	return true;
}

bool MailAccountManager::checkDuplicate(const Container& container, const QString& user) {
	auto username = F16("{}@{}", user, container.getDomain());

	SqlComposer c(mainDB);
	c.setTable("postfix.mailbox");
	c.where->push("username", username);
	auto sql   = c.composeSelect("COUNT(*) as c");
	auto count = mainDB->queryCacheLine2(sql, 0, false).rq<uint>("c");
	if (count > 0) {
		//tbh is not really needed to log this but is good to have it
		userAuditTrail(dk().user->getId(), "tried to create a duplicated email", ErrorCode::emailAlreadyExists);
		return true;
	}
	return false;
}
