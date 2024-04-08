#include "diteruser.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "datakart.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/QStacker/httpexception.h"
#include "rbk/caching/apcu2.h"
#include "rbk/hash/salt.h"
#include "rbk/hash/sha.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/b64.h"

#include <crypt.h>

extern DB* mainDB;
using namespace std;

QByteArray crypt1_512(const QString& password, const std::string& salt) {
	crypt_data data;
	memset(&data, 0, sizeof(data));

	return crypt_r(password.toUtf8().data(), salt.c_str(), &data);
}

QByteArray crypt2_512(const QString& password) {
	auto sale = "$6$" + salt(16);
	return crypt1_512(password, sale);
}

vectorV2<DiterUser> DiterUser::getAdminAndManager() {
	vectorV2<DiterUser> users;
	if (users.empty()) {
		string sql = "SELECT * FROM users WHERE level IN ('admin','manager')";
		auto   res = mainDB->query(sql);
		for (auto& row : res) {
			DiterUser user;
			user.fromRow(row);
			users.push_back(user);
		}
	}

	return users;
}

bool DiterUser::canManage(u64 containerId) {
	if (isManager()) {
		return true;
	}
	getAllowedContainers();
	return allowedContainers.contain(containerId);
}

bool DiterUser::canManage(u64 containerId, const string& action) {
	if (!canManage(containerId)) {
		auditTrail(action, ErrorCode::privilegeError);
		return false;
	}
	return true;
}

u64 DiterUser::getId() const {
	return id;
}

ErrorCode DiterUser::getErrorCode() const {
	return errorCode;
}

std::string_view DiterUser::getErrorString() const {
	return asSWString(getErrorCode());
}

QString DiterUser::getErrorString(QString) const {
	return asString(getErrorCode());
}

string DiterUser::getName() const {
	auto part = email.split("@");
	return part[0].toStdString();
}

string DiterUser::getCrypt() const {
	return crypt;
}

void DiterUser::fromRow(const sqlRow& row) {
	row.rq("level", level);
	row.rq("id", id);
	row.rq("enabled", enabled);
	row.rq("email", email);
	row.rq("crypt", crypt);
}

ErrorCode DiterUser::fromEmail(const QStringAdt& _email) {
	SqlComposer c(mainDB);
	c.setTable("users");
	c.where->push("email", _email);
	auto row = mainDB->queryCacheLine2(c.composeSelectAll(), 0, false);
	if (row.empty()) {
		return ErrorCode::invalidEmail;
	}
	fromRow(row);
	return ErrorCode::ok;
}

QByteArray DiterUser::crypt2(const QString& email, const QString& password) {
	auto sale = salt(17);
	return crypt1(email, password, sale);
}

bool DiterUser::verifyPassword(const QString& _email, const QString& password, const QByteArray& hashed) const {
	auto salt = hashed.mid(0, 17).toStdString();
	auto c2   = crypt1(_email, password, salt);
	return c2 == hashed;
}

QByteArray DiterUser::crypt1(const QString& email, const QString& password, const std::string& salt) {
	auto base  = F8("{}{}{}{}", salt, email, password, conf().pp);
	auto sha   = sha256(base, true);
	auto final = F8("{}{}", salt, sha);
	return final;
}

bool DiterUser::isLogged() const {
	if (!enabled || errorCode != ErrorCode::ok) {
		return false;
	}
	return logged;
}

bool DiterUser::isManager() const {
	return level == Level::admin || level == Level::manager;
}

bool DiterUser::isAdmin() const {
	return level == Level::admin;
}

QByteArray DiterUser::serialize() {
	if (!isLogged()) {
		return {};
	}
	return QByteArray::number(id);
}

void DiterUser::deserialize(const QByteArray& in) {
	//on system reload is appropriate reload from db!!!
	//of course if we loaded from the session storage means is logged!
	logged = true;
	loadFromId(in.toULongLong());
}

DiterUserPtr DiterUser::createFromId(u64 id) {
	DiterUserPtr user = make_shared<DiterUser>();
	user->loadFromId(id);
	return user;
}

ErrorCode DiterUser::loadFromId(u64 id_) {
	SqlComposer c(mainDB);
	c.setTable("users");
	c.where->push("id", id_);
	auto row = mainDB->queryCacheLine2(c.composeSelectAll(), 0, false);
	if (row.empty()) {
		errorCode = ErrorCode::invalidState;
		return errorCode;
	}
	fromRow(row);
	errorCode = ErrorCode::ok;
	return errorCode;
}

