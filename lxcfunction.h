#ifndef HOME_ROY_PUBLIC_DITER_LXCFUNCTION_H
#define HOME_ROY_PUBLIC_DITER_LXCFUNCTION_H

#include "class/diteruser.h"
#include "rbk/log/log.h"
#include "rbk/misc/executor.h"
#include "rbk/string/stringoso.h"
#include <qcontainerfwd.h>

class CurlCallResult;

struct IPResult {
	QString ip;
	Log     log;
};

IPResult getContainerIp(const QString& name, float waitSecond = 0);

Log lxcPushData(const QByteAdt& data, const QStringAdt container, const QStringAdt& dest);
Log lxcPush(const std::filesystem::path& file, const QStringAdt container, const QStringAdt& dest);
Log lxcContainerExec(const QString& container, const QString& command, ExecuteOpt opt = {});

enum class LXCStatus {
	OperationCreated = 100,
	Started          = 101,
	Stopped          = 102,
	Running          = 103,
	Canceling        = 104,
	Pending          = 105,
	Starting         = 106,
	Stopping         = 107,
	Aborting         = 108,
	Freezing         = 109,
	Frozen           = 110,
	Thawed           = 111,
	Error            = 112,
	Success          = 200,
	Failure          = 400,
	Canceled         = 401,
	//DITER CUSTOM Error
	Timeout = 1000,
	//in case we no longer find the opertion
	Missing = 1001,

};

struct LXCOperation {
	Log       log;
	LXCStatus status;
};

struct LXCState {

	LXCStatus status_code;
	i64       disk_usage;
	i64       disk_total;
	i64       memory_usage;
	i64       memory_usage_peak;
	i64       memory_total;
	i64       swap_usage;
	i64       swap_usage_peak;
	i64       network;
	i64       pid;
	i64       processes;
	i64       cpu_usage;
	LXCState(std::string_view json);
};

LXCState getState(const StringAdt& containerName);
/**
 * @brief wait4State
 * @param containerName
 * @param targetState
 * @param timeout in second
 * @return
 */
LXCState wait4State(const StringAdt& containerName, LXCStatus targetState, float timeout);

namespace LXC {
//LXCStatus    download(const StringAdt& templateName);
LXCOperation create(const StringAdt& containerName, const StringAdt& templateName, float timeout = 5);
//LXCStatus    start(const StringAdt& containerName);
//LXCStatus    stop(const StringAdt& containerName);
//LXCStatus    waitOperation(const StringAdt& operation, LXCStatus targetState, float timeout = 5);

std::string getOperation(const CurlCallResult& result);
} // namespace LXC

bool isValidIP(const QString& ip);

#endif // HOME_ROY_PUBLIC_DITER_LXCFUNCTION_H
