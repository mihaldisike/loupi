#include "router.h"
#include "class/adminfunction.h"
#include "class/datakart.h"
#include "class/pageview.h"
#include "class/panelfunction.h"
#include "class/stripe.h"
#include "class/totp.h"
#include "class/tuser.h"

#include "class/useraudittrail.h"
#include "config.h"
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
			if (!dk().user->isEnabled2Fa()) {
				payload.redirect("/verify2FA");
			} else {
				payload.redirect("/org");
			}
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
		default:
			page.set("errorMessage", "Login Error");
			break;
		}
	}
	page.render(payload);
}

void manageUsers(PMFCGI& status, Payload& payload) {

	if (!dk().user->can(Action::manageUser)) {
		dk().user->auditTrail("tried to access user management", ErrorCode::privilegeError);
		dk().user->logout();
		payload.setStandardHeaders();
		payload.redirect("/login");
		return;
	}

	(void)status;
	PageView("users", PageView::Chrome::panel).render(payload);
}

void index(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	if (!dk().user->usageOk(true)) {
		return;
	}

	(void)status;
	//TODO addManageUserPlus ?
	PageView("index", PageView::Chrome::panel)
	    .set("COGS_ICON", cogsIcon())
	    .set("PLUS_ICON", plusIcon())
	    .set("MAIL_ICON", mailIcon())
	    .set("DIGI_LOGO", digiLogo())
	    .set("TEPO_LOGO", tepoLogo())
	    .set("HEPO_LOGO", hepoLogo())
	    .set("WHITE_LOGO", whiteLogo())
	    .set("USER_", whiteLogo())
	    .render(payload);
}

void showCompany(PMFCGI& status, Payload& payload, const char* name, const char* note) {
	payload.setStandardHeaders();
	if (!dk().user->usageOk(true)) {
		return;
	}

	(void)status;
	PageView("company", PageView::Chrome::panel)
	    .set("COMPANY_NAME", name)
	    .set("COMPANY_NOTE", note)
	    .set("ORG_APP_URL", conf().orgAppUrl)
	    .render(payload);
}

void subs(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	if (!dk().user->usageOk(true)) {
		return;
	}

	(void)status;
	PageView("subs", PageView::Chrome::panel).render(payload);
}

void digittheK(PMFCGI& status, Payload& payload) {
	showCompany(status, payload, "Digi", "Digital solutions by the Loupi Club.");
}

void tepo(PMFCGI& status, Payload& payload) {
	showCompany(status, payload, "Tepo", "Transport everywhere possible.");
}

void hepo(PMFCGI& status, Payload& payload) {
	showCompany(status, payload, "Hepo", "Homes everywhere possible.");
}