//TODO at the moment we are NEVER checking again if the user got disabled or something, add something to manage this!
//In theory every X minute we should reload from DB the info
DiterUserPtr DiterUser::fromSession(const std::string& sessionId) {
	auto user = apcuFetch<DiterUser>(sessionId);
	if (!user) {
		userAuditTrail(0, "Invalid session", ErrorCode::invalidSession);
		return nullptr;
	}
	//we can not audit trail here! else each page view will be logged!
	//userAuditTrail(user->getId(), "user from session", "ok");

	return user;
}

ErrorCode DiterUser::login(const QString& _email, const QString& password) {
	SqlComposer c(mainDB);
	c.setTable("users");
	c.where->push("email", _email);
	auto row = mainDB->queryCacheLine2(c.composeSelectAll(), conf().devel.sqlCache, false);
	if (row.empty()) {
		errorCode = ErrorCode::invalidEmail;
		userAuditTrail(getId(), F("user {} FAILED login", _email), errorCode);
		return errorCode;
	}

	auto hashed = row["hashed"];
	if (!verifyPassword(_email, password, hashed)) {
		errorCode = ErrorCode::invalidPassword;
		userAuditTrail(getId(), F("user {} FAILED login", _email), errorCode);
		return errorCode;
	}

	errorCode = ErrorCode::ok;
	logged    = true;
	fromRow(row);
	if (!conf().devel.noAuditTrailOnLogin) {
		userAuditTrail(getId(), F("user {} SUCCESSFULL login", _email), errorCode);
	}
	return errorCode;
}

string DiterUser::registerSession() {
	userAuditTrail(getId(), F("user {} session stored", email), ErrorCode::ok);
	//we will just concat the microtime at the end of the salt to be sure is unique...
	sessionId = F("{}{}", salt(32), QDateTime::currentMSecsSinceEpoch());
	apcuStore(sessionId, *this, conf().userSessionTTL, true);
	return sessionId;
}

void DiterUser::logout() {
	//until this thread is over, we still have something around so better flat out the session
	userAuditTrail(getId(), F("user {} session terminated", email), ErrorCode::ok);
	id     = 0;
	logged = 0;
	apcuRemove(sessionId);
	dk().payload->headers.deleteCookie("session");
}

ErrorCode DiterUser::associateContainer(u64 containerId, DiterUser& user) {
	if (!isManager()) {
		userAuditTrail(getId(), F("FAILED to associate container {} to {}", containerId, user.email), ErrorCode::privilegeError);
		return ErrorCode::privilegeError;
	}

	SqlComposer c(mainDB);
	c.setTable("user_has_container");
	c.push("userId", user.getId());
	c.push("containerId", containerId);
	mainDB->query(c.composeInsert());

	userAuditTrail(getId(), F("SUCCESSFULLY associate container {} to {}", containerId, user.email), ErrorCode::ok);

	return ErrorCode::ok;
}

ErrorCode DiterUser::dissociateContainer(u64 containerId, DiterUser& user) {
	if (!isManager()) {
		userAuditTrail(getId(), F("FAILED to dissociated container {} to {}", containerId, user.email), ErrorCode::privilegeError);
		return ErrorCode::privilegeError;
	}

	SqlComposer c(mainDB);
	c.setTable("user_has_container");
	c.where->push("userId", user.getId());
	c.where->push("containerId", containerId);
	mainDB->query(c.composeDelete());

	userAuditTrail(getId(), F("SUCCESSFULLY dissociated container {} to {}", containerId, user.email), ErrorCode::ok);

	return ErrorCode::ok;
}

void DiterUser::deleteUser() {
	auto sql = F("DELETE FROM user_has_container WHERE userId = {}", id);
	mainDB->query(sql);

	sql = F("DELETE FROM users WHERE id = {}", id);
	mainDB->query(sql);

	userAuditTrail(getId(), F("user {} deleted", email), ErrorCode::ok);
}

