#include "ajax.h"
#include "class/container.h"
#include "class/datakart.h"
#include "config.h"
#include "function.h"
#include "lxcfunction.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/router.h"
#include "rbk/HTTP/select2.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/misc/executor.h"
#include "rbk/mustache/extra.h"

extern DB* mainDB;
namespace bj = boost::json;
using namespace std;

void emailList(PMFCGI& status, Payload& payload) {

	string w;
	if (auto s = Select2::search("username",
	                             "username",
	                             status);
	    !s.empty()) {
		w = F(" AND {}", s);
	}

	auto   domainId  = status.get.rq("domain").toUInt();
	auto   container = Container::fromId(domainId);
	string sql       = F("SELECT username as id, username as name FROM postfix.mailbox WHERE domain = '{}' {} ", mainDB->escape(container.getDomain()), w);
	auto   res       = mainDB->queryCache2(sql, conf().devel.sqlCache, true);
	Select2::packer2(res, payload);
}

void userList(PMFCGI& status, Payload& payload) {
	if (!dk().user->isAdmin()) {
		dk().user->auditTrail("tried to access user list", ErrorCode::privilegeError);
		dk().user->logout();
	}
	string w;
	if (auto s = Select2::search("email", "email", status); !s.empty()) {
		w = F(" AND {}", s);
	}
	if (auto s = Select2::search("level", "level", status, Select2::SearchPattern::EXACT); !s.empty()) {
		w += F(" AND {}", s);
	}

	string sql = F("SELECT id, email as name FROM users WHERE 1 {} ORDER BY `email` {}", w, Select2::limits(status));
	auto   res = mainDB->queryCache2(sql, conf().devel.sqlCache, true);
	Select2::packer2(res, payload);
}

void checkDomain(PMFCGI& status, Payload& payload) {
	auto domain = status.get.rq("domain");
	//TODO we must also check in the ALIASED domain table
	auto res = Container::fromDomain(domain);

	bj::object json;

	if (res.id) {
		json["message"]   = "this website is already beeing used";
		json["duplicate"] = true;
	} else {
		json["duplicate"] = false;
	}

	payload.html = boost::json::serialize(json);
}

void getContainerCreationProgress(PMFCGI& status, Payload& payload) {
	auto containerId   = status.get.rq("containerId").toUInt();
	auto container     = Container::fromId(containerId);
	container.log.used = true;
	auto json          = container.getProgress();
	payload.html       = boost::json::serialize(json);
}

void userContainerList(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();

	u64 userId = 0;
	if (!status.get.get("userId", userId)) { //if no user id specified use the currently logged user
		userId = dk().user->getId();
	}

	auto assigned = status.get.get<bool>("assigned", false);
	auto user     = DiterUser::createFromId(userId);
	if (!user) {
		throw HttpException("invalid user id");

		bj::object json;
		json["status"] = "ok";
	}

	//we just reuse the struct from select2 to carry the row
	Select2::Result res;
	res.pagination = false;

	if (assigned) {

		auto search = status.get.getDefault("search");

		for (auto cId : user->getAllowedContainers()) {
			auto container     = Container::fromId(cId);
			container.log.used = true;

			if (!container.getDomain().contains(search)) {
				continue;
			}

			res.rows.emplace_back(to_string(cId), container.getDomain().toStdString());
		}

		string format = "json";
		status.get.get("format", format);
		if (format == "json") {
			payload.html = res.toResultJSON();
			return;
		}
		if (format == "html") {
			//render a ul / li using mustache
			//TODO this should be a template
			payload.html = "<ul id='assignedContainer'>";
			for (auto&& row : res.rows) {
				payload.html += F("<li id='{}'>{}</li>", row.id, row.text);
			}
			payload.html += "</ul>";
			return;
		}
		throw HttpException("invalid format");
	}

	string where;
	if (auto s = Select2::search("search", "domain", status); !s.empty()) {
		where = F(" AND {}", s);
	}

	//get the list of all container and subtract the one assigned to the user
	string sql = F("SELECT id, domain FROM diter.containers WHERE 1 {} ORDER BY `domain`", where);
	auto   all = mainDB->queryCache2(sql, conf().devel.sqlCache);
	for (auto&& row : all) {
		auto id = row.rq<uint>("id");
		if (!user->canManage(id)) {
			res.rows.emplace_back(to_string(id), row.rq<string>("domain"));
		}
	}
	payload.html = res.toResultJSON();
}

