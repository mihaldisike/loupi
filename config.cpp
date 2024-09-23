//This must be on the first line1
#include "rbk/BoostJson/intrusivedebug.h"

#include "config.h"
#include "misc/describe.h"

#include "rbk/BoostJson/extra.h"
#include "rbk/caching/apcu2.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/filesystem/folder.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include <fmt/color.h>

#include "rbk/minMysql/runnable.h"
#include <sys/stat.h>

extern Runnable runnable;

static Config config = Config::newConfig();
DB            mainDBVal;
DB*           mainDB = &mainDBVal;
DB            dbGeonamesVal;
DB*           dbGeonames = &dbGeonamesVal;

namespace bj = boost::json;

const Config& conf() {
	return config;
}

void initializationCheck() {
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
		fmt::print("\n{}\n", BJIntrusive::composeMessage(&json.json, bj::value_from(config)));

		fmt::print(fmt::emphasis::bold | fg(fmt::color::red),
		           R"(
Are you 100% SURE you runned diter --printConfig to have a current up to date reference json ?
Or you are copy pasting blindly some old stuff and hoping for it to work ?
)");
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
	dbGeonames->setConf(config.dbGeonamesConf);

	initializationCheck();
}

Config::Config() {

	//some common default values
	config.http.address            = "127.0.0.1";
	config.http.staticFileCacheTTL = 3600;
	config.http.staticFile         = "static";
	config.http.port               = 8082;
	config.http.worker             = 1;
	config.http.basePath           = F("http://{}:{}/", config.http.address, config.http.port);
	config.pp                      = "";
	// auto key = "sk_test_your_secret_key";

	config.smtp.server      = "smtp://server.com:587";
	config.dbConf.defaultDB = "ttheKClub";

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
}

void Path::createFolder() {
	RBK::mkdir(log);
	RBK::mkdir(log / "stripe");
	RBK::mkdir(script);
	RBK::mkdir(templates);
	RBK::mkdir(temp);
}
