#include "container.h"
#include "class/datakart.h"
#include "class/dovecot.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "extra.h"
#include "function.h"
#include "lxcfunction.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/QStacker/httpexception.h"
#include "rbk/RAII/resetAfterUse.h"
#include "rbk/dateTime/util.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/filesystem/folder.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/hash/salt.h"
#include "rbk/minCurl/mincurl.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include "rbk/misc/b64.h"
#include "rbk/misc/executor.h"
#include <qfileinfo.h>

namespace bj = boost::json;
using namespace std;

extern DB* mainDB;

Container Container::fromId(u64 id) {
	Container container(id);
	return container;
}

std::string progressJson(std::string_view stage, uint progress) {
	bj::object json;
	json["stage"]    = stage;
	json["progress"] = progress;
	return pretty_print(json);
}

Container Container::fromDomain(const QStringAdt& domain) {
	Container container;

	auto sql = F8("SELECT * FROM containers WHERE domain = '{}'", domain);
	auto row = mainDB->queryCacheLine2(sql, 0, false);
	if (row.empty()) {
		return container;
	}

	container.fromRow(row);
	return container;
}

Container::Container(u64 id_) {
	auto sql = F8("SELECT * FROM containers WHERE id = {}", id_);
	auto row = mainDB->queryCacheLine2(sql, 0, false);
	if (row.empty()) {
		throw HttpException(F("Impossible to find container {}", id_));
	}

	fromRow(row);
}

QString Container::getIp() const {
	if (ip.isEmpty()) {
		throw ExceptionV2("ip is NOT set");
	}
	return ip;
}

void Container::setDomain(const StringAdt& old) {
	//https://codereview.qt-project.org/c/qt/qtbase/+/440068 QString is not calling detach on remove! in 6.4! in 6.6 looks ok
	//In addition calling detach trigger a heap-use-after-free
	domain = QString::fromStdString(old).toLower();

	domainNoDot = QString::fromStdString(old);
	domainNoDot = domainNoDot.remove(".");
	domainNoDot = domainNoDot.remove("-");
}

ErrorCode Container::insertDB() {
	//pre register in the DB some info
	SqlComposer c(mainDB);
	c.setTable("containers");
	c.push("domain", domain);
	c.push("demodomain", demodomain);

	c.push("phpv", phpv);
	c.push("script", script);
	c.push("suseVersion", "15.5");
	c.push("language", language);
	c.push("containerFingerprint", lxcFingerPrint);
	c.push("repolink", repolink);
	c.push("status", status);
	if (script == Script::Roundcube) {
		c.push("doNotShow", 1);
	} else {
		c.push("doNotShow", 0);
	}
	c.push("plain", plain);
	c.push("withWWW", withWWW);
	c.push("isDemodomain", isDemodomain);

	try {
		mainDB->query(c.composeInsert());
	} catch (DBException& e) {
		if (e.errorType == DBException::Duplicate) {
			bj::object j;
			j["status"]        = "error";
			j["message"]       = "Container already exists!";
			dk().payload->html = pretty_print(j);
			return ErrorCode::alreadyExistent;
		}
	}
	id = mainDB->lastId();
	return ErrorCode::ok;
}

bool Container::preCreationCheck() {
	//TODO check if the container already exists
	//TODO check if the domain already exists
	//TODO check if the domain is already in use

	return true;
}

void Container::initThings4Creation() {
	dbPassword   = genPasswordQS(32);
	logfile      = conf().path.log / "containersCreation" / F("{}_{}.log", domainNoDot, now4file());
	status       = Status::creating;
	isDemodomain = !demodomain.isEmpty();
}

ErrorCode Container::remove() {
	if (!dk().user->isManager()) {
		userAuditTrail(dk().user->getId(), F("container for {} removal failed", domain), ErrorCode::privilegeError);
		dk().user->logout();
		return ErrorCode::privilegeError;
	}
	try {
		auto sql = F("DELETE FROM diter.`containers` WHERE `id` = {}", id);
		mainDB->query(sql);
		dropDatabase();
	} catch (...) {
		//TODO handle
		//maybe was just non existant.
	}
	auto state = getState(domainNoDot);
	if (state.status_code != LXCStatus::Missing) {
		log.push(sudo("lxc stop " + domainNoDot));
		log.push(sudo("lxc delete " + domainNoDot));
		dk().user->auditTrail(F("container for {} removed", domain), ErrorCode::ok);
	}

	{
		//FIXME this is probably wrong, maybe we do not want to remove all user stuff... but only recreate a container!
		auto log2 = sudo("rm -rf " + getPath().string());
		log2.used = true;
	}
	Dovecot::removeDomain(domain);
	dk().user->auditTrail(F("enviroment for {} removed", domain), ErrorCode::ok);
	return ErrorCode::ok;
}

void Container::dropDatabase() {
	try {
		auto dbName = domainNoDot;

		mainDB->skipWarning = true;
		mainDB->query("DROP DATABASE IF EXISTS `" + domainNoDot + "`");
		mainDB->skipWarning = true;
		mainDB->query(F("DROP USER IF EXISTS `{}`@`{}`;", domainNoDot, ip));

		mainDB->query("flush privileges;");

	} catch (...) {
		//TODO handle
		//             //maybe was just non existant.
	}
}

