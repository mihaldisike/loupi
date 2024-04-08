#ifndef HOME_ROY_PUBLIC_DITER_CONFIG_H
#define HOME_ROY_PUBLIC_DITER_CONFIG_H

#include "enums.h"
#include "rbk/HTTP/beastConfig.h"
#include "rbk/minMysql/DBConf.h"
#include "rbk/misc/QDebugConfig.h"
#include "rbk/misc/intTypes.h"
#include <QString>
#include <filesystem>

struct DBMaintainance {
	bool checkCongruency = true;
	bool refreshDBSchema = false;
};

struct Http : public BeastConf {
	//This is the url used to access the webpanel
	std::string basePath;
	//sme port as Cpanel for the handler that points to the main folder and not the html one
	bool serviceSite = true;
};

struct Devel {
	uint sqlCache      = 0;
	bool logStackTrace = false;
	bool testMODE      = false;
	bool updateHosts   = false;

	//Disable the forced https redirect
	bool forceSslOn = true;

	//this will mount the host /var/cache/zypp/packages into the container, so will think packet are already cached / will cache the new one!
	//Of course YOU CAN NOT MIX different distro version!!!
	bool useSystemCachedRepo = false;

	//This is for the auto login
	std::optional<std::pair<QString, QString>> develUser;

	//else it will write each time you use curl or something else who does not use the cookie when you have the develUser mode on
	bool noAuditTrailOnLogin = false;

	bool useWebsocket = true;

	//certain option makes no sense to even be in the config file, as no one will play with them
	std::optional<bool> useLocalOverride;

	//used in local for port forwarding so to make local site public accessible expecially for acme
	uint httpPort = 80;
};

// struct Compatibility {
// };

struct WPs {
	std::string en;
	std::string it;
	WPs();
	std::string_view get(Language lang) const;
};

struct ScritpDownloadPath {
	std::string roundCube = "https://github.com/roundcube/roundcubemail/releases/download/1.6.6/roundcubemail-1.6.6-complete.tar.gz";
};

struct Path {
	std::filesystem::path log;
	std::filesystem::path main;
	std::filesystem::path script;
	//template is a registered word
	std::filesystem::path templates;
	std::filesystem::path temp;

	std::filesystem::path acmeShPath;
	std::filesystem::path acmeCertPath;

	std::filesystem::path htacces;

	WPs                wordpress;
	ScritpDownloadPath scripts;
	Path();
	void createFolder();
};

class Config {
      public:
	static Config newConfig();
	static void   dumpExample();
	DBConf        dbConf;

	Path        path;
	std::string mainAdmin;

	// Compatibility     compatibility;
	NanoSpammerConfig spamConf;
	DBMaintainance    dbMaintainance;
	Http              http;
	Devel             devel;
	//This is the pepper used in the password, maybe we should rehash it and not use the plain one provided in the config...
	std::string pp;
	u32         userSessionTTL = 3600 * 24 * 31; //31 days

	//this is hardcoded during the initial system setup
	std::string myhostname;
	std::string hostIP = "10.0.0.1";
	std::string webMailPath;

	Config();
};

const Config& conf();
Config&       setConf();
void          initConfig(const QString& configFile);
#endif // HOME_ROY_PUBLIC_DITER_CONFIG_H
