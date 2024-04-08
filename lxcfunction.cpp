#include "lxcfunction.h"
#include "class/container.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/log/log.h"
#include "rbk/minCurl/mincurl.h"
#include "rbk/misc/executor.h"
#include <QHostAddress>
#include <QString>

namespace bj = boost::json;
using namespace std;

bool isValidIP(const QString& ip) {
	QHostAddress address;
	address.setAddress(ip);
	return address.protocol() == QAbstractSocket::IPv4Protocol;
}

//We could fetch from outside, but we have no idea if is ready yet the ip or not...
//This is just easier to do it this way
//TODO consider to use a more robust way to fetch the ip
IPResult getContainerIp(const QString& name, float waitSecond) {
	IPResult res;
	res.log.section = __FUNCTION__;
	//no idea why in this specific case the auto check for non used log is not working, just forcing...
	res.log.used = true;

	if (waitSecond > 0) {
		QElapsedTimer timer;
		timer.start();

		while ((timer.elapsed() / 1000) < (uint)waitSecond) {
			res = getContainerIp(name);
			if (!res.ip.isEmpty()) {
				return res;
			}
			usleep(100000); //0.1 second
		}
		res.log.stdErr = "impossible to fetch a valid ip";
		return res;
	}

	auto log = sudo(F16("lxc exec {} -- hostname -I", name), ExecuteOpt::retarded());
	res.log.push(log);
	if (log.stdErr.contains("Instance is not running")) {
		return res;
	}

	auto ip = log.stdOut;
	//echo("Ip: {}\n", ip);
	//take the first of the list (this will also remove the \n in case of a single IP)
	auto list = ip.split(' ');
	log.used  = true;
	if (list.isEmpty()) {
		return res;
	}
	if (isValidIP(list[0])) {
		res.ip = list[0];
	}
	//TODO check if the ip is valid and handle error
	return res;
}

Log lxcPushData(const QByteAdt& data, const QStringAdt container, const QStringAdt& dest) {
	Log log;
	log.section = __FUNCTION__;

	auto temp = getTempFile();
	filePutContents(data, temp, true);

	log.push(lxcPush(temp, container, dest));
	return log;
}

Log lxcPush(const std::filesystem::__cxx11::path& file, const QStringAdt container, const QStringAdt& dest) {
	Log log;
	log.section = __FUNCTION__;

	log.push(sudo(F16("lxc file push {} {}{}", file, container, dest)));
	return log;
}

Log lxcContainerExec(const QString& container, const QString& command, ExecuteOpt opt) {
	//The -- are used to clearly separate the options meant for lxc exec itself
	//from the command intended to be run inside the container
	//ensuring that the latter is interpreted correctly.
	return sudo(F16("lxc exec {} -- {}", container, command), opt);
}

LXCState::LXCState(std::string_view json) {
	try {
		auto doc = bj::parse(json).as_object();
		if (doc["type"].as_string() == "error") {
			status_code = LXCStatus::Missing;
			return;
		}
		auto& meta  = doc["metadata"];
		status_code = LXCStatus(meta.at("status_code").as_int64());
		// disk_usage        = meta.at_pointer("/disk/root/usage").as_int64();
		// disk_total        = meta.at_pointer("/disk/root/total").as_int64();
		// memory_usage      = meta.at_pointer("/memory/usage").as_int64();
		// memory_usage_peak = meta.at_pointer("/memory/usage_peak").as_int64();
		// memory_total      = meta.at_pointer("/memory/total").as_int64();
		// swap_usage        = meta.at_pointer("/memory/swap_usage").as_int64();
		// swap_usage_peak   = meta.at_pointer("/memory/swap_usage_peak").as_int64();
		// pid               = meta.at_pointer("/pid").as_int64();
		// processes         = meta.at_pointer("/processes").as_int64();
		// cpu_usage         = meta.at_pointer("/cpu/usage").as_int64();
	} catch (...) {
		//decoding error imply that the container does not exists mostly
		status_code = LXCStatus::Missing;
	}

	//{"type":"error","status":"","status_code":0,"operation":"","error_code":404,"error":"Instance not found","metadata":null}
}

//we have to keep to use the stupid ws api becuse the cli is even more stupid and do not have a way to have the json for this
LXCState getState(const StringAdt& containerName) {
	CurlKeeper curl;
	//TODO we are already using socat on port 8444, so we can skip this as requires the user to be in lxd group
	curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, "/var/lib/lxd/unix.socket");
	auto res = urlGetContent2(F("http://localhost/1.0/instances/{}/state", containerName), false, curl);
	if (!res.ok) {
		throw ExceptionV2("impossible to connect / fetch to LXD! maybe is not running ?");
	}
	return LXCState(res.result.toStdString());
}

LXCState wait4State(const StringAdt& containerName, LXCStatus targetState, float timeout) {
	for (int i = 0;; i++) {
		auto state = getState(containerName);
		if (state.status_code == targetState) {
			return state;
		}
		usleep(100000);
		if (i > timeout * 10.0) {
			state.status_code = LXCStatus::Timeout;
			return state;
		}
	}
}