bool Container::lxcInit() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	{
		auto res = prepareContainerFingerprintImage();
		log.push(res.log);
		lxcFingerPrint = res.fingerprint;
	}

	{
		auto res = LXC::create(domainNoDot, lxcFingerPrint);
		log.push(res.log);
		if (res.status != LXCStatus::Running) {
			logs.stdErr = F8("Container creation error, status is {}", asString(res.status));
			return false;
		}
	}

	// if (auto state = wait4State(domainNoDot, LXCStatus::Stopped, 5.0); state.status_code == LXCStatus::Timeout) {
	// 	logs.stdErr = F8("Container not ready after 5 second, status is {}", asString(state.status_code));
	// 	return false;
	// }

	// LXC::start(domainNoDot);
	// if (auto state = wait4State(domainNoDot, LXCStatus::Running, 5.0); state.status_code == LXCStatus::Timeout) {
	// 	logs.stdErr = F8("Container not ready after 5 second, status is {}", asString(state.status_code));
	// 	return false;
	// }
	return true;
}

bool Container::installBasePackage() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	//add repo
	logs.push(lxcContainerExec(domainNoDot, "zypper ar https://download.opensuse.org/repositories/devel:languages:php/openSUSE_Leap_15.5/devel:languages:php.repo"));
	//import key
	logs.push(lxcContainerExec(domainNoDot, "zypper --gpg-auto-import-keys refresh"));

	//install
	//php8-APCu and php8-imagick are not available pre packed in the 8.2 version, I would say for now is not critical and we can skip... but we have to check as will allow a quite sensible boost in performance for wordpress
	//https://forums.opensuse.org/t/php-8-2-imagick-apcu-for-leap-15-5/169869/2 is marked as solved so might be a temporary problem that once in a while happens
	//https://github.com/RoyBellingan/DiTeR/issues/66
	//
	//we allow to change the packet list from the db
	auto list = cacheRead("containerPacketList", 0);
	if (!list.has_value()) {
		auto defaultList = "wget php8 php8-APCu php8-iconv php8-exif php8-bcmath php8-ctype php8-dom php8-imagick php8-fpm php-composer2 php8-opcache php8-mbstring php8-fileinfo php8-curl php8-mysql php8-soap php8-shmop php8-tidy php8-intl php8-gd php8-gettext php8-gmp";
		cacheWrite("containerPacketList", defaultList, 0);
		list = defaultList;
	}

	auto state = lxcContainerExec(domainNoDot, " zypper -n in " + list.value());
	logs.push(state);

	if (state.stdOut.contains("Problem")) {
		logs.stdErr = "Problem installing the base package !";
		status      = Status::error;
		qCritical().noquote() << state.serialize(QString());
		cacheWriteFiveMinutes(cacheName, progressJson("Problem installing the base package" + state.stdOut.toStdString(), 0));

		return false;
	}

	return state.stdErr.isEmpty();
}

bool Container::removeUNRepos() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	auto source = conf().path.script / "removerepo.sh";
	auto dest1  = F("{}/home/{}", domainNoDot, "removerepo.sh");
	auto dest2  = F("/home/{}", "removerepo.sh");

	logs.push(sudo(F16("lxc file push {} {}", source.string(), dest1)));
	logs.push(sudo(F16("lxc exec {} -- chmod +x {}", domainNoDot, dest2)));
	logs.push(sudo(F16("lxc exec {} -- {}", domainNoDot, dest2)));

	return true;
}

bool Container::createDatabase() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	mainDB->query("CREATE DATABASE " + domainNoDot);
	mainDB->query(F("CREATE USER `{}`@`{}` IDENTIFIED BY '{}';", domainNoDot, getIp(), dbPassword));
	mainDB->query(F("GRANT ALL PRIVILEGES ON `{}`.* TO `{}`@`{}`  WITH GRANT OPTION;", domainNoDot, domainNoDot, ip));
	mainDB->query("flush privileges;");

	return true;
}

bool Container::nginxConfig(bool ssl) {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});
	//we also REMOVE the old .conf file to havoid stuff, -f is to suppress the error in case does NOT exists
	logs.push(sudo("rm -f /etc/nginx/vhosts.d/" + domain + ".conf"));
	logs.push(sudo("rm -f /etc/nginx/vhosts.d/" + demodomain + ".conf"));
	logs.push(sudo("rm -f /etc/nginx/vhosts.d/serviceDomain." + domain + ".conf"));
	logs.push(sudo("rm -f /etc/nginx/vhosts.d/serviceDomain." + demodomain + ".conf"));

	NginxOpt opt;
	opt.ssl   = ssl;
	opt.wwww  = false;
	opt.plain = true;
	//for the moment we just set to true
	opt.setForcedHTTPS(conf().devel.forceSslOn);
	{
		nginxConfigInner(demodomain, opt);
		opt.serviceDomain = true;
		nginxConfigInner(demodomain, opt);
	}
	opt.serviceDomain = false;
	opt.wwww          = withWWW;
	opt.plain         = plain;
	nginxConfigInner(domain, opt);

	if (conf().http.serviceSite) {
		opt.serviceDomain = true;
		nginxConfigInner(domain, opt);
	}

	writeHTAccess();

	return true;
}

