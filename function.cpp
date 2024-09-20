#include "function.h"
#include "boost/json.hpp"
#include "class/datakart.h"
#include "class/tuser.h"
#include "config.h"
#include "rbk/QStacker/httpexception.h"
#include "rbk/caching/apcu2.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/hash/salt.h"
#include "rbk/minMysql/checkschema.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/runnable.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/b64.h"
#include "rbk/misc/executor.h"
#include "rbk/mustache/extra.h"
#include <cstdlib>
#include <curl/curl.h>
#include <fstream>
#include <jemalloc/jemalloc.h>
#include <pwd.h>

namespace bj = boost::json;
using namespace std;
extern DB* mainDB;

std::string defaultHeader() {
	bj::object json;

	json["BASE_PATH"] = conf().http.basePath;

	static const auto res = fileGetContents2("pages/default_header.html"s, false, 0);

	static const auto html = mustache(res.content.toStdString(), json);
	return html;
}

void checkInitialUserExists() {
	auto sql = "SELECT COUNT(*) as c FROM user"s;
	auto c   = mainDB->queryCacheLine2(sql, conf().devel.sqlCache, true).rq<uint>("c");
	if (c == 0) {
		dk().reset();
		DiterAdmin admin;
		auto       pass = genPasswordQS(22);
		admin.initialAdminSetup(conf().mainAdmin, pass);
		filePutContents(F8("{} : {}\n", conf().mainAdmin, pass), "login.plain", true);
	}
}

void cacheWrite(const QStringAdt& key, const QByteAdt& value, u64 expireAfter) {
	auto k64      = base64this(key);
	auto v64      = base64this(value);
	auto expireAt = QDateTime::currentSecsSinceEpoch() + expireAfter;
	if (!expireAfter) {
		expireAt = std::numeric_limits<typeof(expireAfter)>::max();
	}

	string sql = F(R"(
INSERT INTO cache SET 
keyName = {},
value = {},
createdAt = UNIX_TIMESTAMP(),
expireAt = {}

ON DUPLICATE KEY UPDATE 
value = {},
createdAt = UNIX_TIMESTAMP(),
expireAt = {}
)",
	               k64, v64, expireAt, v64, expireAt);

	mainDB->query(sql);
}

void cacheWriteFiveMinutes(const QStringAdt& key, const QByteAdt& value) {
	return cacheWrite(key, value, 60 * 5);
}

void cacheWriteHour(const QStringAdt& key, const QByteAdt& value) {
	return cacheWrite(key, value, 60 * 60);
}

std::optional<QByteArray> cacheRead(const QStringAdt& key, u64 maxAge) {
	SqlComposer c(mainDB);
	c.setTable("cache");
	c.push("value", "value");
	c.where->push("keyName", key);

	if (maxAge) {
		auto  expireAt = QDateTime::currentSecsSinceEpoch() - maxAge;
		SScol col;
		col.verbatim = true;
		col.setKey(F("createdAt >= {}", expireAt));
		c.where->push(col);
	}
	auto sql = c.composeSelect_V2();
	auto row = mainDB->queryCacheLine2(sql, 0, false);
	if (row.empty()) {
		return {};
	}
	return row.rq("value");
}

using namespace std::chrono_literals;
std::optional<QByteArray> cacheReadFiveMinutes(const QStringAdt& key) {
	return cacheRead(key, 5min);
}

std::optional<QByteArray> cacheReadForever(const QStringAdt& key) {
	return cacheRead(key, 0);
}

void checkInitialSetup() {
	checkInitialUserExists();
}

void checkFreeMemory() {
	std::ifstream meminfo("/proc/meminfo");
	std::string   line;

	if (!meminfo.is_open()) {
		qCritical() << "Unable to open /proc/meminfo";
		exit(1);
	}

	while (getline(meminfo, line)) {
		// Look for the line that starts with "MemAvailable" as is the one the os will be able to use normally
		//TODO log the value ? and also the other one ?
		if (line.substr(0, 7) == "MemAvailable") {
			// Extract the value from the string
			std::istringstream iss(line);
			std::string        name;
			unsigned long      value;
			iss >> name >> value;
			value = value / (1024);
			//check if lower than a certain treshold, for now we assume 256Mb is fine, a single php script can easily reach 200+
			if (value < 256) {
				if (fetchPOD("lowMemoryWarning"s).found) {
					return;
				}
				storePOD("lowMemoryWarning", "1", 600);
				qCritical() << "Low memory detected, value is" << value << "mb";
			}
		}
	}
	meminfo.close();
}

//I am quite sure we do not have mem leak, but...
void diterUsedMemory() {
	size_t allocated;
	size_t sz = sizeof(size_t);

	// Retrieve the amount of memory currently allocated by jemalloc
	if (mallctl("stats.allocated", &allocated, &sz, nullptr, 0) == 0) {
		//TODO add a check that if allocated is 0, we forget libasan on !
		allocated = allocated / 1024 / 1024;
		if (allocated > 64) {
			qCritical() << "Memory usage is" << allocated << "mb";
		}
	}
}
void maintainance() {
	while (true) {
		checkFreeMemory();
		diterUsedMemory();
		sleep(5);
	}
}

void preInit() {
	const char* config = "stats_print:true";
	mallctl("opt.stats_print", nullptr, nullptr, &config, sizeof(config));

	curl_global_init(CURL_GLOBAL_ALL);
}

std::optional<QByteArray> cacheRead(const QStringAdt& key, std::chrono::seconds maxAge) {
	return cacheRead(key, (u64)maxAge.count());
}

void checkDbSchema() {

	CheckSchema ck(mainDB, {"diter"});

	if (conf().dbMaintainance.refreshDBSchema) {
		ck.saveSchema();
		qDebug() << "schema refreshed, bye";
		exit(1);
	}

	if (conf().dbMaintainance.checkCongruency) {
		ck.checkDbSchema();
	}
}

void veryifyDBState() {
}

string getCacheBuster() {
	if (!conf().devel.cacheBusterOn) {
		return {};
	}
	return F("?ts={}", QDateTime::currentSecsSinceEpoch());
}

boost::json::object userData() {
    bj::object json;

    auto user = dk().user;
    if (user) {
        json["Full_Name"] = user->getFullName();
        json["Name"]   = user->getName();
        json["Surname"]   = user->getSurname();
        //json["current_loco"]   = user->();
        //json["permanent_loco"]   = user->();
        json["type"]   = asSWString(user->getType());
        //json["tax_code"]   = user->get();
        //json["Surname"]   = user->getSurname();
        //json["Surname"]   = user->getSurname();
        //json["Surname"]   = user->getSurname();
    }
    json["TSM"]       = getCacheBuster();
    return json;
}
