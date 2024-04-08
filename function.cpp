#include "function.h"
#include "boost/json.hpp"
#include "class/container.h"
#include "class/datakart.h"
#include "class/diteruser.h"
#include "config.h"
#include "lxcfunction.h"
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
#include "test/user.h"
#include <QSettings>
#include <cstdlib>
#include <curl/curl.h>
#include <errno.h>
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
	auto sql = "SELECT COUNT(*) as c FROM users"s;
	auto c   = mainDB->queryCacheLine2(sql, conf().devel.sqlCache, true).rq<uint>("c");
	if (c == 0) {
		dk().reset();
		DiterAdmin admin;
		auto       pass = genPasswordQS(22);
		admin.initialAdminSetup(conf().mainAdmin, pass);
		filePutContents(F8("{} : {}\n", conf().mainAdmin, pass), "login.plain", true);
	}
}

QByteArray getLastContainerFingerprintInternet() {
	auto log = sudo({"lxc image list images: | grep 'opensuse/15.5' | grep CONTAINER | grep x86_64 | head -n 1"});
	//exception is fine here...

	log.used = true;
	if (!log.stdErr.isEmpty()) {
		throw HttpException(log.stdErr.toStdString());
	}
	auto part = log.stdOut.split('|');
	if (part.size() != 10) {
		throw HttpException(F(R"(
Impossible to decode output of lxc image list, got
{}
Expecting something like 
| opensuse/15.5 (3 more)                   | e7ac8dfff196 | yes    | Opensuse 15.5 amd64 (20240112_04:20)       | x86_64       | CONTAINER       | 45.96MiB   | Jan 12, 2024 at 12:00am (UTC) |
)",
		                      log.stdOut));
	}
	return part[2].trimmed();
}

ContainerFingerprint prepareContainerFingerprintImage() {
	ContainerFingerprint f;
	auto&                log = f.log;
	log.section              = __FUNCTION__;

	auto fingerprintP = cacheRead("last15.5fingerprint", 3600 * 24 * 2);
	if (!fingerprintP) {
		{
			QByteArray fingerprint = getLastContainerFingerprintInternet();
			f.fingerprint          = fingerprint;

			cacheWrite("last15.5fingerprint", fingerprint, 3600 * 24 * 2);

			log.stdOut = "image inserted into cache";
		}

		auto checkMe = sudo(F("lxc image copy images:{} local:", f.fingerprint));
		//How to check was successfull ?
		log.push(checkMe);

		return f;
	}
	log.stdOut    = "image already cached";
	f.fingerprint = fingerprintP.value();

	return f;
}

Log reloadNginx() {
	Log l;
	l.section = __FUNCTION__;
	if (!dk().user->isManager()) {
		l.stdErr = "Only manager can reload nginx";
		return l;
	}

	auto res = sudo("nginx -t", ExecuteOpt::retarded());
	if (res.stdErr.contains("[emerg]")) {
		throw ExceptionV2("Nginx configuration error, please check the logs" + res.stdErr);
	}
	res.stdOut = res.stdErr;
	res.stdErr.clear();

	l.push(res);
	l.push(sudo("rcnginx reload"));
	return l;
}

