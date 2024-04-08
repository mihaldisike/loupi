#ifndef HOME_ROY_PUBLIC_DITER_CLASS_DOMAIN_H
#define HOME_ROY_PUBLIC_DITER_CLASS_DOMAIN_H

#include "class/ErrorCode.h"
#include "class/Script.h"
#include "class/sslpath.h"
#include "enums.h"
#include "rbk/log/log.h"
#include "rbk/mapExtensor/mapV2.h"
#include "rbk/misc/intTypes.h"
#include "rbk/string/stringoso.h"
#include <QString>
#include <filesystem>

namespace bj = boost::json;

class sqlRow;
struct lxc_container;

class Container {
      public:
	static Container fromId(u64 id);
	static Container fromDomain(const QStringAdt& domain);

	enum class Status : u8 {
		NA       = 0,
		creating = 2,
		paused   = 3,
		running  = 4,
		error    = 5
	} status = Status::NA;

	Container() = default;
	Container(u64 id);

	u64  id        = 0;
	bool doNotShow = -1;

	//Certain script allow to choose the installation language, like wordpress
	Language language = Language::NA;

	//In case we are going to install a GIT repo, this will just perform the initial clone operation
	//This will probably only work on a small number of specific repo... but ok for now
	QString repolink;

	Script script = Script::NA;

	//automatically generated will be used for the newly created database
	QString dbPassword;

	QString lxcFingerPrint;

	Log log;

	//we will write NOT only in the db, but also on disk this operation
	std::filesystem::path logfile;

	QString ip;

	QString suseVersion;

	//which version of Php will be installed / is currently running
	QString phpv;

	ErrorCode createFull();

	ErrorCode createF1();
	ErrorCode createF2();

	void setDomain(const StringAdt& old);

	[[nodiscard]] ErrorCode insertDB();
	bool                    updateInDbF2() const;
	void                    saveAdvancementInDb();

	bool preCreationCheck();
	void initThings4Creation();

	ErrorCode remove();
	void      dropDatabase();

	std::filesystem::path getPath() const;
	std::filesystem::path getHTMLPath() const;
	std::filesystem::path getHTAccessPath() const;

	struct NginxOpt {
		[[nodiscard]] bool gotForcedHTTPS() const;
		bool               ssl = true;
		//if 3 W are good 4 are even better no ?
		bool wwww  = false;
		bool plain = false;
		//this will enable another .conf file to be generated to run the service domain on another port and another root folder
		bool serviceDomain = false;

	      public:
		void setForcedHTTPS(bool newForcedHTTPS);

	      private:
		//of course this requires that ssl is true too, and a valid certificate got generated

		bool forcedHTTPS = true;
	};

	bool nginxConfig(bool ssl = false);

	bool nginxConfigInner(const QString& site2listen, const NginxOpt& opt);

	bool lxcInit();
	bool installBasePackage();
	bool removeUNRepos();
	bool createDatabase();

	bool PhpFPMConfig();
	bool smptConfig();
	bool smptFull();
	bool imapConfig();
	bool writeConnectionParameterInsideContainer();
	bool installWordPress();
	bool phpRawEgitClone();
	bool folderBinding();
	bool sslAcmeOuter();
	bool sslAcmeInner(const QString& site2listen, bool www, bool plain_);
	bool adminerSetup();
	bool filesGallerySetup();
	bool finaltouches();
	bool launchContainerInner();
	bool updateHosts();
	bool confirmationPing();
	bool writeHTAccess();
	bool installScript();
	bool installRoundcube();

	QString getIp() const;

	QString getDomain() const;

	//This is a temporary hack, this is a temporary domain needed to be used until the project is ready to be deployed
	QString demodomain;
	QString dbPrefix;
	bool    isDemodomain = false;
	bool    withWWW      = true;
	bool    plain        = true;

	QString getDomainNoDot() const;

	bj::object getProgress() const;

	void toogleDemo(std::string_view mode);
	bool removeDemo();

	std::string getCacheName();

	static mapV2<u64, Container> getAllDomain();

      private:
	lxc_container* container = nullptr;

	std::string cacheName;

	void fromRow(const sqlRow& row);
	//this is the primary domain associated with this container, later will be replaced by a more dynamic system
	QString domain;
	//The internal name, with no DOT in the name, needed to be used for LXC for example
	QString domainNoDot;
};

#endif // HOME_ROY_PUBLIC_DITER_CLASS_DOMAIN_H
