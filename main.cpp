#include "config.h"
#include "function.h"
#include "rbk/QStacker/qstacker.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/misc/QDebugHandler.h"
#include "rbk/thread/threadvector.h"
#include "router.h"
#include "test/test.h"
#include <QCoreApplication>
#include <rbk/misc/QCommandLineParserV2.h>
#include "class/container.h"
#include "class/eventlistener.h"
#include "lxcfunction.h"

const QCoreApplication* applicationP = nullptr;

//extern DB* mainDB;

int main(int argc, char* argv[]) {
	preInit();
	StackerMinLevel = "/diter/";

	//use for the Qt machinery to signal the application is beeing closed
	QCoreApplication application(argc, argv);
	applicationP = &application;

    QCoreApplication::setApplicationName("DiTeR");
	QCoreApplication::setApplicationVersion("0.1");

	QCommandLineParserV2 parser;
	parser.setApplicationDescription("DiTeR");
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

	/**/
	//SslPath sslPath("noWWW.hosthis.work");
	//sslPath.checkSAN(sslPath.fullchain, false, true);
	//exit(1);

	/**/

	checkDbSchema();
	veryifyDBState();

	//there are no valid reason to not listen to lxd websocket event stream, which is trash but at least we have a log
	ThreadVector tv;

	if (conf().devel.useWebsocket) {
		tv.emplace_back(std::thread(LXD_WS_Listener::handler));
	}

	tv.emplace_back(std::thread(maintainance));

	if (parser.isSet("test")) {
		Test();
	}

	checkFileLock("diter.lock");
	checkInitialSetup();
	if (parser.isSet("ListenOn")) {
		tv.emplace_back(std::thread(listeningLoop));
	}

	QCoreApplication::exec();
	tv.wait();
}
