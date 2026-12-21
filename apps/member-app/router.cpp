#include "router.h"
#include "class/adminfunction.h"
#include "class/datakart.h"
#include "class/pageview.h"
#include "class/countrylock.h"
#include "class/countryrequest.h"
#include "class/eliteseat.h"
#include "class/geocountry.h"
#include "class/memberaccount.h"
#include "class/membership.h"
#include "class/totp.h"
#include "class/tuser.h"

#include "class/useraudittrail.h"
#include "config.h"
#include "class/paddle.h"
#include "function.h"
#include "handler/ajax.h"
#include "mail/httphandler.h"

#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/HTTP/beast.h"
#include "rbk/HTTP/router.h"
#include "rbk/HTTP/select2.h"
#include "rbk/Sodium/crypto.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minCurl/curlpp.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include <QDateTime>
#include "rbk/mustache/extra.h"
#include "rbk/QStacker/exceptionv2.h"
#include <algorithm>
#include <array>
#include <optional>

extern DB* mainDB;
namespace bj = boost::json;
using namespace std;

void login(PMFCGI& status, Payload& payload) {
	dk().user->logout();

	payload.setStandardHeaders();
	payload.statusCode = 200;

	if (auto email = status.post.get("email"); email) {
		//if email is set we assume you want to login
		auto password = status.post.rq("password").trimmed();

		auto errorCode = dk().user->login(email.val->trimmed(), password);
		switch (errorCode) {
		case ErrorCode::ok: {
			bool secureCookie = false;
			if (auto proto = status.headers.find("x-forwarded-proto"); proto != status.headers.end()) {
				secureCookie = proto->second.compare("https", Qt::CaseInsensitive) == 0;
			}
			payload.setCookie("session", dk().user->registerSession(), conf().userSessionTTL, true, secureCookie);
			// Two-factor on: the code comes next; otherwise suggest turning it on.
			payload.redirect(dk().user->isEnabled2Fa() ? "/loginCode" : "/verify2FA");
			break;
		}

		case ErrorCode::invalidEmail:
		case ErrorCode::invalidPassword:
			payload.redirect("/login?error=2");
			break;

		default:
			payload.redirect("/login?error=3");
			break;
		}
		return;
	}

	PageView page("login", PageView::Chrome::gate);
	if (auto error = status.get.get("error"); error) {
		auto errorCode = error.val->toUInt();
		switch (errorCode) {
		case 1:
		case 2:
			page.set("errorMessage", "That email or password is wrong.");
			break;
		case 7:
			page.set("errorMessage", "Invalid session");
			break;
		case 8:
			page.set("errorMessage", "Too many wrong codes. Sign in again.");
			break;
		default:
			page.set("errorMessage", "Login Error");
			break;
		}
	}
	page.render(payload);
}

// Managers' pages: anyone else is logged out and sent to the login page.
bool managersOnly(Payload& payload, const char* what) {
	if (dk().user->can(Action::manageUser)) {
		return true;
	}
	dk().user->auditTrail(F("tried to access {}", what), ErrorCode::privilegeError);
	dk().user->logout();
	payload.setStandardHeaders();
	payload.redirect("/login");
	return false;
}

void manageUsers(PMFCGI& status, Payload& payload) {
	if (!managersOnly(payload, "user management")) {
		return;
	}
	(void)status;
	PageView("users", PageView::Chrome::panel)
	    .set("ALLOWED_COUNTRIES", CountryLock::allowedList())
	    .set("TOP_ADMIN", dk().user->getDuty() == TUser::Duty::sudosu)
	    .render(payload);
}

// A member panel page with the member's status, points and seats filled in.
PageView memberPage(std::string_view name, bj::object seed = {}) {
	PageView page(name, std::move(seed), PageView::Chrome::panel);
	MemberAccount::describe(page, *dk().user);
	return page;
}

void index(PMFCGI& status, Payload& payload) {
	(void)status;
	payload.setStandardHeaders();
	if (!dk().user->usageOk(true)) {
		return;
	}
	memberPage("index").render(payload);
}