DiterUser DiterUser::createUser(const QString& _email, const QString& password, DiterUser::Level _level) {
	DiterUser user;
	if (!isManager()) {
		auditTrail(F("blocked user {} creation", _email), ErrorCode::privilegeError);
		if (!conf().devel.testMODE) {
			logout();
			throw HttpException("The abuse has been reported");
		}
		user.errorCode = ErrorCode::privilegeError;

		return user;
	}

	{
		//check if the user already exists
		SqlComposer c(mainDB);
		c.setTable("users");
		c.where->push("email", _email);
		auto res = mainDB->queryCacheLine2(c.composeSelect("id"), 0, false);
		if (!res.empty()) {
			user.errorCode = ErrorCode::emailAlreadyExists;
			userAuditTrail(getId(), F("blocked user {} creation", _email), user.errorCode);
			return user;
		}
	}

	user.enabled = true;

	SqlComposer c(mainDB);
	c.setTable("users");
	c.push("email", _email);
	c.push({{"hashed"}, SScol::Value{base64this(crypt2(_email, password)).toStdString(), true}});
	{
		//until we can use the cpp session storage we will use the htaccess system
		auto crypt2 = crypt2_512(password);
		c.push({{"crypt"}, SScol::Value{base64this(crypt2).toStdString(), true}});
	}

	c.push("enabled", user.enabled);
	c.push("level", _level);
	mainDB->query(c.composeInsert());

	user.email     = _email;
	user.id        = mainDB->lastId();
	user.errorCode = ErrorCode::ok;

	userAuditTrail(getId(), F("user {} created", _email), ErrorCode::ok);

	return user;
}

bool DiterUser::changePassword(const QString& password) {
	SqlComposer c(mainDB);
	c.setTable("users");
	c.where->push("email", email);
	c.push({{"hashed"}, SScol::Value{base64this(crypt2(email, password)).toStdString(), true}});
	{
		//until we can use the cpp session storage we will use the htaccess system
		auto crypt2 = crypt2_512(password);
		c.push({{"crypt"}, SScol::Value{base64this(crypt2).toStdString(), true}});
	}
	mainDB->query(c.composeUpdate());
	return true;
}

void DiterUser::setUA(const std::string& newUA) {
	UA = newUA;
}

void DiterUser::setIP(const std::string& newIP) {
	IP = newIP;
}

std::string DiterUser::getUA() const {
	return UA;
}

void DiterUser::auditTrail(const std::string& action, ErrorCode error) const {
	userAuditTrail(getId(), getIP(), getUA(), action, error);
}

std::string DiterUser::getIP() const {
	return IP;
}

void DiterUser::setErrorCode(ErrorCode newErrorCode) {
	errorCode = newErrorCode;
}

void DiterAdmin::initialAdminSetup(const QStringAdt& _email, const QString& password) {
	//this function can be called ONLY on an empty user table!
	auto sql = "SELECT COUNT(*) as c FROM users"s;
	if (mainDB->queryCacheLine2(sql, 0, true).rq<uint>("c") == 0) {
		level = admin;
		email = _email;
		createUser(_email, password, DiterUser::admin);
		promoteToAdmin();
	} else {
		userAuditTrail(0, "admin account creation blocked, users table is not empty", ErrorCode::invalidState);
	}
}

void DiterAdmin::promoteToAdmin() {
	SqlComposer c(mainDB);
	c.setTable("users");
	c.push("level", "admin");
	c.where->push("email", email);
	mainDB->query(c.composeUpdate());
	userAuditTrail(0, F("{} promoted to admin", email), ErrorCode::ok);
}

const vectorV2<u64>& DiterUser::getAllowedContainers() {
	//there is no point in caching this ATM, I do not see a valid reason
	allowedContainers.clear();

	//load the list of allowed containers
	string sql;
	if (isManager()) {
		sql = "SELECT id as containerId FROM containers WHERE doNotShow = 0 ORDER BY domain ASC"s;
	} else {
		SqlComposer c(mainDB);
		c.setTable("user_has_container_view");
		c.where->push("userId", getId());
		sql = c.composeSelectAll() + " ORDER BY domain ASC";
	}

	//we really do not want cache on those operation...!
	auto res = mainDB->queryCache2(sql, 0);
	for (auto& row : res) {
		u64 containerId;
		row.rq("containerId", containerId);
		allowedContainers.push_back(containerId);
	}

	return allowedContainers;
}

QString DiterUser::getEmail() const {
	return email;
}

/**
 * This is the list of user authorized to handle a certain container
 * @brief DiterUser::getUser4Container
 * @param id
 * @return
 */
vectorV2<DiterUser> DiterUser::getUser4Container(u64 id) {
	auto users = getAdminAndManager();

	SqlComposer c(mainDB);
	c.setTable("user_has_container");
	c.where->push("containerId", id);
	auto res = mainDB->query(c.composeSelectAll());
	for (auto& row : res) {
		u64 userId;
		row.rq("userId", userId);
		auto user = DiterUser::createFromId(userId);
		if (user->errorCode == ErrorCode::ok) {
			users.push_back(*user);
		}
	}
	return users;
}
