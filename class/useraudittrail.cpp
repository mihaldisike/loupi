#include "useraudittrail.h"
#include "class/datakart.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"

extern DB* mainDB;

void userAuditTrail(u64 userId, const std::string& ip, const std::string& ua,
                    const std::string& action, ErrorCode error) {
	SqlComposer c(mainDB);
	c.setTable("userAuditTrail");
	c.push("userId", userId);
	c.push("ts", QDateTime::currentSecsSinceEpoch());
	c.push("ip", ip);
	c.push("ua", ua);
	c.push("action", action);
	c.push("error", error);
	mainDB->query(c.composeInsert());
}

void userAuditTrail(u64 userId, const StringAdt& action, ErrorCode error) {
	userAuditTrail(userId, dk().user->getIP(), dk().user->getUA(), action, error);
}

void userAuditTrail(const StringAdt& action, ErrorCode error) {
	userAuditTrail(dk().user->getId(), dk().user->getIP(), dk().user->getUA(), action, error);
}