void subs(PMFCGI& status, Payload& payload) {
	(void)status;
	payload.setStandardHeaders();
	if (!dk().user->usageOk(true)) {
		return;
	}
	memberPage("subs").render(payload);
}

// The audit trail records where each action came from.
void stampVisitor(const PMFCGI& status) {
	dk().user->setIP(status.remoteIp);
	if (auto ua = status.headers.find("user-agent"); ua != status.headers.end()) {
		dk().user->setUA(ua->second.left(250).toStdString());
	}
}

void prePhase1(PMFCGI& status, Payload& payload) {
	dk().reset();
	dk().payload = &payload;
	dk().status  = &status;
	stampVisitor(status);
	status.decodeGet();
	status.extractCookies();
	status.decodePost();
	payload.setStandardHeaders();
}

bool whitelistedResources(PMFCGI& status, Payload& payload) {
	(void)payload;
	{
		//This is the list of URL for which we allow NON LOGGED IN USER
		static const mapV2<QString, bool> allowed = {
		    {"login", true},
		    {"register", true},
		    {"favicon.ico", true},
		    {"ajax/regionList", true},
		    {"users/userRegistration", true},
		    {"ajax/cityList", true},
		    {"verifyEmailLink", true},
		    {"paddle/webhook", true},
		};
		if (allowed.contains(status.url.path)) {
			return true;
		}
	}
	{
		//we can also whitelist entire folder
		static const vector<QString> folders = {"js/", "css/", "img/"};
		for (auto& folder : folders) {
			if (status.url.path.startsWith(folder)) {
				return true;
			}
		}
	}
	return false;
}

bool loginManager(PMFCGI& status, Payload& payload) {
	if (auto session = status.cookies->get("session"); session) {
		auto sessionId = session.val->toStdString();
		dk().user      = TUser::fromSession(sessionId);
		if (!dk().user) { //invalid session
			payload.headers.deleteCookie("session");
			payload.setStandardHeaders();
			payload.redirect("/login?error=7");
			return false;
		}
		stampVisitor(status);

		//reload from db a la wordpress, later we will put under cache
		dk().user->loadFromId(dk().user->getId());

		auto dutyRank = static_cast<int>(dk().user->getDuty());
		if (!dk().user->isLogged() || dutyRank < 1 || dutyRank > 7) {
			dk().user->logout();
			payload.setStandardHeaders();
			payload.redirect("/login");
			return false;
		}

		// Two-factor on and no code given for this session yet: only the code page.
		if (dk().user->isEnabled2Fa() && !TwoFactor::sessionPassed(sessionId)) {
			if (status.url.path == "loginCode" || status.url.path == "login" || whitelistedResources(status, payload)) {
				return true;
			}
			payload.setStandardHeaders();
			payload.redirect("/loginCode");
			return false;
		}

		//preflight check all clear, let's GO!
		return true;
	} else if (conf().devel.develUser) {
		auto& login = conf().devel.develUser.value();
		auto  err   = dk().user->login(login.first, login.second);
		if (err != ErrorCode::ok) {
			throw HttpException("invalid devel user " + login.first);
		}
		return true;
	}

	if (whitelistedResources(status, payload)) {
		return true;
	}

	payload.redirect("/login");
	return false;
}
//TODO
void changeUser() {
}

/**
 * @brief createUser is for when we CREATE from the panel as a super user
 * the other function is REGISTER user which is the one the user call to create itself
 * @param status
 * @param payload
 */
