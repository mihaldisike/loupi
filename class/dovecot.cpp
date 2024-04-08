#include "dovecot.h"
#include "class/sslpath.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/filesystem/folder.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/log/log.h"
#include "rbk/misc/executor.h"

namespace bj = boost::json;

Dovecot::Dovecot() {
}

bool Dovecot::removeDomain(const QString& domain) {
	auto path = F16("/etc/dovecot/conf.d/sslConf.d/{}.conf", domain);
	return rmdirV2(path);
}

Log Dovecot::addDomain(const QString& domain) {
	Log log;
	log.section = F16("{} {}", __FUNCTION__, domain);
	auto path   = F16("/etc/dovecot/conf.d/sslConf.d/{}.conf", domain);

	SslPath sslPath(domain);
	//we use the {{ as an escape, else fmt will give error
	auto ssl = F(R"(
local_name {} {{
	ssl_cert = <{}
	ssl_key = <{}
}})",
	             domain, sslPath.fullchain, sslPath.key);

	log.push(saveInto(path, ssl));
	return log;
}

Log Dovecot::reload() {
	auto log = sudo("systemctl reload dovecot");
	//TODO handle the error, in theory is ok to create demodomain ecc as they do not really need email, in fact a minority of sites need email
	//so email setup IS NOT an error to block the process as can be managed later.
	return log;
}
