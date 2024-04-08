#include "container.h"
#include "class/adminfunction.h"
#include "class/container.h"
#include "class/datakart.h"
#include "class/panelfunction.h"
#include "config.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/log/log.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/executor.h"
#include "rbk/mustache/extra.h"

using namespace std;
extern DB* mainDB;
namespace bj = boost::json;

void createContainer(PMFCGI& status, Payload& payload) {
	(void)status;

	payload.setStandardHeaders();

	auto res = fileGetContents2("pages/createContainer.html"s, false, 0);

	bj::object json;
	json["DEFAULT_HEADER"] = defaultHeader();
	json["PANEL_HEADER"]   = panelHeader();
	json["MAIN_MENU"]      = mainMenu();

	mustache(res.content, payload.html, json);
}

void manageContainer(PMFCGI& status, Payload& payload) {
	(void)status;
	payload.setStandardHeaders();

	auto res = fileGetContents2("pages/manageContainer.html"s, false, 0);

	bj::object json;
	json["DEFAULT_HEADER"]  = defaultHeader();
	json["PANEL_HEADER"]    = panelHeader();
	json["MAIN_MENU"]       = mainMenu();
	json["CONTAINER_COUNT"] = dk().user->getAllowedContainers().size();
	if (dk().user->isManager()) {
		json["regenHTAccess"] = R"_(<a class='button' onclick="regenHTAccess()" >Regen HTAccess </a>)_";
	}

	mustache(res.content, payload.html, json);
}

std::shared_ptr<RequestBase> CreateContainerFromJson::create() const {
	return std::make_shared<CreateContainerFromJson>();
}

void CreateContainerFromJson::immediate(PMFCGI& status, Payload& payload) {
	auto decoder = parseJson(status.body);
	if (decoder.position) {
		throw HttpException(decoder.composeErrorMsg());
	}

	auto& json = decoder.json.as_object();

	container.setDomain(QS(json, "domain"));
	container.demodomain = QS(json, "demodomain", "").toLower();
	container.script     = magic_enum::fromString<Script>(asString(json, "script"));
	container.language   = magic_enum::fromString<Language>(asString(json, "language"));

	{
		auto wwwOpt = json.at("wwwOption").as_string();
		if (wwwOpt == "wwwNo") {
			container.withWWW = false;
			container.plain   = true;
		} else if (wwwOpt == "wwwOnly") {
			container.plain   = false;
			container.withWWW = true;
		} else {
			container.withWWW = true;
			container.plain   = true;
		}
	}

	bj::object res;

	if (auto reason = container.createF1(); reason != ErrorCode::ok) {
		res["status"]  = "error";
		res["message"] = F("container creation failed {}, please check log for detail", reason);
	} else {
		res["status"]      = "ok";
		res["message"]     = "Container Creation Started";
		res["containerId"] = container.id;
	}
	payload.html = pretty_print(res);
}

void CreateContainerFromJson::deferred() {
	container.createF2();
}

void getContainerStatus(PMFCGI& status, Payload& payload) {
	auto      containerId = status.get.rq<uint>("containerId");
	Container c(containerId);

	bj::object res;
	res["done"] = c.status == Container::Status::running;
	switch (c.status) {
	case Container::Status::running:
		res["status"]  = "ok";
		res["message"] = "Container creation complete!";
		break;
	case Container::Status::error:
		res["status"]  = "error";
		res["message"] = "Container creation failed, please check log for detail";
		break;
	case Container::Status::paused:
	case Container::Status::creating: {
		auto val = cacheRead(c.getCacheName(), 120);
		if (val) {
			auto j          = parseJson(*val, true);
			auto stage      = QS(j.json, "stage");
			auto progress   = j.json.at("progress").to_number<uint>();
			res["message"]  = F("Container creation in progress @ {}, current task : {}", progress, stage);
			res["progress"] = progress;
			res["status"]   = "ok";
		} else {
			res["message"] = "Container creation Error, the process might be stuct! check the log in db ";
			res["status"]  = "error";
		}
	} break;
	case Container::Status::NA:
		res["status"]  = "error";
		res["message"] = "Container not found";
		break;
	}

	payload.html = pretty_print(res);
}

void removeContainer(PMFCGI& status, Payload& payload) {
	auto containerId = status.get.rq<uint>("containerId");
	auto what        = status.get.rq<string>("what");

	bj::object json;
	auto       c = Container::fromId(containerId);

	if (what == "all") {
		auto res   = c.remove();
		c.log.used = true;
		if (ErrorCode::ok != res) {
			json["message"] = "error removing container, check log";
		} else {
			json["message"] = "Successfully removed container";
		}

	} else if (what == "reconfigure") {
		c.sslAcmeOuter();
		c.nginxConfig(true);
		c.smptConfig();
	} else {
		json["message"] = "Invalid command : " + what;
	}

	payload.html = pretty_print(json);
}

void regenHTAccess(PMFCGI& status, Payload& payload) {
	(void)status;
	auto doms = Container::getAllDomain();
	for (auto& [id, dom] : doms) {
		dom.writeHTAccess();
		dom.log.used = true;
	}
	auto log = reloadNginx();

	bj::object json;
	if (log.hasError(true)) {
		QByteArray buffer;
		for (auto& sub : log.subLogs) {
			buffer += " " + sub.stdErr;
		}
		json["message"] = buffer.toStdString();
	} else {
		json["message"] = "ok";
	}
	log.used     = true;
	payload.html = pretty_print(json);
}