//admin user creation
void createUser(PMFCGI& status, Payload& payload) {
	auto decoder = parseJson(status.body);
	if (decoder.position) {
		throw HttpException(decoder.composeErrorMsg());
	}
	auto& json = decoder.json;

	TUser newUser;
	newUser.fromJson(json.as_object());
	auto password = QS(json.at("password")).trimmed();

	bj::object res;
	if (!CountryLock::isAllowed(newUser.getCountry())) {
		res["error"]   = true;
		res["message"] = "Choose one of the club's countries.";
		payload.html   = bj::serialize(res);
		return;
	}
	// "manager" can manage users (sRed, the lowest such duty); anything else is a member.
	const bool manager = jsonText(json.as_object().if_contains("level")) == "manager";
	newUser.setRole(manager ? TUser::Duty::sRed : TUser::Duty::consumer, manager ? TUser::Type::Manager : TUser::Type::Private);

	dk().user->createUser(newUser, password);
	if (newUser.getErrorCode() != ErrorCode::ok) {
		res["error"] = true;
	}
	res["message"] = asSWString(newUser.getErrorCode());
	payload.html   = boost::json::serialize(res);
}

//user creation
void userRegistration(PMFCGI& status, Payload& payload) {
	auto decoder = parseJson(status.body);
	if (decoder.position) {
		throw HttpException(decoder.composeErrorMsg());
	}
	auto& json = decoder.json;

	TUser newUser;
	newUser.fromJson(json.as_object());
	auto& object  = json.as_object();
	auto password = QS(object.at("password")).trimmed();
	std::string country;
	if (auto it = object.find("country"); it != object.end()) {
		country = QS(it->value()).trimmed().toStdString();
	}

	bj::object res;
	if (auto why = CountryLock::signupRefusal(status.remoteIp, country); !why.empty()) {
		userAuditTrail(0, status.remoteIp, "", F("sign-up refused ({}): {}", country, why), ErrorCode::invalidState);
		res["error"]   = true;
		res["message"] = why;
		payload.html   = boost::json::serialize(res);
		return;
	}
	newUser.userRegistration(password);

	if (newUser.getErrorCode() != ErrorCode::ok) {
		res["error"] = true;
	}
	res["message"] = asSWString(newUser.getErrorCode());
	payload.html   = boost::json::serialize(res);
}

// Top admin only (CountryLock::change checks); form fields userId, country, reason.
void changeUserCountry(PMFCGI& status, Payload& payload) {
	const auto userId  = status.post.rq<uint>("userId");
	const auto country = status.post.rq("country").trimmed().toUpper().toStdString();
	const auto reason  = status.post.rq("reason").trimmed().toStdString();
	bj::object res;
	if (auto error = CountryLock::change(*dk().user, userId, country, reason); !error.empty()) {
		res["error"]   = true;
		res["message"] = error;
	} else {
		res["message"] = "Country changed.";
	}
	payload.html = boost::json::serialize(res);
}

void updateUserPassword(PMFCGI& status, Payload& payload) {
	auto newPassword = status.post.rq("newPassword").trimmed();
	auto userId      = status.post.rq<uint>("userId");

	auto user = TUser::createFromId(userId);

	if (!dk().user->can(Action::manageUser)) {
		throw HttpException("The abuse has been reported");
	}
	//only higher ranking user can manage the lower one
	if (!dk().user->isAtLeast(user->getDuty())) {
		throw HttpException("The abuse has been reported");
	}

	bj::object res;
	if (!user->changePassword(newPassword)) {
		res["error"]   = true;
		res["message"] = "The password could not be changed.";
	} else {
		res["message"] = "Password changed.";
	}
	payload.html = boost::json::serialize(res);
}

void userProfile(PMFCGI& status, Payload& payload) {
	(void)status;
	auto page = memberPage("userProfile", userData());
	CountryRequest::describe(page, *dk().user);
	page.render(payload);
}

void countryRequests(PMFCGI& status, Payload& payload) {
	(void)status;
	if (!managersOnly(payload, "country change requests")) {
		return;
	}
	auto waiting = CountryRequest::pending();
	memberPage("countryRequests").set("HAS_REQUESTS", !waiting.empty()).set("REQUESTS", std::move(waiting)).render(payload);
}