bool Container::nginxConfigInner(const QString& site2listen, const NginxOpt& opt) {
	if (site2listen.isEmpty()) {
		return false;
	}
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	auto       file = fileGetContents2(conf().path.templates / "vhosts.nginx.conf", false);
	bj::object json;
	auto       serverName = site2listen;
	if (opt.wwww) {
		serverName += " www." + site2listen;
	}

	{
		auto port = conf().devel.httpPort;
		if (opt.serviceDomain) {
			json["ROOT_FOLDER"] = getPath().string();
			port                = 2082;
		} else {
			json["ROOT_FOLDER"] = getHTMLPath().string();
		}

		json["HTTP_LISTEN_BLOCK"] = F(R"(
	listen [::]:{};
	listen {};
	)",
		                              port, port);
	}
	json["SERVER_NAME"] = serverName.toStdString();
	json["DOMAIN"]      = site2listen.toStdString();

	json["CONTAINER_IP"] = ip.toStdString();
	if (opt.ssl) {
		SslPath sslPath(site2listen);
		sslPath.existsAndValid(opt.wwww, opt.plain);
		if (sslPath.valid) {
			if (opt.gotForcedHTTPS()) {
				json["FORCED_SSL"] = F(R"(
if ($scheme = http) {{
	return 301 https://{}$request_uri;
}})",
				                       site2listen);
			}
			{
				uint port = 443;
				if (opt.serviceDomain) {
					port = 2083;
				}

				//this will give a deprecation warnin since 1.25.3, but 15.5 still has 1.25.1
				json["SSL_BLOCK"] = F(R"(
	listen [::]:{} ssl;
	listen {} ssl http2;
	ssl_certificate {};
	ssl_certificate_key {};
)",
				                      port, port, sslPath.fullchain, sslPath.key);
			}
		}
	}

	json["CONTAINER_IP"] = ip.toStdString();

	if (opt.serviceDomain) {
		auto path        = getHTAccessPath().string();
		json["HTACCESS"] = F(R"(
		auth_basic "Restricted";
		auth_basic_user_file {};
)",
		                     path);
	}

	auto content  = mustache(file.content, json);
	auto fileName = site2listen + ".conf";
	if (opt.serviceDomain) {
		fileName.prepend("serviceDomain.");
	}
	logs.push(saveInto("/etc/nginx/vhosts.d/" + fileName, content));

	logs.push(reloadNginx());

	return true;
}

bool Container::updateInDbF2() const {
	SqlComposer c(mainDB);
	c.setTable("containers");
	c.push("ip", ip);
	c.push("containerFingerprint", lxcFingerPrint);
	c.where->push("id", id);
	auto sql = c.composeUpdate();
	//auto sql = F("UPDATE containers SET ip = '{}', containerFingerprint = {} WHERE id = {}", ip,lxcFingerPrint, id);
	mainDB->query(sql);
	return true;
}

void Container::saveAdvancementInDb() {
	SqlComposer c(mainDB);
	c.setTable("containers");
	c.push("creationLog", log.serialize());
	c.push("status", status);
	c.where->push("id", id);
	auto sql = c.composeUpdate();
	//auto sql = F("UPDATE containers SET creationLog = {} WHERE id = {}", base64this(log.serialize()), id);
	mainDB->query(sql);
}

bool Container::updateHosts() {
	if (!conf().devel.updateHosts) {
		return true;
	}
	auto cmd = F16("echo '127.0.0.1 {}' | sudo tee -a /etc/hosts", domain);
	log.push(sudo(cmd));
	return true;
}

void Container::fromRow(const sqlRow& row) {

	row.rq("id", id);
	row.rq("domain", domain);
	row.rq("ip", ip);
	row.rq("script", script);
	row.rq("language", language);
	row.rq("phpv", phpv);
	row.rq("containerFingerprint", lxcFingerPrint);
	row.rq("repolink", repolink);
	row.rq("status", status);
	row.rq("doNotShow", doNotShow);
	row.rq("demodomain", demodomain);
	demodomain = demodomain.toLower();
	row.rq("plain", plain);
	row.rq("withWWW", withWWW);
	row.rq("isDemodomain", isDemodomain);
	row.rq("dbPrefix", dbPrefix);

	setDomain(domain);

	/***/
	if (isDemodomain && demodomain.isEmpty()) { //if is on the demo mode, we MUST have a valid demodomain string! else the db is in an incongruent state
		throw ExceptionV2(F("You are in demodomain mode, but there is NO demodomain... check the db for domain : {} ({})", domain, id));
	}
}

QString Container::getDomainNoDot() const {
	return domainNoDot;
}

boost::json::object Container::getProgress() const {
	bj::object j;

	auto res = cacheRead(F("containerCreationStatus_{}", id), 300);
	if (res.has_value()) {
		auto inner   = parseJson(res.value(), true).json.as_object();
		j["success"] = "ok";
		j["message"] = F("Stage: {} Progress: {}", QS(inner["stage"]), inner["progress"].as_int64());
		return j;
	}

	j["error"]   = "no data found";
	j["message"] = "container progress data not found";
	return j;
}

