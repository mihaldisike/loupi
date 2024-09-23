#ifndef HOME_ROY_PUBLIC_DITER_CLASS_USERAUDITTRAIL_H
#define HOME_ROY_PUBLIC_DITER_CLASS_USERAUDITTRAIL_H

#include "class/ErrorCode.h"
#include "rbk/misc/intTypes.h"
#include "rbk/string/stringoso.h"
#include <QString>

void userAuditTrail(u64 userId, const std::string& ip, const std::string& ua, const std::string& action, ErrorCode error);
void userAuditTrail(u64 userId, const StringAdt& action, ErrorCode error);
void userAuditTrail(const StringAdt& action, ErrorCode error);
#endif // HOME_ROY_PUBLIC_DITER_CLASS_USERAUDITTRAIL_H