// Form fields id, decision (approve|reject), note.
void decideCountryRequest(PMFCGI& status, Payload& payload) {
	const auto id      = status.post.rq<uint>("id");
	const auto approve = status.post.rq("decision").trimmed() == "approve";
	const auto note    = status.post.rq("note").trimmed().toStdString();
	bj::object res;
	if (auto error = CountryRequest::decide(*dk().user, id, approve, note); !error.empty()) {
		res["error"]   = true;
		res["message"] = error;
	} else {
		res["message"] = approve ? "Approved: the member's country is changed." : "Rejected.";
	}
	payload.html = boost::json::serialize(res);
}

// The proof document of a request, for managers only, shown in the browser.
void countryRequestDocument(PMFCGI& status, Payload& payload) {
	auto doc = CountryRequest::document(*dk().user, status.get.rq<uint>("id"));
	if (!doc) {
		payload.statusCode = 404;
		payload.html       = "Document not found.";
		return;
	}
	payload.mime = doc->type;
	payload.headers.insert({"Content-Disposition", "inline"});
	payload.headers.insert({"Cache-Control", "no-store"});
	payload.headers.insert({"X-Content-Type-Options", "nosniff"});
	payload.file = PayloadFile{doc->path, {}};
}

void userBilling(PMFCGI& status, Payload& payload) {
	(void)status;
	const auto id       = dk().user->getId();
	auto       payments = MemberAccount::payments(id);
	auto       points   = MemberAccount::pointsHistory(id);
	auto       page     = memberPage("userBilling");
	page.set("HAS_PAYMENTS", !payments.empty())
	    .set("HAS_POINTS", !points.empty())
	    .set("PAYMENTS", std::move(payments))
	    .set("POINTS_HISTORY", std::move(points))
	    .render(payload);
}

void eliteSeats(PMFCGI& status, Payload& payload) {
	(void)status;
	auto page = memberPage("eliteSeats");
	EliteSeat::describe(page, *dk().user);
	PaddleClient::describe(page);
	page.render(payload);
}

void help(PMFCGI& status, Payload& payload) {
	(void)status;
	memberPage("help").render(payload);
}

void _register(PMFCGI& status, Payload& payload) {
	// Pre-fill from our own lookup (the same one the sign-up check uses).
	PageView("register", PageView::Chrome::gate)
	    .set("ALLOWED_COUNTRIES", CountryLock::allowedList())
	    .set("IP_COUNTRY", GeoCountry::lookup(status.remoteIp).country)
	    .render(payload);
}

/**
 * @brief temporary pending function just till email verification is active
 * - also ovveride for basic known users to expedite process of registration
 */
void userDisabled(PMFCGI& status, Payload& payload) {
	(void)status;
	PageView("userDisabled", PageView::Chrome::gate).render(payload);
}

void userPending(PMFCGI& status, Payload& payload) {
	(void)status;
	PageView("userPending", PageView::Chrome::gate).render(payload);
}

////The first stage will generate the secret, save into the db and show to the user a QR code
void verify2FA(PMFCGI& status, Payload& payload) {
	if (dk().user->isEnabled2Fa()) {
		payload.redirect("/index");
		return;
	}
	(void)status;
	PageView("verify2FA", PageView::Chrome::gate)
	    .set("2FA_Initial_QrCode", generate2FAQrCode(dk().user.get()))
	    .set("2FA_URL", genTOTPUri(dk().user.get()))
	    .render(payload);
}

