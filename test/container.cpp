#include "container.h"
#include "class/container.h"
#include "class/datakart.h"
#include "class/diteruser.h"
#include "class/useraudittrail.h"
#include "lxcfunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "test/user.h"

extern DB* mainDB;

void clearDBFromContainer() {
	for (auto& containerId : dk().user->getAllowedContainers()) {
		auto c = Container::fromId(containerId);
		c.remove();
		c.log.used = true;
	}
	//TODO also delete in LXC and in the filesystem
	auto sql = "TRUNCATE TABLE containers";
	mainDB->query(sql);

	mainDB->query("TRUNCATE TABLE user_has_container");
}

void associateContainerOK() {

	DiterUser user;
	user.fromEmail("geppetto");

	auto container = Container::fromDomain("geppetto.com");

	//associate a container to a user
	if (dk().user->associateContainer(container.id, user) != ErrorCode::ok) {
		qCritical() << "container association failed";
	}
}

//TODO add the test to dissociate container

void associateContainerFail() {
	DiterUser user;
	user.fromEmail("geppetto");

	auto container = Container::fromDomain("geppetto.com");

	//associate a container to a user
	if (dk().user->associateContainer(container.id, user) != ErrorCode::privilegeError) {
		qCritical() << "container association should not be possible for this user";
	}
}

ErrorCode createContainer() {
	//create a container
	Container container;

	//container.setDomain("test1.felics.club");
	//container.demodomain = "demo.test1.felics.club";

	container.setDomain("test1.hosthis.work");
	container.demodomain = "demo.hosthis.work";

	container.script   = Script::Wordpress;
	container.language = Language::English;

	if (auto reason = container.createFull(); reason != ErrorCode::ok) {
		qCritical().noquote() << "container creation failed" << asString(reason) << container.log.serialize(QString());
		return ErrorCode::invalidState;
	} else {
		return ErrorCode::ok;
	}

	container.initThings4Creation();

	// container.insertDB();
	// userAuditTrail(dk().user->getId(), F("container for {} db registered", container.getDomain()), ErrorCode::ok);

	// if (!container.lxcInit()) {
	// 	//handle failed initialization
	// 	return ErrorCode::invalidState;
	// }

	//container.ip = getContainerIp(container.getDomainNoDot(), 4.0);
	// container.updateIpInDb();

	// if (!container.folderBinding()) {
	// 	return ErrorCode::invalidState;
	// }

	// if (!container.removeUNRepos()) {
	// 	return ErrorCode::invalidState;
	// }
	// container.dropDatabase();
	// if (!container.createDatabase()) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.installBasePackage()) {
	// 	return ErrorCode::invalidState;
	// }

	// if (!container.nginxConfig(true)) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.PhpFPMConfig()) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.sslAcmeOuter()) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.imapConfig()) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.smptConfig()) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.writeConnectionParameterInsideContainer()) {
	// 	return ErrorCode::invalidState;
	// }
	// if (!container.extractWordPress()) {
	// 	return ErrorCode::invalidState;
	// }
	//container.adminerSetup();

	container.filesGallerySetup();
	// if (!container.finaltouches()) {
	// 	return ErrorCode::invalidState;
	// }

	container.saveAdvancementInDb();

	return ErrorCode::ok;

	// if (auto reason = container.create(); reason != ErrorCode::ok) {
	// 	qCritical().noquote() << "container creation failed" << asString(reason) << container.log.serialize();
	// }
	/**/
}

void containerTest() {
	//clearDBFromUser();

	createUser();
	registerAdminSession();

	clearDBFromContainer();

	createContainer();
	//associateContainerOK();

	//registerUserSession();
	//associateContainerFail();
}

ErrorCode createContainerDBOnly() {
	Container container;
	container.setDomain("geppetto.com");
	if (container.preCreationCheck()) {
		return ErrorCode::invalidState;
	}
	auto err = container.insertDB();
	return err;
}
