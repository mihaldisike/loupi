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

	auto json = parseJson(fileGetContents2(configFile, false).content.toStdString(), true);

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
	// cryptKey seals email links (libsodium secretbox, 32 bytes): 64 hex characters in
	// config.json, e.g. from `openssl rand -hex 32`. Without it links could be forged.
	if (auto key = QByteArray::fromHex(QByteArray::fromStdString(config.cryptKey)); config.cryptKey.size() != 64 || key.size() != 32) {
		qCritical() << "cryptKey must be 64 hex characters (openssl rand -hex 32)";
		exit(1);
	} else {
		config.cryptKey = key.toStdString();
	}
	/****/
	//TODO should be an email
	if (config.mainAdmin.empty()) {
		qCritical() << "main admin REQUIRES a valid value, is empty";
	}

	mainDB->setConf(config.dbConf);
	runnable.setConf(mainDB);

	initializationCheck();
}

Config::Config() {
	// Defaults; config.json overrides them. (Sets this object, not the static
	// `config`, which is still being built while this runs.)
	http.address            = "127.0.0.1";
	http.staticFileCacheTTL = 3600;
	http.staticFile         = "static";
	http.port               = 8082;
	http.worker             = 1;
	http.basePath           = F("http://{}:{}/", http.address, http.port);
	pp                      = "";

	smtp.server      = "smtp://server.com:587";
	dbConf.defaultDB = "loupi";

	path.createFolder();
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
	RBK::mkdir(log / "paddle");
	RBK::mkdir(script);
	RBK::mkdir(templates);
	RBK::mkdir(temp);
}