namespace verifyEmail {
/**
 * @brief verifyEmail this is the page to handle the verification of the email
 */
void verify(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	if (dk().user->isVerifiedEmail()) {
		QString target = "/index";
		dk().payload->redirect(target);
		return;
	}
	(void)status;
	PageView("verifyEmail", PageView::Chrome::gate).set("USER_EMAIL", dk().user->getEmail().toStdString()).render(payload);
}

/**
 * this is called from the panel when the user after the initial registration is redirected to the second page that ask for the email code
 *
 */
void code(PMFCGI& status, Payload& payload) {
	//decode as a json
	auto json = parseJson(status.body, true).json.as_object();
	auto code = QS(json["code"]);

	bj::object res;
	if (dk().user->verifyEmail(code)) {
		res["success"] = true;
		res["message"] = "Email verified.";
	} else {
		res["success"] = false;
		res["message"] = "invalid email verification code!";
	}
	payload.html = boost::json::serialize(res);
}

/**
 * @brief verifyEmailLink is to be called from the link INSIDE the email
 * This endpoint must be able to work also without any user logged in
 * @param status
 * @param payload
 */
void link(PMFCGI& status, Payload& payload) {

	PageView page("default", PageView::Chrome::gate);
	std::string email;
	//better to not allow a clear email to go around, so we encrypt it with the system wide PP
	{
		auto raw     = status.get.rq<QByteArray>("email");
		auto e64     = QByteArray::fromBase64(raw, QByteArray::Base64Option::Base64UrlEncoding);
		std::optional<std::string> decoded;
		try {
			decoded = decode(e64.toStdString(), conf().cryptKey);
		} catch (const ExceptionV2&) {
			decoded.reset();
		}
		if (!decoded.has_value()) {
			page.set("MESSAGE", "This link can't be read. Ask for a new confirmation email.")
			    .set("redirectLink", "/verifyEmail")
			    .render(payload);
			return;
		}
		email = decoded.value();
	}

	TUser* user = dk().user.get();
	if (user->fromEmail(email) != ErrorCode::ok) {
		page.set("MESSAGE", "This link doesn't match an account.").render(payload);
		return;
	}

	user->setMailVerified();
	payload.redirect("/index");
}

void send(PMFCGI& status, Payload& payload) {
	(void)status;
	auto       encoded = encode(dk().user->getEmail().toStdString(), conf().cryptKey);
	auto       qb      = QByteArray::fromStdString(encoded);
	auto       b64     = qb.toBase64(QByteArray::Base64UrlEncoding).toStdString();
	bj::object json;
	json["verification_code"] = dk().user->genEmailVerifyCode().toStdString();
	json["user_name"]         = dk().user->getName();
	json["current_year"]      = QDate::currentDate().year();
	json["verification_link"] = conf().http.basePath + "verifyEmailLink?email=" + b64;
	auto msg                  = fileGetContents2("template/email/verifyEmail.html"s, false, 0).content;
	auto pay                  = mustache(msg, json);

	auto& smtp = conf().smtp;

	CURLpp marx = CURLpp::Builder()
	                  .set_email_details(pay, "the Loupi Club verification email", dk().user->getEmail().toStdString())
	                  .set_smtp_details(smtp.user, smtp.password, "noreply@tthek.club", smtp.server)
	                  .build();
	curl_easy_setopt(marx.getMarx(), CURLOPT_USE_SSL, (long)CURLUSESSL_ALL);

	marx.perform();
	if (!marx.getLastError().empty()) {
		payload.html = marx.getLastError();
		return;
	}

	payload.html = "ok";
}
} // namespace verifyEmail

bool common1(PMFCGI& status, Payload& payload) {
	(void)status;
	(void)payload;

	if (whitelistedResources(status, payload)) {
		return true;
	}

	return dk().user->usageOk(true);
}

void checkSubscription(PMFCGI& status, Payload& payload) {
	(void)status;
	userAuditTrail("user checking subscription status", ErrorCode::ok);
	Membership m;
	auto       state = m.refresh(*dk().user);
	const auto refused = state.isActive() ? std::string() : PaddleClient::lastRefusal(dk().user->getId());
	PageView("checkSubscription", PageView::Chrome::gate)
	    .set("SUBSCRIPTION_ACTIVE", state.isActive())
	    .set("SUBSCRIPTION_STATUS", state.toString())
	    .set("REFUSED", refused)
	    .render(payload);
}