void iniWriter(const QStringAdt& path, const IniMap& pack) {
	QSettings settings(path, QSettings::IniFormat);
	for (auto& [group, map] : pack) {
		if (group.isEmpty()) {
			for (auto& [key, value] : map) {
				settings.setValue(key, value);
			}
		} else {
			settings.beginGroup(group);
			for (auto& [key, value] : map) {
				settings.setValue(key, value);
			}
			settings.endGroup();
		}
	}
	//??? how to check error ? we read back the file ?
	//Was thinking we allow numbers as error checker
	//in that case some value must have and extra letter added -
	//example 20M so number entered will be concatenated with the string M but user enters only the number on web page
	//Maybe but not neccessary we replace the old ini with the new and
}
QByteArray poorManIni(const std::map<QString, QString>& param) {
	QByteArray res;
	for (auto& [key, value] : param) {
		res += F8("{}={}\n", key, value);
	}
	return res;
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

QByteArray checkPostfixStartOk(const Container* container) {
	Log log;
	if (container) {
		auto tlog = lxcContainerExec(container->getDomainNoDot(), "timeout 1 rcpostfix status");
		tlog.used = true;
		log       = tlog;
	} else {
		//timeout is to autoexit else it will remain stuct!
		auto tlog = sudo("timeout 1 rcpostfix status");
		tlog.used = true;
		log       = tlog;
	}

	//Output is something like this
	/*
	* postfix.service - Postfix Mail Transport Agent
	     Loaded: loaded (/usr/lib/systemd/system/postfix.service; enabled; preset: enabled)
	     Active: active (running) since Mon 2024-02-05 23:18:14 UTC; 1h 39min ago
	    Process: 1764 ExecStartPre=/bin/echo Starting mail service (Postfix) (code=exited, status=0/SUCCESS)
	    Process: 1768 ExecStartPre=/usr/bin/touch /var/spool/postfix/pid/master.pid (code=exited, status=0/SUCCESS)
	    Process: 1771 ExecStartPre=/sbin/restorecon -Rv /var/spool/postfix/pid/master.pid (code=exited, status=0/SUCCESS)
	    Process: 1772 ExecStartPre=/usr/lib/postfix/systemd/config_postfix (code=exited, status=0/SUCCESS)
	    Process: 1774 ExecStartPre=/usr/lib/postfix/systemd/update_chroot (code=exited, status=0/SUCCESS)
	    Process: 1777 ExecStartPre=/usr/lib/postfix/systemd/update_postmaps (code=exited, status=0/SUCCESS)
	    Process: 1791 ExecStart=/usr/sbin/postfix start (code=exited, status=0/SUCCESS)
	    Process: 1866 ExecStartPost=/usr/lib/postfix/systemd/wait_qmgr 60 (code=exited, status=0/SUCCESS)
	    Process: 1873 ExecStartPost=/usr/lib/postfix/systemd/cond_slp register (code=exited, status=0/SUCCESS)
	   Main PID: 1861 (master)
	      Tasks: 7 (limit: 4915)
	        CPU: 15.763s
	     CGroup: /system.slice/postfix.service
	             |- 1861 /usr/lib/postfix/bin//master -w
	             |- 1862 pickup -l -t unix -u
	             |- 1863 qmgr -l -t unix -u
	             |- 1864 postlogd -l -n postlog -t unix-dgram -u
	             |- 1868 proxymap -t unix -u
	             |-21184 trivial-rewrite -n rewrite -t unix -u
	             `-21938 cleanup -z -t unix -u

	Feb 05 23:18:14 Fx systemd[1]: Starting Postfix Mail Transport Agent...
	Feb 05 23:18:14 Fx echo[1764]: Starting mail service (Postfix)
	Feb 05 23:18:14 Fx (storecon)[1771]: postfix.service: Executable /sbin/restorecon missing, skipping: No such file or directory
	Feb 05 23:18:14 Fx postfix[1859]: postfix/postlog: starting the Postfix mail system
	Feb 05 23:18:14 Fx systemd[1]: Started Postfix Mail Transport Agent.
	*/
	if (log.stdOut.contains("Active: active (running)")) {
		log.used = true;
		return {};
	}

	return log.stdOut;
}

bool isSmtpProxyConfigured() {
	return cacheRead("smtpProxyConfigured", 0).has_value();
}

__uid_t getWwwRunId() {
	auto pwd = getpwnam("wwwrun");
	if (pwd == NULL) {
		if (errno == 0) {
			printf("User 'wwwrun' not found.\n");
		} else {
			// Use perror to print the error message
			perror("Error occurred in getpwnam");

			// Alternatively, use strerror to get the error message string
			// printf("Error occurred in getpwnam: %s\n", strerror(errno));
		}
		throw ExceptionV2("the user wwwrun does not exists");
	}

	return pwd->pw_uid;
}

bool checkSubuidInner(std::string_view file) {
	mapV2<uint, bool> map;

	auto content = fileGetContents2(file, false, 0);

	auto lines = content.content.split('\n');
	for (auto& line : lines) {
		if (line.isEmpty()) {
			continue;
		}
		auto parts = line.split(':');
		if (parts.size() != 3) {
			qCritical() << F16("Invalid line {} in {}", line, file);
			exit(1);
		}
		if (parts[0] != "root") {
			//we do not care about non root stuff
			continue;
		}
		auto ins = map.insert({parts[1].toUInt(), true});
		if (ins.second == false) {
			qCritical() << F16("Duplicate entry {} in {} in line {}", file, parts[1], line);
			exit(1);
		}
	}
	QByteArray buffer;
	auto       curUserId = getuid();
	auto       wwwrunId  = getWwwRunId();
	if (!map.contains(curUserId)) {
		buffer += F8("root:{}:1\n", curUserId);
	}
	if (!map.contains(wwwrunId)) {
		buffer += F8("root:{}:1\n", wwwrunId);
	}
	if (buffer.isEmpty()) {
		return false;
	}
	auto l = saveInto(file, content.content + buffer);
	if (l.hasError()) {
		qCritical() << l.serialize(QString());
	}
	l.used = true;
	return true;
}

void checkSubuidOuter() {
	auto a = checkSubuidInner("/etc/subuid");
	auto b = checkSubuidInner("/etc/subgid");
	if (a || b) {
		qDebug() << "Restarting lxd to apply subuid changes, will take a bit...";
		//https://github.com/RoyBellingan/DiTeR/issues/68
		auto l = sudo("rclxd restart");
		if (!l.stdErr.isEmpty()) {
			qCritical().noquote() << l.stdErr;
			exit(1);
		}
		qDebug() << "Ok LXD restarted...";
		l.used = true;
	}
}

void setHostname() {
	auto t1 = QString::fromStdString(conf().myhostname);
	t1.remove(".");
	auto log = sudo("hostname " + t1);
	log.used = true;
}

void checkInitialSetup() {
	setHostname();
	checkSubuidOuter();
	checkInitialUserExists();
	checkRoundCubeIsInstalled();
}

void checkRoundCubeIsInstalled() {
	if (cacheReadForever("RoundCubeIsInstalled").has_value()) {
		return;
	}
	qDebug() << F16("No roundcube installation detected, wait while installing into {}. It will take about 2 minutes", conf().webMailPath);

	//we of course assume is the first run and thus fake the user
	registerAdminSession();

	// //If a previous installation failed remove the container
	{
		auto container = Container::fromDomain(conf().webMailPath);
		if (container.id) {
			container.remove();
		}
		//TODO we should check there are no error!!!
		container.log.used = true;
	}

	//https://github.com/RoyBellingan/DiTeR/wiki/Roundcube
	Container container;
	container.setDomain(conf().webMailPath);

	container.script = Script::Roundcube;

	if (container.createFull() == ErrorCode::ok) {
		cacheWrite("RoundCubeIsInstalled", "1", 1E10);
	}
	qDebug() << "Ok roundcube installed!";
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

boost::json::object checkPostfixReport(const Container* container) {

	bj::object json;
	if (auto res = checkPostfixStartOk(container); res.isEmpty()) {
		json["status"] = "ok";
		json["result"] = "smtp proxy set and postix successfully restarted";
		cacheWrite("smtpProxyConfigured", "1", 1E10);
	} else {
		json["status"] = "fail";
		json["error"]  = "error restarting postfix! " + res.toStdString();
	}
	return json;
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
	//Loading a domain is enought to check if is valid, we just pretend we are an admin and get the list
	auto doms = Container::getAllDomain();
}
