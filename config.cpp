#include "config.h"
#include "misc/describe.h"

#include "rbk/BoostJson/extra.h"
#include "rbk/BoostJson/intrusivedebug.h"
#include "rbk/caching/apcu2.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/filesystem/folder.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include <fmt/color.h>

#include "rbk/minMysql/runnable.h"
#include "rbk/misc/executor.h"
#include <QSslSocket>
#include <sys/stat.h>

extern Runnable runnable;

static Config config = Config::newConfig();
DB            mainDBVal;
DB*           mainDB = &mainDBVal;

namespace bj = boost::json;

extern bool Execute_printOnError;
extern bool Execute_logStackTrace;

const Config& conf() {
	return config;
}

void initializationCheck() {
	if (!QSslSocket::supportsSsl()) {
		auto version = QSslSocket::sslLibraryVersionString();
		throw ExceptionV2("invalid openSSL version detected:>>" + version + "<<\nAre you sure you have installed libopenssl-3-devel and related library?");
	}
}

Config Config::newConfig() {
	return {};
}

void Config::dumpExample() {

	//Pre populate the vector so we have a reference JSON (else they are empty!)

	echo("\n\n****************\n\n");

	auto ref = bj::value_from(config);
	echo(pretty_print(ref));
}

void initConfig(const QString& configFile) {
	qInfo() << "Using config from : " << configFile;
	std::srand((uint)std::time(nullptr));

	APCU::diskSaveTime = 5;

	auto json = parseJson(fileGetContents2(configFile, false).content, true);

	auto t2 = bj::try_value_to<Config>(json.json);

	if (t2.has_error()) {
		fmt::print("{} in {} \n{}\n{}", t2.error().message(), PushMe::compose(), PushMe::message, t2.error().location().to_string());
		fmt::print(fmt::emphasis::bold | fg(fmt::color::red),
		           R"(Are you 100% SURE you runned diter --printConfig to have a current up to date reference json ?
	Or you are copy pasting blindly some old stuff and hoping for it to work ?)");
		exit(1);
	}
	config = t2.value();
	/****/
	//TODO should be an email
	if (config.mainAdmin.empty()) {
		qCritical() << "main admin REQUIRES a valid value, is empty";
	}

	mainDB->setConf(config.dbConf);
	runnable.setConf(mainDB);

	if (config.devel.useLocalOverride.value_or(false)) {
		config.devel.httpPort = 81;
	}

	//certain parameter are set in RBK as global because... cry
	Execute_logStackTrace = config.devel.logStackTrace;
	Execute_printOnError = config.devel.testMODE = true;

	initializationCheck();
}

Config::Config() {
	//some common default values
	config.http.address            = "127.0.0.1";
	config.http.staticFileCacheTTL = 3600;
	config.http.staticFile         = "static";
	config.http.port               = 8082;
	config.http.worker             = 10;
	config.http.basePath           = F("http://{}:{}/", config.http.address, config.http.port);
	config.pp                      = "7Vmyp9voD09BIkEx";

	config.dbConf.defaultDB = "diter";

	config.path.createFolder();
}

Config& setConf() {
	return config;
}

Path::Path() {
	main = GetCurExecutablePath();

	log    = main / "log";
	script = main / "script";
	//this is the only one in plural as template is a reserved word
	templates = main / "template";
	temp      = main / "temp";

	htacces = "/srv/access";

	acmeShPath   = "/home/diter/.acme.sh/acme.sh";
	acmeCertPath = "/home/diter/.acme.sh";
}

void Path::createFolder() {

	auto l = sudo("mkdir -p /srv/access");
	l.used = true;

	RBK::mkdir(log);
	RBK::mkdir(script);
	RBK::mkdir(templates);
	RBK::mkdir(temp);
}

WPs::WPs() {
	en = "https://wordpress.org/latest.tar.gz";
	it = "https://it.wordpress.org/latest-it_IT.tar.gz";
}

std::string_view WPs::get(Language lang) const {
	switch (lang) {
	case Language::English:
		return en;

	case Language::Italian:
		return it;

	default:
		throw ExceptionV2(F("Language not set or invalid : ", lang));
	}
}