void listeningLoop() {
	Beast b1;

	b1.conf = conf().http;
	auto& r = b1.conf.routingSimple;
	r.insert({"", index});
	auto& rs = b1.conf.routingSimple;

	b1.conf.routingSimple.insert({"index", index});
	b1.conf.routingSimple.insert({"org", index});
	b1.conf.routingSimple.insert({"subs", subs});
	b1.conf.routingSimple.insert({"login", login});
	b1.conf.routingSimple.insert({"register", _register});
	b1.conf.routingSimple.insert({"userPending", userPending});
	b1.conf.routingSimple.insert({"userDisabled", userDisabled});

	b1.conf.routingSimple.insert({"ajax/regionList", ajax::regionList});
	b1.conf.routingSimple.insert({"ajax/cityList", ajax::cityList});
	b1.conf.routingSimple.insert({"ajax/userList", ajax::userList});
	b1.conf.routingSimple.insert({"ajax/getNextInvoiceTs", ajax::getNextInvoiceTs});
	b1.conf.routingSimple.insert({"ajax/cancelSubscription", ajax::cancelSubscription});
	b1.conf.routingSimple.insert({"ajax/paddleTransaction", ajax::paddleTransaction});

	b1.conf.routingSimple.insert({"help", help});
	b1.conf.routingSimple.insert({"eliteSeats", eliteSeats});
	b1.conf.routingSimple.insert({"userProfile", userProfile});
	b1.conf.routingSimple.insert({"userBilling", userBilling});
	/* b1.conf.routingSimple.insert({"ajax/saveSubscription", saveSubscription});*/

	rs["verifyEmail"]         = verifyEmail::verify;
	rs["verifyEmailCode"]     = verifyEmail::code;
	rs["verifyEmailLink"]     = verifyEmail::link;
	rs["verifyEmailSendMail"] = verifyEmail::send;

	//This is an actual web page that will glue and provide the interaction for the steps 1,2,3
	b1.conf.routingSimple.insert({"verify2FA", verify2FA});
	b1.conf.routingSimple.insert({"loginCode", loginCode});

	b1.conf.routingSimple.insert({"enable2FA_P2", enable2FA_P2});
	b1.conf.routingSimple.insert({"enable2FA_P3", enable2FA_P3});

	b1.conf.routingSimple.insert({"enableSubscription", enableSubscription});
	b1.conf.routingSimple.insert({"checkSubscription", checkSubscription});
	b1.conf.routingSimple.insert({"paddle/webhook", PaddleClient::webhook});

	b1.conf.routingSimple.insert({"users/manage", manageUsers});
	b1.conf.routingSimple.insert({"users/createUser", createUser});
	b1.conf.routingSimple.insert({"users/userRegistration", userRegistration});
	b1.conf.routingSimple.insert({"users/updateUserPassword", updateUserPassword});
	b1.conf.routingSimple.insert({"users/changeCountry", changeUserCountry});
	b1.conf.routingSimple.insert({"users/countryRequests", countryRequests});
	b1.conf.routingSimple.insert({"users/countryRequests/decide", decideCountryRequest});
	b1.conf.routingSimple.insert({"users/countryRequests/document", countryRequestDocument});
	b1.conf.routingSimple.insert({"ajax/countryRequest/start", ajax::countryRequestStart});
	b1.conf.routingSimple.insert({"ajax/countryRequest/piece", ajax::countryRequestPiece});
	b1.conf.routingSimple.insert({"ajax/countryRequest/finish", ajax::countryRequestFinish});


	// b1.conf.routingSimple.insert({"washing", washing});
	// b1.conf.routingSimple.insert({"js/dynamicActions.js", actionsJs});

	b1.conf.routing = getDefaultRouting();

	b1.conf.prePhase1    = prePhase1;
	b1.conf.loginManager = loginManager;
	b1.conf.common1      = common1;

	if (!conf().http.worker) {
		throw ExceptionV2("invalid worker number, must be bigger than 0");
	}

	b1.conf.logFolder = "logs";

	//use to remote restart, of course you must have use the wrapper !
	//b1.conf.routingSimple.insert({"exit", Exit});
	b1.listen();
}