void Container::toogleDemo(std::string_view mode) {
	isDemodomain = true;
	if (mode == "live") {
		isDemodomain = false;
	}

	auto from = isDemodomain ? demodomain : domain;
	auto to   = isDemodomain ? domain : demodomain;

	auto                prefix = domainNoDot + "." + dbPrefix;
	std::vector<string> sql;
	sql.push_back(F("UPDATE {}options SET option_value = replace(option_value, 'https://{}', 'https://{}') WHERE option_name = 'home' OR option_name = 'siteurl';", prefix, from, to));
	sql.push_back(F("UPDATE {}posts SET guid = replace(guid, 'https://{}','https://{}'); ", prefix, from, to));
	sql.push_back(F("UPDATE {}posts SET post_content = replace(post_content, 'https://{}', 'https://{}'); ", prefix, from, to));
	sql.push_back(F("UPDATE {}postmeta SET meta_value = replace(meta_value,'https://{}','https://{}'); ", prefix, from, to));
	//just in case also from http
	sql.push_back(F("UPDATE {}options SET option_value = replace(option_value, 'http://{}', 'https://{}') WHERE option_name = 'home' OR option_name = 'siteurl';", prefix, from, to));
	sql.push_back(F("UPDATE {}posts SET guid = replace(guid, 'http://{}','https://{}'); ", prefix, from, to));
	sql.push_back(F("UPDATE {}posts SET post_content = replace(post_content, 'http://{}', 'https://{}'); ", prefix, from, to));
	sql.push_back(F("UPDATE {}postmeta SET meta_value = replace(meta_value,'http://{}','https://{}'); ", prefix, from, to));

	for (string& s : sql) {
		mainDB->query(s);
	}

	//update in the domain table the isDomain value with the new one
	mainDB->query(F("UPDATE containers SET isDemodomain = {} WHERE id = '{}'", isDemodomain, id));
}

bool Container::removeDemo() {
	if (demodomain.isEmpty()) {
		return true;
	}

	//set empty the demodomain string in db
	mainDB->query(F("UPDATE containers SET demodomain = '' WHERE id = '{}'", id));

	//remove the SSL certificate for the demo domain
	SslPath sslPath(demodomain);
	sslPath.deleteFolder();

	//remove the nginx .conf file
	auto confFile = "/etc/nginx/vhosts.d/" + demodomain;
	auto l        = sudo("rm " + confFile);
	l.used        = true;
	return true;
}

std::string Container::getCacheName() {
	if (cacheName.empty()) {
		cacheName = F("containerCreationStatus_{}", id);
	}
	return cacheName;
}

mapV2<u64, Container> Container::getAllDomain() {
	mapV2<u64, Container> map;
	auto                  sql = "SELECT * FROM containers";
	auto                  res = mainDB->query(sql);
	for (auto& row : res) {
		try {
			Container c;
			c.fromRow(row);
			map.insert({c.id, c});
		} catch (exception& e) {
			echo(e.what());
		}
	}
	return map;
}

QString Container::getDomain() const {
	return domain;
}

ErrorCode Container::createFull() {
	if (auto res = createF1(); res != ErrorCode::ok) {
		return res;
	}
	return createF2();
}

ErrorCode Container::createF1() {
	OnExit onExit([this] {
		saveAdvancementInDb();
	});

	if (!dk().user->isManager()) {
		userAuditTrail(dk().user->getId(), F("container for {} creation failed", domain), ErrorCode::privilegeError);
		dk().user->logout();
		status = Status::error;
		return ErrorCode::privilegeError;
	}
	status = Status::creating;

	if (!preCreationCheck()) {
		status = Status::error;
		return ErrorCode::invalidState;
	}

	initThings4Creation();
	if (auto res = insertDB(); res != ErrorCode::ok) {
		status = Status::error;
		return res;
	}

	cacheWrite(getCacheName(), progressJson("Initiatalizing", 1), 100);

	userAuditTrail(dk().user->getId(), F("container for {} db registered", domain), ErrorCode::ok);

	return ErrorCode::ok;
}

ErrorCode Container::createF2() {
	OnExit onExit([this] {
		saveAdvancementInDb();
	});

	if (status != Status::creating) {
		return ErrorCode::invalidState;
	}

	if (!lxcInit()) {
		//handle failed initialization
		return ErrorCode::invalidState;
	}
	cacheWrite(cacheName, progressJson("Bare Container Created", 10), 100);

	if (!folderBinding()) {
		return ErrorCode::invalidState;
	}
	updateHosts();

	{
		auto resIp = getContainerIp(domainNoDot, 10.0);
		log.push(resIp.log);
		if (resIp.log.hasError()) {
			log.stdErr = "error while fetching IP, Is the container running ?";
			return ErrorCode::invalidState;
		}

		ip = resIp.ip;

		if (ip.isEmpty()) {
			log.stdErr   = "too much time to get IP, Is the container running ?";
			log.category = Log::Category::Error;
			return ErrorCode::invalidState;
		}
	}
	updateInDbF2();
	if (!removeUNRepos()) {
		return ErrorCode::invalidState;
	}

	cacheWriteFiveMinutes(cacheName, progressJson("Installing base software", 22));

	if (!createDatabase()) {
		return ErrorCode::invalidState;
	}
	if (!writeConnectionParameterInsideContainer()) {
		return ErrorCode::invalidState;
	}

	if (!installBasePackage()) {
		return ErrorCode::invalidState;
	}

	cacheWriteFiveMinutes(cacheName, progressJson("Configuring software", 40));

	if (!nginxConfig()) {
		return ErrorCode::invalidState;
	}

	cacheWriteFiveMinutes(cacheName, progressJson("Configuring Php", 55));
	if (!PhpFPMConfig()) {
		return ErrorCode::invalidState;
	}

	cacheWriteFiveMinutes(cacheName, progressJson("Generating SSL Certificate", 65));
	if (!sslAcmeOuter()) {
		return ErrorCode::invalidState;
	}
	cacheWriteFiveMinutes(cacheName, progressJson("Configuring HTTPS", 75));
	if (!nginxConfig(true)) {
		return ErrorCode::invalidState;
	}
	cacheWriteFiveMinutes(cacheName, progressJson("Configuring Email - IMAP", 80));
	if (!imapConfig()) {
		return ErrorCode::invalidState;
	}
	cacheWriteFiveMinutes(cacheName, progressJson("Configuring Email - SMTP", 83));
	if (!smptFull()) {
		return ErrorCode::invalidState;
	}

	cacheWriteFiveMinutes(cacheName, progressJson("Installing Script", 88));

	if (!installScript()) {
		return ErrorCode::invalidState;
	}

	cacheWriteFiveMinutes(cacheName, progressJson("Restarting", 99));

	adminerSetup();
	filesGallerySetup();

	if (!finaltouches()) {
		return ErrorCode::invalidState;
	}

	status = Status::running;
	cacheWriteFiveMinutes(cacheName, progressJson("Great!", 101));

	return ErrorCode::ok;
}

