#include "config.h"
#include "function.h"
#include "rbk/QStacker/qstacker.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/misc/QDebugHandler.h"
#include "class/countryrequest.h"
#include "rbk/thread/threadvector.h"
#include "router.h"
#include "test/test.h"
#include <QCoreApplication>
#include <rbk/misc/QCommandLineParserV2.h>
#include "rbk/caching/apcu2.h"
#include "class/stripe.h"
#include <QLockFile>

const QCoreApplication* applicationP = nullptr;

//extern DB* mainDB;

void startupfun (void) __attribute__ ((constructor));

void startupfun (void)
{   APCU::disableAPCU = false;    }

int main(int argc, char* argv[]) {
	preInit();
	StackerMinLevel = "/../";

	//use for the Qt machinery to signal the application is beeing closed
	QCoreApplication application(argc, argv);
	applicationP = &application;

	QCoreApplication::setApplicationName("Loupi Club");
	QCoreApplication::setApplicationVersion("0.1");

	QCommandLineParserV2 parser;
	parser.setApplicationDescription("the Loupi Club");
	parser.addHelpOption();
	parser.addVersionOption();
	parser.addOption({"ListenOn", "set to enable HTTP handler"});
	parser.addOption({"configFile", "which config file to use", "config.json", "config.json"});
	parser.addOption({"test", "run currently configured test"});
	parser.addOption({"printConfig", "print a reference json for the config and exit"});

	parser.process(application);

	if (parser.isSet("printConfig")) {
		Config::dumpExample();
		exit(1);
	}

	initConfig(parser.value("configFile"));
	commonInitialization(&conf().spamConf);

	checkDbSchema();
	veryifyDBState();

	//there are no valid reason to not listen to lxd websocket event stream, which is trash but at least we have a log
	ThreadVector tv;

	tv.emplace_back(std::thread(maintainance));
	tv.emplace_back(std::thread(stripeSubscriptionCheck));
	// Daily: delete country request documents past their retention period.
	tv.emplace_back(std::thread([] {
		while (true) {
			try {
				CountryRequest::cleanup();
			} catch (...) {
			}
			sleep(86400);
		}
	}));

	if (parser.isSet("test")) {
		Test();
	}

	auto processLock = checkFileLock("loupiClub.lock");
	(void)processLock;
	checkInitialSetup();
	if (parser.isSet("ListenOn")) {
		tv.emplace_back(std::thread(listeningLoop));
	}

	QCoreApplication::exec();
	tv.wait();
}
