#include "tuser.h"
#include "class/stripe.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "datakart.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/QStacker/httpexception.h"
#include "rbk/caching/apcu2.h"
#include "rbk/hash/salt.h"
#include "rbk/hash/sha.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/b64.h"
#include <QCryptographicHash>
#include <crypt.h>

extern DB* mainDB;
extern DB* dbGeonames;
using namespace std;

// vectorV2<DiterUser> DiterUser::getAdminAndManager() {
// 	vectorV2<DiterUser> users;
// 	if (users.empty()) {
// 		string sql = "SELECT * FROM users WHERE level IN ('admin','manager')";
// 		auto   res = mainDB->query(sql);
// 		for (auto& row : res) {
// 			DiterUser user;
// 			user.fromRow(row);
// 			users.push_back(user);
// 		}
// 	}

// 	return users;
// }

u64 TUser::getId() const {
	return id;
}

ErrorCode TUser::getErrorCode() const {
	return errorCode;
}

std::string_view TUser::getErrorString() const {
	return asSWString(getErrorCode());
}

QString TUser::getErrorString(QString) const {
	return asString(getErrorCode());
}

string TUser::getName() const {
	return name;
}

string TUser::getSurname() const {
	return surname;
}

string TUser::getFullName() const {
	return name + " " + surname;
}

void TUser::fromRow(const SqlRowV2& row) {
	row.rq("type", type);
	row.rqe("duty", duty);
	row.rq("id", id);
	row.rq("status", status);
	row.rq("email", email);
	row.rq("name", name);
	row.rq("surname", surname);
	row.rq("geoname_cid", geoname_cid);
	row.rq("geoname_cid_temporary", geoname_cid_temporary);
	row.rq("phone", phone);
	row.rq("is_verified_email", is_verified_email);
	row.rq("is_verified_phone", is_verified_phone);
	row.rq("is_verified_OTP", is_verified_OTP);
	row.rq("subscriptionValidUntil", subscriptionValidUntil);
	//row.rq("stripeNextInvoice", stripeNextInvoice);
	row.rq("stripeCustomerId", stripeCustomerId);
}

SqlComposer TUser::toRow(const QString* password) const {
	SqlComposer c(mainDB);
	c.setTable("user");
	c.push("name", name);
	c.push("surname", surname);
	c.push("email", email);
	if (password) {
		c.push({{"hashed"}, SScol::Value{base64this(crypt2(email, *password)).toStdString(), true}});
	}
	c.push("status", status);
	c.push("type", type);
	c.push("geoname_cid", geoname_cid);
	c.push("geoname_cid_temporary", geoname_cid_temporary);
	c.push("phone", phone);
	//c.push("stripeNextInvoice", stripeNextInvoice);
	return c;
}

ErrorCode TUser::fromEmail(const QStringAdt& _email) {
	SqlComposer c(mainDB);
	c.setTable("user");
	c.where->push("email", _email);
	auto row = mainDB->queryCacheLine2(c.composeSelectAll(), 0, false);
	if (row.empty()) {
		return ErrorCode::invalidEmail;
	}
	fromRow(row);
	return ErrorCode::ok;
}

QByteArray TUser::crypt2(const QString& email, const QString& password) {
	auto sale = salt(17);
	return crypt1(email, password, sale);
}

bool TUser::verifyPassword(const QString& _email, const QString& password, const QByteArray& hashed) const {
	auto salt = hashed.mid(0, 17).toStdString();
	auto c2   = crypt1(_email, password, salt);
	return c2 == hashed;
}

QByteArray TUser::crypt1(const QString& email, const QString& password, const std::string& salt) {
	auto base  = F8("{}{}{}{}", salt, email, password, conf().pp);
	auto sha   = sha256(base, true);
	auto final = F8("{}{}", salt, sha);
	return final;
}

bool TUser::can(Action action) const {
	switch (action) {
	case Action::manageStaff:
		return isA(Duty::sudosu);
	case Action::manageUser:
		return isAtLeast(Duty::sRed);
	}
	return false;
}

bool TUser::isA(std::vector<Duty> _duties) const {
	auto curDt = getDuty();
	for (auto& _duty : _duties) {
		if (curDt == _duty) {
			return true;
		}
	}
	return false;
}
// This control the Duty passed
bool TUser::isA(Duty _duty) const {
	return getDuty() == _duty;
}

bool TUser::isManager() {
	return isA(Type::Manager);
}

bool TUser::isAtLeast(Duty _duty) const {
	auto cur = to_underlying(getDuty());
	auto min = to_underlying(_duty);
	return cur <= min;
}