void prePhase1(PMFCGI& status, Payload& payload) {
	dk().reset();
	dk().payload = &payload;
	dk().status  = &status;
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
		static const vector<QString> folders = {"js/", "css/", "img/", "stripe/"};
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

		//reload from db a la wordpress, later we will put under cache
		dk().user->loadFromId(dk().user->getId());

		auto dutyRank = static_cast<int>(dk().user->getDuty());
		if (!dk().user->isLogged() || dutyRank < 1 || dutyRank > 7) {
			dk().user->logout();
			payload.setStandardHeaders();
			payload.redirect("/login");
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
	QString country;
	if (auto it = object.find("country"); it != object.end()) {
		country = QS(it->value()).trimmed();
	}
	static const std::array<QString, 11> countries = {
	    "CA", "CI", "FR", "GB", "GH", "DE", "IN", "IT", "LT", "ES", "US"};

	bj::object res;
	if (std::find(countries.begin(), countries.end(), country) == countries.end()) {
		res["error"]   = true;
		res["message"] = "You can't join the Loupi Club from this country.";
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
		res["message"] = "cry";
	} else {
		res["message"] = "ok";
	}
	payload.html = boost::json::serialize(res);
}

void userProfile(PMFCGI& status, Payload& payload) {
	(void)status;
	PageView("userProfile", userData(), PageView::Chrome::panel).render(payload);
}

void userBilling(PMFCGI& status, Payload& payload) {
	(void)status;
	PageView("userBilling", PageView::Chrome::panel).render(payload);
}

string investorEscape(const string& in) {
	string out;
	for (unsigned char ch : in) {
		if (ch == '&') {
			out += "&amp;";
		} else if (ch == '<') {
			out += "&lt;";
		} else if (ch == '>') {
			out += "&gt;";
		} else if (ch == '"') {
			out += "&quot;";
		} else {
			out += static_cast<char>(ch);
		}
	}
	return out;
}

void investors(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	if (!dk().user || !dk().user->usageOk(true)) {
		return;
	}
	const uint cap   = 100000;
	const uint price = 1000;
	string     notice;
	auto       mine = mainDB->queryCacheLine2(F("SELECT id FROM investor_seat WHERE user_id = {}", dk().user->getId()), 0, false);
	if (auto op = status.post.get("op"); op && op.val->trimmed() == "buy" && mine.empty()) {
		if (!dk().user->isSubscriptionActive()) {
			notice = "A subscription is required before an Elite Seat can be bought.";
		} else {
			auto soldRow = mainDB->queryCacheLine2("SELECT COUNT(*) AS c FROM investor_seat", 0, false);
			auto sold    = soldRow.empty() ? 0 : soldRow.rq<uint>("c");
			if (sold >= cap) {
				notice = "All 100,000 Elite Seats have been bought.";
			} else {
				SqlComposer seat(mainDB);
				seat.setTable("investor_seat");
				seat.push("user_id", dk().user->getId());
				seat.push("amount_eur", price);
				seat.push("bought_at", static_cast<u64>(QDateTime::currentSecsSinceEpoch()));
				mainDB->query(seat.composeInsert());
				mine   = mainDB->queryCacheLine2(F("SELECT id FROM investor_seat WHERE user_id = {}", dk().user->getId()), 0, false);
				notice = "Your Elite Seat is bought. You can be consulted when an investment opportunity opens.";
			}
		}
	}
	auto soldRow = mainDB->queryCacheLine2("SELECT COUNT(*) AS c FROM investor_seat", 0, false);
	auto sold    = soldRow.empty() ? 0 : soldRow.rq<uint>("c");
	auto left    = sold >= cap ? 0 : cap - sold;
	string body  = "<p class=\"seat-note\">There are 100,000 Elite Seats. The minimum is €1,000 per seat. You have to be a subscriber to buy one. An Elite Seat gives you the chance to be consulted for an investment opportunity.</p>";
	if (!notice.empty()) {
		body += "<p class=\"seat-note\">" + investorEscape(notice) + "</p>";
	}
	auto grouped = [](uint value) {
		string raw = to_string(value);
		string out;
		int    count = 0;
		for (int i = static_cast<int>(raw.size()) - 1; i >= 0; --i) {
			if (count && count % 3 == 0) {
				out.insert(out.begin(), ',');
			}
			out.insert(out.begin(), raw[static_cast<size_t>(i)]);
			++count;
		}
		return out;
	};
	body += "<div class=\"seat-stats\"><div><b>" + grouped(sold) + "</b><span>Bought</span></div><div><b>" + grouped(left) + "</b><span>Left</span></div><div><b>€" + grouped(price) + "</b><span>Minimum per seat</span></div></div>";
	if (!mine.empty()) {
		body += "<p class=\"seat-note\">You hold Elite Seat " + to_string(mine.rq<uint>("id")) + ". You can be consulted when an investment opportunity opens.</p>";
	} else if (!dk().user->isSubscriptionActive()) {
		body += "<p class=\"seat-note\"><a href=\"/subs\">Subscribe first</a>. An Elite Seat can be bought after the subscription is active.</p>";
	} else if (left == 0) {
		body += "<p class=\"seat-note\">All 100,000 Elite Seats have been bought.</p>";
	} else {
		body += R"(<form method="post" action="/investors"><input type="hidden" name="op" value="buy"><button class="seat-buy" type="submit">Buy an Elite Seat from €1,000</button></form>)";
	}
	(void)status;
	PageView("investors", PageView::Chrome::panel).set("BODY", body).render(payload);
}

void help(PMFCGI& status, Payload& payload) {
	PageView page("help", PageView::Chrome::panel);
	if (status.get.contains("requestSmtpHelp")) {
		page.set("DOCUMENT_READY", "toggleContent(2);\n");
	}
	page.render(payload);
}

void _register(PMFCGI& status, Payload& payload) {
	(void)status;
	PageView("register", PageView::Chrome::gate).render(payload);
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
	PageView("verify2FA")
	    .set("CACHE_BUSTER", getCacheBuster())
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
		res["message"] = "ok";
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
	page.set("DIGI_LOGO", digiLogo());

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

void dynamicInterfaceJs(PMFCGI& status, Payload& payload) {
	(void)status;
	payload.setStandardHeaders();
	payload.mime = "text/javascript";
	bj::object json;
	json["BASE_PATH"] = conf().http.basePath;

	auto res = fileGetContents2("pages/js/dynamicInterface.js"s, false, 0);

	payload.html       = mustache(res.content.toStdString(), json);
	payload.statusCode = 200;
	payload.setCacheHeader(conf().http.staticFileCacheTTL);
}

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
	Stripe s;
	auto   state = s.hasActiveSubscription(*dk().user.get());
	PageView("checkSubscription", PageView::Chrome::gate)
	    .set("SUBSCRIPTION_ACTIVE", state.isActive())
	    .set("SUBSCRIPTION_STATUS", state.toString())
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
	b1.conf.routingSimple.insert({"investors", investors});
	b1.conf.routingSimple.insert({"digittheK", digittheK});
	b1.conf.routingSimple.insert({"tepo", tepo});
	b1.conf.routingSimple.insert({"hepo", hepo});
	b1.conf.routingSimple.insert({"login", login});
	b1.conf.routingSimple.insert({"register", _register});
	b1.conf.routingSimple.insert({"userPending", userPending});
	b1.conf.routingSimple.insert({"userDisabled", userDisabled});

	b1.conf.routingSimple.insert({"ajax/regionList", ajax::regionList});
	b1.conf.routingSimple.insert({"ajax/cityList", ajax::cityList});
	b1.conf.routingSimple.insert({"ajax/userList", ajax::userList});
	b1.conf.routingSimple.insert({"ajax/getNextInvoiceTs", ajax::getNextInvoiceTs});
	b1.conf.routingSimple.insert({"ajax/cancelSubscrition", ajax::cancelSubscrition});
	b1.conf.routingSimple.insert({"ajax/cancelSubscription", ajax::cancelSubscrition});

	b1.conf.routingSimple.insert({"help", help});
	b1.conf.routingSimple.insert({"userProfile", userProfile});
	b1.conf.routingSimple.insert({"userBilling", userBilling});
	/* b1.conf.routingSimple.insert({"ajax/saveSubscription", saveSubscription});*/

	rs["verifyEmail"]         = verifyEmail::verify;
	rs["verifyEmailCode"]     = verifyEmail::code;
	rs["verifyEmailLink"]     = verifyEmail::link;
	rs["verifyEmailSendMail"] = verifyEmail::send;

	//This is an actual web page that will glue and provide the interaction for the steps 1,2,3
	b1.conf.routingSimple.insert({"verify2FA", verify2FA});

	b1.conf.routingSimple.insert({"enable2FA_P2", enable2FA_P2});
	b1.conf.routingSimple.insert({"enable2FA_P3", enable2FA_P3});

	b1.conf.routingSimple.insert({"enableSubscription", enableSubscription});
	b1.conf.routingSimple.insert({"checkSubscription", checkSubscription});
	b1.conf.routingSimple.insert({"paddle/webhook", paddleWebhook});

	b1.conf.routingSimple.insert({"users/manage", manageUsers});
	b1.conf.routingSimple.insert({"users/createUser", createUser});
	b1.conf.routingSimple.insert({"users/userRegistration", userRegistration});
	b1.conf.routingSimple.insert({"users/updateUserPassword", updateUserPassword});

	b1.conf.routingSimple.insert({"js/dynamicInterface.js", dynamicInterfaceJs});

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