bool Container::phpRawEgitClone() {
	return true;
}

bool Container::launchContainerInner() {
	return true;
}

bool Container::PhpFPMConfig() {
	Log logs;
	logs.section = __FUNCTION__;

	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	//See also https://github.com/RoyBellingan/DiTeR/wiki/Php-INI-Override
	{
		std::map<QString, QString> param;
		param["post_max_size"]       = "100M";
		param["upload_max_filesize"] = "100M";
		param["max_execution_time"]  = "120";
		param["max_input_time"]      = "1800";
		param["max_input_vars"]      = "1000";
		//wordpress is our worst enemy, we found many many time very high usage of memory
		param["memory_limit"]      = "256M";
		param["disable_functions"] = "exec,passthru,shell_exec,system,proc_open,popen,show_source";
		param["allow_url_fopen"]   = "Off";
		param["allow_url_include"] = "Off";

		IniMap pack;
		pack["PHP"] = param;
		auto temp   = getTempFile();
		iniWriter(temp, pack);
		logs.push(lxcPush(temp, domainNoDot, "/etc/php8/fpm/php.ini"));
	}
	{
		//TODO of course almost all of this has to be editable via the panel, based on the user tier we can limit the amount of resources of couse
		std::map<QString, QString> param;
		param["user"]   = "wwwrun";
		param["group"]  = "www";
		param["listen"] = "0.0.0.0:9000";
		param["pm"]     = "dynamic";

		//We MUST have very restrictive value, else we will need ton of ram!
		//ONLY if a site actually has lot of traffic we can allow to have more resources
		param["pm.max_children"]      = "2";
		param["pm.start_servers"]     = "1";
		param["pm.min_spare_servers"] = "1";
		param["pm.max_spare_servers"] = "1";
		//https: //github.com/RoyBellingan/DiTeR/issues/63
		param["pm.max_requests"] = "100";

		IniMap pack;
		pack[domainNoDot] = param;
		auto temp         = getTempFile();
		iniWriter(temp, pack);
		//Absolute mad man, php config is using an invalid sintax -.- I can not believe!

		//Double mad man, Qt setting does not let you have the stream ,but only write on the file ! so even more work read and write back olè!
		auto res = fileGetContents2(temp);
		res.content.append("\nphp_flag[display_errors] = off\n");
		filePutContents(res.content, temp);

		logs.push(lxcPush(temp, domainNoDot, "/etc/php8/fpm/php-fpm.d/www.conf"));
	}

	//In php8.2 installed from the repo that we add, look like the default do not exists and the .conf is already ok
	//l.push(lxcExec(domainNoDot, "cp /etc/php8/fpm/php-fpm.conf.default /etc/php8/fpm/php-fpm.conf"));

	//TODO check for error ecc ? but how ? Send some data to the php handler and see what it send back maybe ...!
	logs.push(lxcContainerExec(domainNoDot, "rcphp-fpm restart", ExecuteOpt::retarded()));
	logs.push(lxcContainerExec(domainNoDot, "systemctl enable php-fpm.service", ExecuteOpt::retarded()));

	log.push(logs);
	return true;
}

bool Container::smptConfig() {
	/*no need*/
	if (script != Script::Wordpress) {
		return true;
	}

	Log logs;
	logs.section = __FUNCTION__;

	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	auto file = fileGetContents2(conf().path.templates / "container.postfix.cf", false);

	{
		std::map<QString, QString> param;
		param["relayhost"]  = QStringAdt(conf().hostIP);
		param["myhostname"] = domain;

		file.content.append(poorManIni(param));
	}

	logs.push(lxcPushData(file.content, domainNoDot, "/etc/postfix/main.cf"));
	logs.push(lxcContainerExec(domainNoDot, "systemctl stop postfix"));
	logs.push(lxcContainerExec(domainNoDot, "systemctl start postfix"));

	log.push(logs);
	return true;
}

bool Container::smptFull() {
	if (script != Script::Wordpress) {
		return true;
	}

	Log logs;
	logs.section = __FUNCTION__;

	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	logs.push(lxcContainerExec(domainNoDot, "zypper -n in postfix inotify-tools"));
	logs.push(lxcContainerExec(domainNoDot, "systemctl enable postfix"));
	//First time is started it changes the config file in a WRONG WAY -.- https://bugzilla.opensuse.org/show_bug.cgi?id=1217862
	logs.push(lxcContainerExec(domainNoDot, "systemctl start postfix"));
	logs.push(lxcContainerExec(domainNoDot, "systemctl stop postfix"));

	//enable alone DO NOT START
	logs.push(lxcContainerExec(domainNoDot, "systemctl enable postfix"));

	return smptConfig();
}