bool TUser::isLogged() const {
	if (errorCode != ErrorCode::ok) {
		return false;
	}
	return logged;
}

QByteArray TUser::serialize() {
	if (!isLogged()) {
		return {};
	}
	return QByteArray::number(id);
}

// This control the type passed
bool TUser::isA(Type _type) const {
	return getType() == _type;
}

void TUser::deserialize(const QByteArray& in) {
	//on system reload is appropriate reload from db!!!
	//of course if we loaded from the session storage means is logged!
	logged = true;
	loadFromId(in.toULongLong());
}

DiterUserPtr TUser::createFromId(u64 id) {
	DiterUserPtr user = make_shared<TUser>();
	user->loadFromId(id);
	return user;
}

ErrorCode TUser::loadFromId(u64 id_) {
	SqlComposer c(mainDB);
	c.setTable("user");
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
DiterUserPtr TUser::fromSession(const std::string& sessionId) {
	//first look up is to get the user Id from the sessionId
	auto userId = fetchPOD(sessionId);
	if (!userId) {
		userAuditTrail(0, "Invalid session", ErrorCode::invalidSession);
		return nullptr;
	}

	auto user = apcuFetch<TUser>("userId:" + userId.value);
	if (!user) {
		userAuditTrail(0, "Invalid session", ErrorCode::invalidSession);
		return nullptr;
	}
	//we can not audit trail here! else each page view will be logged!
	//userAuditTrail(user->getId(), "user from session", "ok");

	return user;
}

ErrorCode TUser::login(const QString& _email, const QString& password) {
	SqlComposer c(mainDB);
	c.setTable("user");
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

string TUser::registerSession() {
	userAuditTrail(getId(), F("user {} session stored", email), ErrorCode::ok);
	//we will just concat the microtime at the end of the salt to be sure is unique...
	sessionId = F("{}{}", salt(32), QDateTime::currentMSecsSinceEpoch());
	apcuStore("userId:" + QString::number(id), *this, conf().userSessionTTL, true);
	APCU::Row row;
	row.setPOD(QByteArray::number(getId()));
	row.key = sessionId;
	row.setTTL(conf().userSessionTTL);
	row.persistent = true;

	apcuStore(row);

	return sessionId;
}

void TUser::logout() {
	//until this thread is over, we still have something around so better flat out the session
	userAuditTrail(getId(), F("user {} session terminated", email), ErrorCode::ok);
	id     = 0;
	logged = 0;
	apcuRemove(sessionId);
	dk().payload->headers.deleteCookie("session");
}

ErrorCode TUser::fromJson(const boost::json::object& json) {
	name        = asString(json.at("name"));
	surname     = asString(json.at("surname"));
	bool okay   = false;
	geoname_cid = QS(json.at("geoname_cid")).toUInt(&okay);
	if (!okay) {
		throw HttpException("Seems you live on the moon");
	}
	email = QS(json.at("email")).trimmed();
	//duty  = magic_enum::fromString<TUser::Duty>(QS(json, "duty"));
	type = magic_enum::fromString<TUser::Type>(QS(json, "type"));
	return ErrorCode::ok;
}

void TUser::deleteUser() {
	auto sql = F("DELETE FROM user_has_container WHERE userId = {}", id);
	mainDB->query(sql);

	sql = F("DELETE FROM user WHERE id = {}", id);
	mainDB->query(sql);

	userAuditTrail(getId(), F("user {} deleted", email), ErrorCode::ok);
}

//this will be used for  registration of admin users
TUser& TUser::createUser(TUser& user, const QString& password) const {
	if (getDuty() != Duty::sudosu) {
		auto msg = F("Logged in user {} blocked from user {} creation", email, user.email);
		auditTrail(msg, ErrorCode::privilegeError);
		if (!conf().devel.testMODE) {
			const_cast<TUser*>(this)->logout();
			throw HttpException("The abuse has been reported");
		}
		user.errorCode = ErrorCode::privilegeError;

		return user;
	}

	{
		if (exists(user.email)) {
			user.errorCode = ErrorCode::emailAlreadyExists;
			auto msg       = F("Logged in user {}, error {} creating user {} ", email, user.errorCode, user.email);
			userAuditTrail(getId(), msg, user.errorCode);
			return user;
		}
	}

	auto sqlComp = toRow(&password);
	sqlComp.push("registered", QDateTime::currentSecsSinceEpoch());
	string sql = sqlComp.composeInsert();
	mainDB->query(sql);

	user.id        = mainDB->lastId();
	user.errorCode = ErrorCode::ok;

	userAuditTrail(getId(), F("user {} created", user.email), ErrorCode::ok);

	return user;
}

//without using a user manager to create
void TUser::userRegistration(const QString& password) {
	{
		//check if the user already exists
		if (exists(email)) {
			errorCode = ErrorCode::emailAlreadyExists;
			userAuditTrail(getId(), F("blocked user {} creation", email), errorCode);
			//return null;
		}
	}

	status = Status::enabled;

	auto sqlComp = toRow(&password);
	sqlComp.push("registered", QDateTime::currentSecsSinceEpoch());
	string sql = sqlComp.composeInsert();
	mainDB->query(sql);

	id        = mainDB->lastId();
	errorCode = ErrorCode::ok;

	userAuditTrail(getId(), F("user {} created", email), ErrorCode::ok);
}

bool TUser::changePassword(const QString& password) {
	SqlComposer c(mainDB);
	c.setTable("user");
	c.where->push("email", email);
	c.push({{"hashed"}, SScol::Value{base64this(crypt2(email, password)).toStdString(), true}});
	mainDB->query(c.composeUpdate());
	return true;
}

void TUser::setUA(const std::string& newUA) {
	UA = newUA;
}

void TUser::setIP(const std::string& newIP) {
	IP = newIP;
}

std::string TUser::getUA() const {
	return UA;
}

void TUser::auditTrail(const std::string& action, ErrorCode error) const {
	userAuditTrail(getId(), getIP(), getUA(), action, error);
}

std::string TUser::getIP() const {
	return IP;
}

void TUser::setErrorCode(ErrorCode newErrorCode) {
	errorCode = newErrorCode;
}

void DiterAdmin::initialAdminSetup(const QStringAdt& _email, const QString& password) {
	//this function can be called ONLY on an empty user table!
	auto sql = "SELECT COUNT(*) as c FROM user"s;
	if (mainDB->queryCacheLine2(sql, 0, true).rq<uint>("c") == 0) {
		duty   = Duty::sudosu;
		type   = Type::Manager;
		email  = _email;
		duty   = Duty::sudosu;
		type   = Type::Manager;
		status = Status::enabled;
		createUser(*this, password);
	} else {
		userAuditTrail(0, "admin account creation blocked, users table is not empty", ErrorCode::invalidState);
	}
}

QString TUser::getEmail() const {
	return email;
}

TUser::Duty TUser::getDuty() const {
	return duty;
}

TUser::Type TUser::getType() const {
	return type;
}

bool TUser::isSudosu() const {
	return getDuty() == Duty::sudosu;
}

bool TUser::isEnabled() const {
	return status == Status::enabled;
}

bool TUser::isPending() const {
	return status == Status::pending;
}

bool TUser::isSuspended() const {
	return status == Status::suspended;
}

bool TUser::isVerifiedEmail() const {
	return is_verified_email;
}

bool TUser::isVerifiedPhone() const {
	return is_verified_phone;
}

bool TUser::isSubscriptionActive() const {
	//add 2 days of grace time, in case stripe has some delay or whatever
	return (subscriptionValidUntil + 3600 * 24 * 2) > QDateTime::currentSecsSinceEpoch();
}

bool TUser::isEnabled2Fa() const {
	return is_verified_OTP;
}

QString TUser::genEmailVerifyCode() const {
	auto base = F8("{}{}{}", email, id, conf().pp);
	auto hex  = QCryptographicHash::hash(base, QCryptographicHash::Algorithm::Sha1).toHex();
	hex.truncate(8);
	return hex;
}

bool TUser::verifyEmail(const QString& code) {
	auto ref = genEmailVerifyCode();
	if (ref == code) {
		setMailVerified();
		return true;
	}

	return false;
}

void TUser::setMailVerified() {
	is_verified_email = true;
	SqlComposer c(mainDB);
	c.setTable("user");
	c.where->push("id", id);
	c.push("is_verified_email", is_verified_email);
	mainDB->query(c.composeUpdate());
}

void TUser::set2FAEnabled() {
	is_verified_OTP = true;
	SqlComposer c(mainDB);
	c.setTable("user");
	c.where->push("id", id);
	c.push("is_verified_OTP", is_verified_email);
	mainDB->query(c.composeUpdate());
}

void TUser::setStripeCustomerId(string_view stripeCustomerId_) {
	stripeCustomerId = string(stripeCustomerId_);

	SqlComposer sql(mainDB);
	sql.setTable("user");
	sql.push("stripeCustomerId", stripeCustomerId);
	sql.where->push("id", getId());
	mainDB->query(sql.composeUpdate());
}

void TUser::setStripeSubscriptionStatus(StripeSubscription::Status status_) {
	if (stripeSubscriptionStatus != status_) {
		stripeSubscriptionStatus = status_;
		SqlComposer sql(mainDB);
		sql.setTable("user");
		sql.push("strypeSubscriptionStatus", stripeSubscriptionStatus);
		sql.where->push("id", getId());
		mainDB->query(sql.composeUpdate());
	}
}

bool redirectIfMismatch(const QString& path, const QString& target, bool redirect) {
	if (path != target) {
		if (redirect) {
			dk().payload->redirect("/" + target);
		}
		return true;
	}
	return false;
}

bool TUser::usageOk(bool redirect) const {
	if (!isLogged()) {
		//user is not logged IN, so no need for the check it is going into login...
		return true;
	}
	auto path = dk().status->url.path;

	if (isSuspended()) {
		QString target = "userDisabled";
		return !redirectIfMismatch(path, target, redirect);
	}

	if (!isVerifiedEmail()) {
		//we allow the access to some pages connected to email verification
		static const QVector<QString> allowed = {"verifyEmail", "verifyEmailCode", "verifyEmailLink", "verifyEmailSendMail"};
		if (allowed.contains(path)) {
			return true;
		}
		dk().payload->redirect("/verifyEmail");
		return false;
	}

	if (!isEnabled2Fa()) {
		//we allow the access to enable2FA_P2 and enable2FA_P3
		if (path == "enable2FA_P2" || path == "enable2FA_P3") {
			return true;
		}
		QString target = "verify2FA";
		return !redirectIfMismatch(path, target, redirect);
	}

	if (!isSubscriptionActive()) {
		if (path == "enableSubscription" || path == "checkSubscription") {
			return true;
		}
		dk().payload->redirect("/enableSubscription");
		return false;
	}

	if (isPending()) {
		QString target = "userPending";
		return !redirectIfMismatch(path, target, redirect);
	}

	return true;
}

void TUser::setLogged(bool newLogged) {
	logged = newLogged;
}

std::string TUser::getStripeCustomerId() {
	if (stripeCustomerId.empty()) {
		Stripe s;
		stripeCustomerId = s.stripeCustomerIdFetch(this);
		if (stripeCustomerId.empty()) {
			return {};
		}
		setStripeCustomerId(stripeCustomerId);
	}
	return stripeCustomerId;
}

void TUser::setSubscriptionValidUntil(const i64& newSubscriptionValidUntil) {
	subscriptionValidUntil = newSubscriptionValidUntil;

	SqlComposer sql(mainDB);
	sql.setTable("user");
	sql.push("subscriptionValidUntil", subscriptionValidUntil);
	sql.where->push("id", getId());
	mainDB->query(sql.composeUpdate());
}

void TUser::setStripeSubscriptionId(std::string_view stripeSubscriptionId_) {
	stripeSubscriptionId = stripeSubscriptionId_;
	SqlComposer sql(mainDB);
	sql.setTable("user");
	sql.push("stripeSubscriptionId", stripeSubscriptionId);
	sql.where->push("id", getId());
	mainDB->query(sql.composeUpdate());
}

TUser::GeoInfo TUser::getGeoInfo(bool temporary) const {
	GeoInfo           geo;
	static const auto base = R"(
SELECT g.name as cityName, a.name as region , g.country
FROM geonames.geoname as g
JOIN geonames.admin1CodesAscii as a ON a.country = g.country AND a.admin1 = g.admin1
WHERE g.geonameid = )";
	string            sql;
	if (temporary) {
		if (!geoname_cid_temporary) {
			return {};
		}
		sql = base + to_string(geoname_cid_temporary);
	} else {
		sql = base + to_string(geoname_cid);
	}
	auto row = dbGeonames->queryCacheLineV2(sql, 3600, false);
	geo.set  = true;

	if (row.empty()) {
		geo.city    = "invalid city";
		geo.region  = "invalid region";
		geo.country = "invalid country";
	} else {
		row.rq("cityName", geo.city);
		row.rq("region", geo.region);
		row.rq("country", geo.country);
	}

	return geo;
}

boost::json::object TUser::getGeoInfoJs(bool primary) const {
	bj::object json;
	auto       geo  = getGeoInfo(primary);
	json["city"]    = geo.city;
	json["region"]  = geo.region;
	json["country"] = geo.country;
	json["set"]     = geo.set;
	return json;
}

bool TUser::exists(const QString& email) {
	TUser user;
	return user.fromEmail(email) == ErrorCode::ok;
}

u64 TUser::getSubscriptionValidUntil() const {
	return subscriptionValidUntil;
}

std::string TUser::getStripeSubscriptionId() {
	if (stripeSubscriptionId.empty()) {
		Stripe s;
		s.hasActiveSubscription(*this);
	}
	return stripeSubscriptionId;
}
