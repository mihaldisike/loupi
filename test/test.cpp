#include "test.h"
#include "class/datakart.h"
#include "config.h"
#include "mail.h"
#include "rbk/minMysql/min_mysql.h"
#include "test/container.h"
#include "user.h"

extern DB* mainDB;

void deleteAuditTrail() {
	auto sql = "TRUNCATE TABLE userAuditTrail";
	mainDB->query(sql);
}

void Test() {
	setConf().devel.testMODE = true;

	deleteAuditTrail();
	dk().user = std::make_shared<DiterUser>();
	dk().user->setIP("127.0.0.1");
	dk().user->setUA("test UA");

	//userTest();
	//containerTest();
	
	mailTest();
	
	exit(1);
}