bool Container::imapConfig() {
	/*no need*/
	if (script == Script::Roundcube) {
		return true;
	}

	Log logs;
	logs.section = __FUNCTION__;

	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	logs.push(Dovecot::addDomain(domain));
	logs.push(Dovecot::addDomain(demodomain));
	logs.push(Dovecot::reload());
	log.push(logs);
	return true;
}

bool Container::writeConnectionParameterInsideContainer() {
	return true;

	//I do not see atm any valid reason to write this file, no one is going to use those thing inside the container
	//and in any case those can be easily found in other places
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	std::map<QString, QString> param;
	param["DB_NAME"]     = domainNoDot;
	param["DB_USER"]     = domainNoDot;
	param["DB_PASSWORD"] = dbPassword;
	param["DB_HOST"]     = QStringAdt(conf().hostIP);
	logs.push(saveInto(getPath() / "connection.ini", poorManIni(param)));

	log.push(logs);
	return true;
}

std::filesystem::path Container::getPath() const {
	return F("/srv/www/{}", domain);
}

std::filesystem::path Container::getHTMLPath() const {
	return getPath() / "html";
}

std::filesystem::__cxx11::path Container::getHTAccessPath() const {
	return conf().path.htacces / domain.toStdString();
}

bool Container::installWordPress() {
	if (script != Script::Wordpress) {
		return true;
	}

	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	auto wpPath = getPath() / "wp.tar.gz";

	QStringList steps;
	steps << F16("wget -q {} -O {}", conf().path.wordpress.get(language), wpPath);
	//you MUST specifify the target in this case for *REASON*
	steps << F16("tar -xf {} -C {}", wpPath, getHTMLPath());
	steps << F16("mv {} {}", getHTMLPath() / "wordpress/*", getHTMLPath());
	steps << F16("rm {} ", wpPath);
	for (auto& step : steps) {
		logs.push(sudo(step));
	}
	//remove now empty wordpress folder
	rmdirV2(getPath() / "wordpress");
	//remove wordpress install package

	auto file = fileGetContents2(conf().path.templates / "wp-config.php", false);

	bj::object json;
	json["DOMAIN"]   = domainNoDot.toStdString();
	json["PASSWORD"] = dbPassword.toStdString();
	json["IP"]       = conf().hostIP;

	logs.push(saveInto(getHTMLPath() / "wp-config.php", mustache(file.content, json)));
	log.push(logs);
	return true;
}

bool Container::folderBinding() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	logs.push(sudo("mkdir -p " + getPath().string()));
	logs.push(sudo("mkdir -p " + getHTMLPath().string()));

	logs.push(sudo(F("chown wwwrun:www {} -R", getPath())));
	logs.push(sudo(F("chown wwwrun:www {} -R", getHTMLPath())));

	//create email folder, -p to ignore warning it already exists
	logs.push(sudo("mkdir -p /var/mail/vmail/" + domain));
	logs.push(sudo("chown 501:501 /var/mail/vmail/" + domain + " -R"));
	{
		//shareddir1 is just the name of the share
		auto cmd = F16("lxc config device add {} shareddir1 disk path=/srv/www/{} source=/srv/www/{}", domainNoDot, domain, domain);
		logs.push(sudo(cmd));
	}

	//This must be a -r system account and we choose the -u id, we do not really care about groups in the container
	logs.push(lxcContainerExec(domainNoDot, F16("useradd wwwrun -r -u {}", getWwwRunId())));

	auto wwwId = getWwwRunId();
	//We do NOT restart after this operation, as we do NOT normally manipulate mapped file from inside
	auto remap1 = F("both {} {}", wwwId, wwwId);
	logs.push(sudo(F16("lxc config set {} raw.idmap \"{}\"", domainNoDot, remap1)));

	if (conf().devel.useSystemCachedRepo) {
		/*
		 * Be sure to have in /etc/subuid
		 * root:1000:1
		 * which mean user root is allowed to remap the user 1000 (the 1 mean only 1 id is allowed, so not a range)
		 * same in /etc/subgid
		 */
		RBK::mkdir("zyppCache");
		auto curPath = QFileInfo("zyppCache/").absolutePath();

		{
			auto cmd = F16("lxc config device add {} repoCache disk path={} source={}", domainNoDot, "/var/cache/zypp", curPath);
			logs.push(sudo(cmd));
			logs.push(lxcContainerExec(domainNoDot, "zypper modifyrepo -k --all"));
		}
		auto curuid = getuid();
		if (!curuid) {
			throw ExceptionV2("getuid returned 0!");
		}
		if (curuid < 1000) {
			throw ExceptionV2(F("getuid returned {} ! What user are using ???", curuid));
		}

		auto remap2 = F("both {} {}", curuid, 0);

		//yes lxd sintax to have multiple remap is one of the worst thing ever seen
		//in case of problem use lxc config show  to see what is going on
		auto cmd = F16(R"( echo -e "{}\n{}" | lxc config set {} raw.idmap - )", remap2, remap1, domainNoDot);
		logs.push(sudo(cmd));

		//we must restart to apply the setting in this case, there are rare case where the restart do not work! //TODO check if we have stdErr and abort ?
		ExecuteOpt opt;
		opt.maxTimeInS = 15;
		logs.push(sudo("lxc restart " + domainNoDot, opt));

		logs.push(sudo(cmd));
	}

	return true;
}

