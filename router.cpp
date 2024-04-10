#include "router.h"
#include "class/adminfunction.h"
#include "class/datakart.h"
#include "class/panelfunction.h"
#include "class/tuser.h"
#include "config.h"
#include "function.h"
#include "handler/ajax.h"

#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/beast.h"
#include "rbk/HTTP/router.h"

#include "boost/json.hpp"
#include "rbk/fmtExtra/includeMe.h"

#include "rbk/filesystem/filefunction.h"
#include "rbk/mustache/extra.h"

#include "mail/httphandler.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/select2.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"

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
		case ErrorCode::ok:
			payload.setCookie("session", dk().user->registerSession(), conf().userSessionTTL);
			payload.redirect("/index");
			break;

		case ErrorCode::invalidEmail:
			payload.redirect("/login?error=1");
			break;

		case ErrorCode::invalidPassword:
			payload.redirect("/login?error=2");
			break;

		default:
			payload.redirect("/login?error=3");
			break;
		}
		return;
	}

	auto       res = fileGetContents2("pages/login.html"s, false, 0);
	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["BASE_PATH"]      = conf().http.basePath;

	if (auto error = status.get.get("error"); error) {
		auto errorCode = error.val->toUInt();
		switch (errorCode) {
		case 1:
			json["errorMessage"] = "Invalid email address";
			break;
		case 2:
			json["errorMessage"] = "Invalid password";
			break;
		case 7:
			json["errorMessage"] = "Invalid session";
			break;
		default:
			json["errorMessage"] = "Login Error";
			break;
		}
	}

	mustache(res.content, payload.html, json);
}

void manageUsers(PMFCGI& status, Payload& payload) {

	if (!dk().user->can(Action::manageUser)) {
		dk().user->auditTrail("tried to access user management", ErrorCode::privilegeError);
		dk().user->logout();
	}

	payload.setStandardHeaders();
	auto       res = fileGetContents2("pages/users.html"s, false, 0);
	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["PANEL_HEADER"]   = panelHeader();
	json["MAIN_MENU"]      = mainMenu();
	json["BASE_PATH"]      = conf().http.basePath;

	(void)status;
	payload.statusCode = 200;
	mustache(res.content, payload.html, json);
}

void index(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();

	auto       res = fileGetContents2("pages/index.html"s, false, 0);
	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["PANEL_HEADER"]   = panelHeader();
	json["MAIN_MENU"]      = mainMenu();
	//TODO addManageUserPlus ?
	//json["USERS_BUTTON"]   = userManageButton();
	json["COGS_ICON"]   = cogsIcon();
	json["PLUS_ICON"]   = plusIcon();
	json["BACKUP_ICON"] = backupIcon();
	json["MAIL_ICON"]   = mailIcon();

	(void)status;
	payload.statusCode = 200;
	mustache(res.content, payload.html, json);
}

void prePhase1(PMFCGI& status, Payload& payload) {
	dk().reset();
	dk().payload = &payload;
	status.decodeGet();
	status.extractCookies();
	status.decodePost();
	payload.setStandardHeaders();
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
		if (!dk().user->isLogged()) {
			//invalid session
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

	{
		auto path = status.url.url.path().mid(1);
		{
			//This is the list of URL for which we allow NON LOGGED IN USER
			static const mapV2<QString, bool> allowed = {
			    {"login", true},
			    {"favicon.ico", true},
			};
			if (allowed.contains(path)) {
				return true;
			}
		}
		{
			//we can also whitelist entire folder
			static const vector<QString> folders = {"js/", "css/", "img/"};
			for (auto& folder : folders) {
				if (path.startsWith(folder)) {
					return true;
				}
			}
		}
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

void credits(PMFCGI& status, Payload& payload) {
	auto res = fileGetContents2("pages/credits.html"s, false, 0);

	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["PANEL_HEADER"]   = panelHeader();
	json["MAIN_MENU"]      = mainMenu();
	json["BASE_PATH"]      = conf().http.basePath;

	(void)status;
	payload.statusCode = 200;
	mustache(res.content, payload.html, json);
}

void help(PMFCGI& status, Payload& payload) {
	auto res = fileGetContents2("pages/help.html"s, false, 0);

	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["PANEL_HEADER"]   = panelHeader();
	json["MAIN_MENU"]      = mainMenu();
	json["BASE_PATH"]      = conf().http.basePath;
	if (status.get.contains("requestSmtpHelp")) {
		json["DOCUMENT_READY"] = "toggleContent(2);\n";
	}

	(void)status;
	payload.statusCode = 200;
	mustache(res.content, payload.html, json);
}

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

void listeningLoop() {
	Beast b1;

	b1.conf = conf().http;
	auto& r = b1.conf.routingSimple;
	r.insert({"", index});
	b1.conf.routingSimple.insert({"index", index});
	b1.conf.routingSimple.insert({"login", login});

	b1.conf.routingSimple.insert({"help", help});
	b1.conf.routingSimple.insert({"credits", credits});

	b1.conf.routingSimple.insert({"ajax/userList", userList});

	b1.conf.routingSimple.insert({"users/manage", manageUsers});
	b1.conf.routingSimple.insert({"users/createUser", createUser});
	b1.conf.routingSimple.insert({"users/updateUserPassword", updateUserPassword});

	b1.conf.routingSimple.insert({"js/dynamicInterface.js", dynamicInterfaceJs});

	// b1.conf.routingSimple.insert({"washing", washing});
	// b1.conf.routingSimple.insert({"js/dynamicActions.js", actionsJs});

	b1.conf.routing = getDefaultRouting();

	b1.conf.prePhase1    = prePhase1;
	b1.conf.loginManager = loginManager;

	if (!conf().http.worker) {
		throw ExceptionV2("invalid worker number, must be bigger than 0");
	}

	b1.conf.logFolder = "logs";

	//use to remote restart, of course you must have use the wrapper !
	//b1.conf.routingSimple.insert({"exit", Exit});
	b1.listen();
}