namespace LXC {

LXCOperation create(const StringAdt& containerName, const StringAdt& templateName, float timeout) {
	ExecuteOpt opt;
	opt.maxTimeInS = timeout;
	LXCOperation op;
	//countrary to what guides suggest, do not FORCE to read from the remote repository using images: just do not nothing
	op.log.push(sudo(F16("lxc launch {} {}", templateName, containerName), opt));
	op.status = getState(containerName).status_code;
	return op;
}

//Old one using the orrible websocket api
// LXCOperation create(const StringAdt& containerName, const StringAdt& templateName, float timeout) {
// 	LXCOperation op;
// 	auto&        log = op.log;
// 	log.section      = "LXC::create";

// 	std::string url;
// 	std::string post;
// 	std::string operation;

// 	CurlCallResult res;
// 	{
// 		CurlKeeper curl;
// 		curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, "/var/lib/lxd/unix.socket");

// 		bj::object json;
// 		json["name"]   = containerName;
// 		json["source"] = {{"type", "image"}, {"fingerprint", templateName}};

// 		url  = "http://localhost/1.0/containers";
// 		post = bj::serialize(json);
// 		res  = urlPostContent(url, post, false, curl);
// 	}
// 	//TODO check if there are creation error looking at the realtime stream, somehow

// 	operation = getOperation(res);
// 	//many times we ask for the operation status before LXC starts to work on it,
// 	// in theory theory we should read the Websocket stream, but this is perfectly fine for now
// 	sleep(1);
// 	op.status = waitOperation(operation, LXCStatus::Success, timeout);
// 	log.setEnd();

// 	auto msg = F8("Url: {}\nPost:{}\nOperation:{}", url, post, operation);
// 	if (op.status == LXCStatus::Success) {
// 		log.stdOut = msg;
// 	} else {
// 		log.stdErr = msg;
// 	}

// 	return op;
// }

//old one with the websocket nonsense
// LXCStatus start(const StringAdt& containerName) {
// 	CurlKeeper curl;
// 	curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, "/var/lib/lxd/unix.socket");

// 	bj::object json;
// 	json["action"]  = "start";
// 	json["timeout"] = 5;
// 	json["force"]   = true;
// 	urlPutContent("http://localhost/1.0/instances/" + containerName + "/state", bj::serialize(json), curl);

// 	//wait the container to be ready
// 	return wait4State(containerName, LXCStatus::Running, 5).status_code;
// }

//old one with the websocket nonsense
// LXCStatus download(const StringAdt& templateName) {
// 	/*{
//   "source": {
//     "type": "image",
//     "mode": "pull",
//     "server": "https://images.linuxcontainers.org",
//     "protocol": "simplestreams",
//     "fingerprint": "62ad33f1a101"
//   }
// 	}*/
// 	CurlKeeper curl;
// 	curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, "/var/lib/lxd/unix.socket");

// 	bj::object json;
// 	json["source"] = {{"type", "image"}, {"mode", "pull"}, {"server", "https://images.linuxcontainers.org"}, {"protocol", "simplestreams"}, {"fingerprint", templateName}};
// 	string post    = bj::serialize(json);
// 	auto   res     = urlPostContent("http://localhost/1.0/images", post, false, curl);
// 	return waitOperation(getOperation(res), LXCStatus::Success, 20);
// }

//TODO LXD has been intentionally created by absolute madman, and the lifetime of a request is very short
//This function will give problem, guaradnteed, in the future, you must use the lxd websocket log to monitor the status
//of the operation, once something better than LXD will happear in the orizon I will be more than happy to throw this nonsense away
// LXCStatus waitOperation(const StringAdt& operation, LXCStatus targetState, float timeout) {
// 	CurlKeeper curl;
// 	for (int i = 0;; i++) {
// 		if (i > timeout * 10.0) {
// 			return LXCStatus::Timeout;
// 		}

// 		curl_easy_setopt(curl, CURLOPT_UNIX_SOCKET_PATH, "/var/lib/lxd/unix.socket");

// 		auto r2 = urlGetContent2(operation, false, curl);

// 		auto j2 = parseJson(r2.result);
// 		if (j2.position) {
// 			throw ExceptionV2(F("invalid json from lxd: {} \n {}", j2.composeErrorMsg(), r2.errorMsg));
// 		}

// 		error_code ec;
// 		if (auto val = j2.json.find_pointer("/metadata/status_code", ec); val) {
// 			auto status_code = LXCStatus(val->as_int64());
// 			if (status_code == targetState) {
// 				return targetState;
// 			}
// 			usleep(100000); //0.1 second
// 		}
// 	}
// 	return LXCStatus::Missing;
// }

// string getOperation(const CurlCallResult& res) {
// 	auto js = parseJson(res.result);
// 	if (js.position) {
// 		throw ExceptionV2(F("invalid json from lxd: {} \n {}", js.composeErrorMsg(), res.errorMsg));
// 	}
// 	auto& jr        = js.json.as_object();
// 	auto  operation = "http://localhost" + QS(jr, "operation");
// 	return operation.toStdString();
// }

} // namespace LXC