void userContainerAssign(PMFCGI& status, Payload& payload) {

	auto containerId = status.post.rq<uint>("containerId");
	auto action      = status.post.rq<string>("action");
	auto userId      = status.post.rq<uint>("userId");

	auto user = DiterUser::createFromId(userId);
	if (action == "added") {
		if (dk().user->associateContainer(containerId, *user) != ErrorCode::ok) {
			//TODO issac manda un errorino carino ecc del  "container association failed";
		}
	} else {
		if (dk().user->dissociateContainer(containerId, *user) != ErrorCode::ok) {
			//TODO issac manda un errorino carino ecc del  "container dissociation failed";
		}
	}

	//update the .htaccess file
	Container container = Container::fromId(containerId);
	container.writeHTAccess();
	//Do something ??
	container.log.used = true;

	bj::object json;
	json["status"] = "ok";
	payload.html   = pretty_print(json);
	payload.setStandardHeaders();
}

void impostaMainSMTP(PMFCGI& status, Payload& payload) {
	const auto& js = parseJson(status.body, true).json;

	auto smtpUser        = QS(js, "smtpUser");
	auto smtpPass        = QS(js, "smtpPass");
	auto smtpBrevoGrezzo = QS(js, "smtpBrevoGrezzo");
	u64  domainId        = 0;

	if (auto d = js.as_object().if_contains("domainId"); d) {
		domainId = QS(d).toUInt();
	}

	if (smtpBrevoGrezzo.isEmpty()) {
		if (smtpUser.isEmpty() || smtpPass.isEmpty()) {
			throw HttpException("smtpUser and smtpPass must be set if not using the code snippet");
		}

		smtpBrevoGrezzo = F16(R"(
smtp_sasl_auth_enable = yes
smtp_sasl_password_maps = static:{}:{}
smtp_sasl_security_options = noanonymous
smtp_tls_security_level = may
header_size_limit = 4096000
relayhost = smtp-relay.brevo.com:587
)",
		                      smtpUser, smtpPass);
	}

	{
		SslPath    sslPath(conf().myhostname);
		bj::object json;
		json["MAIN_HOSTNAME"] = conf().myhostname;
		json["FULLCHAIN"]     = sslPath.fullchain.string();
		json["SSL_KEY"]       = sslPath.key.string();
		json["BREVO_CONFIG"]  = smtpBrevoGrezzo.toStdString();

		auto res         = fileGetContents2(conf().path.templates / "main.cf", false);
		auto smtpContent = mustache(res.content, json);

		Log log;
		if (domainId) {
			auto temp   = getTempFile();
			auto domain = Container::fromId(domainId);
			filePutContents(smtpContent, temp);
			log.push(lxcPush(temp, domain.getDomainNoDot(), "/etc/postfix/main.cf"));
			log.push(lxcContainerExec(domain.getDomainNoDot(), "rcpostfix restart"));
			payload.html = pretty_print(checkPostfixReport(&domain));
			cacheWrite(F("postfixSMTP_{}_{}", domain.getDomain(), QDateTime::currentDateTime()), log.serialize(), 24 * 3600 * 31);
		} else {
			log.push(saveInto("/etc/postfix/main.cf", smtpContent));
			log.push(sudo("rcpostfix restart"));
			payload.html = pretty_print(checkPostfixReport());
			cacheWrite(F("postfixSMTP_{}_{}", "main", QDateTime::currentDateTime()), log.serialize(), 24 * 3600 * 31);
		}
	}
}

void domainDemoInfo(PMFCGI& status, Payload& payload) {
	auto       domainId = status.get.rq<uint>("domainId");
	auto       domain   = Container::fromId(domainId);
	bj::object json;
	if (domain.id) {
		//of course we have to invert the logic here
		auto mode = domain.isDemodomain ? "live" : "demo";

		json["status"] = "ok";
		//if we have a demodain we can show the ability to switch, else makes no sense
		json["okToShow"]      = !domain.demodomain.isEmpty() && domain.script == Script::Wordpress;
		json["currentDomain"] = domain.isDemodomain ? domain.demodomain.toStdString() : domain.getDomain().toStdString();
		json["text"]          = "Switch to "s + mode;
		json["mode"]          = F("setUrl('{}')", mode);
	} else {
		json["status"] = "fail";
		json["error"]  = "domain not found";
	}
	payload.html = pretty_print(json);
}

void domainSetDemo(PMFCGI& status, Payload& payload) {
	auto mode     = status.get.rq<string>("mode");
	auto domainId = status.get.rq<uint>("domainId");
	auto domain   = Container::fromId(domainId);
	domain.toogleDemo(mode);
	bj::object json;
	json["status"] = "ok";
	payload.html   = pretty_print(json);
}

void domainRemoveDemo(PMFCGI& status, Payload& payload) {
	auto domainId = status.get.rq<uint>("domainId");
	auto domain   = Container::fromId(domainId);
	domain.removeDemo();
	bj::object json;
	json["status"] = "ok";
	payload.html   = pretty_print(json);
}