bool Container::sslAcmeOuter() {
	if (isDemodomain) {
		sslAcmeInner(demodomain, false, true);
		return true;
	}

	//https://github.com/RoyBellingan/DiTeR/issues/67
	if (script == Script::Roundcube) {
		sslAcmeInner(domain, false, true);
	} else {
		sslAcmeInner(domain, withWWW, plain);
	}

	return true;
}

bool Container::sslAcmeInner(const QString& site2listen, bool www, bool plain_) {
	if (site2listen.isEmpty()) {
		return true;
	}
	Log logs;
	logs.section = F16("{} for site {}", __FUNCTION__, site2listen);
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	QString cmd;
	if (plain_) {
		cmd += " -d " + site2listen;
	}
	if (www) {
		cmd += " -d www." + site2listen;
	}

	if (cmd.isEmpty()) {
		throw ExceptionV2("no www & no plain ? what is this a joke ?");
	}

	SslPath sslPath(site2listen);
	sslPath.existsAndValid(www, plain_);
	if (sslPath.valid) {
		logs.stdOut = "ssl certs are still valid";
		return true;
	}
	//check if the path already exists and are still valid (IE at least 7 days more of life)

	//We wil not use the default one as it has given us some error already, this should be the fall back, so in case
	//of error rewire a retry and omit this part ?
	//https://github.com/RoyBellingan/DiTeR/issues/31
	auto sslServer = "--server https://acme-v02.api.letsencrypt.org/directory";

	{
		//https://github.com/acmesh-official/acme.sh/issues/4993
		//Acme.sh retarded thing is this one, he does not know where it is ? so how does it even configured itself!!! ridicolous
		//also is not even warning that is not set, double ridicolous
		ExecuteOpt opt;

		const char* home = std::getenv("HOME");
		if (!home) {
			throw ExceptionV2("the enviromental variable HOME is needed to make acme working");
		}

		opt.custom_env["HOME"] = home;

		auto res = execute(F16("{} --issue {} -w /srv/www/letssl/ {}", conf().path.acmeShPath, cmd, sslServer), opt);
		logs.push(res);
	}

	if (auto err = sslPath.existsAndValid(www, plain_); !sslPath.valid) {
		Log lo;
		lo.section = "cert checking failed for " + site2listen;
		lo.stdErr  = err.toUtf8();
		logs.push(lo);
		return false;
	}

	return true;
}

bool Container::adminerSetup() {
	if (script == Script::Roundcube) {
		return true;
	}
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	//copy the adminer.php file inside the container
	logs.push(copyInto(conf().path.templates / "adminer.php", getPath() / "adminer.php"));

	//compile the template and save into
	bj::object json;
	json["USERNARME"] = domainNoDot.toStdString();
	json["PASSWD"]    = dbPassword.toStdString();
	json["DB"]        = domainNoDot.toStdString();
	json["IP"]        = conf().hostIP;

	logs.push(mustacheSudo(conf().path.templates / "adminerLogin.php", getPath() / "adminerLogin.php", json));
	return true;
}

bool Container::filesGallerySetup() {
	if (script == Script::Roundcube) {
		return true;
	}
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	//copy the filesGallery.php file inside the container
	logs.push(copyInto(conf().path.templates / "filesGallery.php", getPath() / "filesGallery.php"));

	//copy the config file and put in a subfolder
	auto confPath = getPath() / "_files/config";

	logs.push(sudo("mkdir -p " + confPath.string()));
	logs.push(sudo("chown wwwrun:www -R " + getPath().string()));

	logs.push(copyInto(conf().path.templates / "fileGalleryConfig.php", confPath / "config.php"));
	return true;
}

bool Container::finaltouches() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	logs.push(sudo(F("chown wwwrun:www {} -R", getHTMLPath())));

	//refresh and start a new life
	logs.push(sudo("lxc restart " + domainNoDot));
	//we wait until the ip is ready
	auto resIp = getContainerIp(domainNoDot, 10.0);
	log.push(resIp.log);

	if (resIp.log.hasError()) {
		log.stdErr = "too much time to get IP, Is the container running ?";
		return false;
	}

	if (resIp.ip.isEmpty()) {
		log.stdErr   = "too much time to get IP, Is the container running ?";
		log.category = Log::Category::Error;
		return false;
	}

	logs.push(logs);
	return true;
}

bool Container::confirmationPing() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
	});

	QString urlToBeChecked;

	if (demodomain.isEmpty()) {
		urlToBeChecked = "https" + demodomain + "/pinging.php";
	} else {
		urlToBeChecked = "https" + domain + "/pinging.php";
	}

	auto res = urlGetContent2(urlToBeChecked);
	return true;
}

bool Container::writeHTAccess() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] { log.push(logs); });

	string buffer;
	//list of user that can manage this container
	auto users = DiterUser::getUser4Container(id);
	for (auto& user : users) {
		buffer += F("{}:{}\n", user.getEmail(), user.getCrypt());
	}
	logs.push(saveInto(getHTAccessPath(), buffer));

	return true;
}

