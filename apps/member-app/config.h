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
};

struct Devel {
	uint                sqlCache      = 0;
	bool                cacheBusterOn = false;
	bool                logStackTrace = false;
	bool                testMODE      = false;
	std::optional<bool> deleteByEmail = false;

	//This is for the auto login
	std::optional<std::pair<QString, QString>> develUser;

	//else it will write each time you use curl or something else who does not use the cookie when you have the develUser mode on
	bool noAuditTrailOnLogin = false;

	// Development only: let sign-ups from loopback/private networks skip the country check.
	bool allowLocalSignup = false;

};

struct Path {
	std::filesystem::path log;
	std::filesystem::path main;
	std::filesystem::path script;
	//template is a registered word
	std::filesystem::path templates;
	std::filesystem::path temp;

	Path();
	void createFolder();
};

struct SMTP {
	std::string server;
	std::string user;
	std::string password;
};

struct PaddleConf {
	// Client-side token from Paddle > Developer tools > Authentication.
	std::string clientToken;
	// "sandbox" or "production"
	std::string environment = "sandbox";
	// Products from Paddle > Catalog. Prices are built per order (member-chosen amount).
	std::string membershipProductId;
	std::string seatProductId;
	// Server key from Paddle > Developer tools > Authentication. Never sent to the browser.
	std::string apiKey;
	// Verifies the Paddle-Signature header on the webhook.
	std::string webhookSecret;
};

class Config {
      public:
	static Config newConfig();
	static void   dumpExample();
	DBConf        dbConf;

	SMTP        smtp;
	Path        path;
	std::string mainAdmin;

	// Compatibility     compatibility;
	NanoSpammerConfig spamConf;
	DBMaintainance    dbMaintainance;
	Http              http;
	Devel             devel;
	//This is the pepper used in the password, and Qr Code maybe we should rehash it and not use the plain one provided in the config...
	//DO NOT USE FOR ANYTHING ELSE!!!!
	//Changing it will invalidate ANYTHIN related to users login / qr code / 2FA!!!!
	std::string pp;

	//This is the cryptKey, to be used whenever we need to send data to the client
	// we can even change it as encrypted data sent around is not supposed to last long ?
	std::string cryptKey;

	std::string stripeKey;
	PaddleConf  paddle;
	// Org app the member panel links to.
	std::string orgAppUrl;

	u32 userSessionTTL = 3600 * 24 * 31; //31 days

	Config();
};

const Config& conf();
Config&       setConf();
void          initConfig(const QString& configFile);
#endif // HOME_ROY_PUBLIC_DITER_CONFIG_H