bool Container::installScript() {
	switch (script) {
	case Script::Wordpress:
		return installWordPress();

	case Script::PHP:
		//nothing to do here
		return true;
	case Script::Roundcube:
		return installRoundcube();
	default:
		throw ExceptionV2(F("Script {} not handled", script));
	}
	//TODO case Script::Git:
}

bool Container::installRoundcube() {
	Log logs;
	logs.section = __FUNCTION__;
	OnExit onExit([this, &logs] {
		log.push(logs);
		saveAdvancementInDb();
	});

	auto tarPath = getPath() / "roundcube.tar.gz";
	auto t1      = getPath() / "roundcubemail-1.6.6";

	QStringList steps;
	steps << F16("rm -R {}", getHTMLPath());
	steps << F16("wget -q {} -O {}", conf().path.scripts.roundCube, tarPath);
	//you MUST specifify the target in this case for *REASON*
	steps << F16("tar -xf {} -C {}", tarPath, getPath());
	steps << F16("mv {}/ {}", t1, getHTMLPath());

	steps << F16("chown wwwrun:www {} -R", getHTMLPath());
	//the version we just downloaded has the dependencies included
	//steps << F16("-u wwwrun composer --working-dir={} --no-interaction install", getHTMLPath());
	auto sql = getHTMLPath() / "SQL/mysql.initial.sql";
	steps << F16(F("mariadb {} < {}", domainNoDot, sql));
	for (auto& step : steps) {
		logs.push(sudo(step));
	}

	{

		auto       raw = R"(
<?php
/* Local configuration for Roundcube Webmail */
$config['db_dsnw'] = 'mysql://{{DB_USER}}:{{DB_PASS}}@{{MAIN_IP}}/{{DB_NAME}}';
//looks like the ssl is not working / or hanging, no idea why
$config['imap_host'] = '{{MAIN_IP}}:143';

$config['smtp_host'] = '{{MAIN_IP}}:25';

$config['des_key'] = '{{DES_KEY}}';

$config['product_name'] = '{{DOMAIN}} Webmail';

$config['mime_param_folding'] = 0;
	)"s;
		bj::object json;
		json["DB_USER"] = domainNoDot.toStdString();
		json["DB_PASS"] = dbPassword.toStdString();
		json["DB_NAME"] = domainNoDot.toStdString();
		json["MAIN_IP"] = conf().hostIP;
		json["DES_KEY"] = salt(24);
		json["DOMAIN"]  = domain.toStdString();

		auto conf = mustache(raw, json);
		logs.push(saveInto(getHTMLPath() / "config/config.inc.php", conf));
	}

	return true;
}

//     public function launchContainerInner() {
//         //TODO CHECK IF ALREADY EXISTS
//         if (isDomainDuplicated($this->domain)) {
//             throw new Exception("Domain $this->domain is already registered. Either you delete or you keep the one you have...");
//         }
//         $this->create();bool _quiet = false
//         $this->installBasePackage();
//         $this->folderBinding(); //This requires the user to be REBINDED to already exists (IE php must be already installed)
//         $this->updateHosts();
//         $this->createDatabase();
//         $this->nginxPhpConfig();
//         $this->sslAcme();bool _quiet = false
//         $this->smptConfig();
//         $this->imapConfig();
//         if ($this->script == "Wordpress") {
//             $this->extractWordPress();
//         } else {
//             $this->phpRawEgitClone();
//         }
//         $this->finaltouches();
//         return true;
//     }
// }

// function launchContainerFromPOST(): bool {
//     $allData = json_decode(file_get_contents('php://input'));
//     $domain = db()->escape($allData->domain);
//     $script = db()->escape($allData->script);
//     $language = db()->escape($allData->language);
//     $launcher = new Launcher($domain, $script, $language);

//     $launcher->repolink = db()->escape($allData->repolink);
//     $launcher->demodomain = db()->escape($allData->demodomain);

//     $launcher->launchContainerInner();
//     return true;
// }

//Not used anymore
// function launchContainerFromDB(int $id) : bool {
//     $allData = "SELECT * FROM diter.containers WHERE id = $id";
//     $res = db()->query($allData);

//     $domain = db()->escape($res->domain);
//     $script = db()->escape($res->script);
//     $language = db()->escape($res->language);
//     $launcher = new Launcher($domain, $script, $language);

//     $launcher->repolink = db()->escape($res->repolink);
//     $launcher->demodomain = db()->escape($res->demodomain);

//     $launcher->launchContainerInner();
//     return true;
// }

//     public function writeLog() {
//         file_put_contents($this->logFile, print_r($this->log, true));
//     }

//     public function logState() {
//         $this->writeLog();
//         Cache::insertOrUpdate("{$this->domain}_install.log", serialize($this->log), 3600);
//     }

//NON ANCORA USATO
//     public function phpRawEgitClone() {
//         $this->log[] = "Entering " . __FUNCTION__ . "\n";

//         if ($this->script == "Gitclone") {

//             $gitComman = "sudo git clone" . $this->repolink . "/srv/www/$this->domain/";
//             nonRetardedExec($this->log, "sudo " . $gitCommand);
//         } else {
//             nonRetardedExec($this->log, "sudo touch /srv/www/$this->domain/index.php");
//         }
//         $this->logState();
//     }

bool Container::NginxOpt::gotForcedHTTPS() const {
	return ssl && forcedHTTPS;
}

void Container::NginxOpt::setForcedHTTPS(bool newForcedHTTPS) {
	forcedHTTPS = newForcedHTTPS;
}
