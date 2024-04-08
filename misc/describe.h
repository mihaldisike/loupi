#ifndef HOME_ROY_PUBLIC_DITER_MISC_DESCRIBE_H
#define HOME_ROY_PUBLIC_DITER_MISC_DESCRIBE_H

#include <boost/describe.hpp>
//if we use this stuff we will have to include boost mp11 later in any case
#include <boost/mp11/algorithm.hpp>

#include "boost/json/fwd.hpp"

#include "config.h"
#include "rbk/HTTP/beastConfigDescribe.h"
#include "rbk/minMysql/DBConfDescribe.h"
#include "rbk/misc/NanoSpammerConfigDescribe.h"

BOOST_DESCRIBE_STRUCT(Http, (BeastConf), (basePath))

BOOST_DESCRIBE_STRUCT(Devel, (), (sqlCache, logStackTrace, testMODE, updateHosts, forceSslOn, useSystemCachedRepo, develUser, noAuditTrailOnLogin, useWebsocket, useLocalOverride))

BOOST_DESCRIBE_STRUCT(WPs, (), (en, it))

//A few element are skipped, there is no reason to have them in the config as they are pretty static
BOOST_DESCRIBE_STRUCT(Path, (), (acmeShPath, acmeCertPath, htacces, wordpress))

BOOST_DESCRIBE_STRUCT(DBMaintainance, (), (checkCongruency, refreshDBSchema))

BOOST_DESCRIBE_STRUCT(Config, (), (dbConf, devel, pp, myhostname, mainAdmin, userSessionTTL, hostIP, webMailPath, spamConf, path, dbMaintainance, http))

namespace boost {
namespace json {

//Obj with inheritance are not automatically registered

template <>
struct is_described_class<Http> : std::true_type {};

} // namespace json
} // namespace boost

#endif // HOME_ROY_PUBLIC_DITER_MISC_DESCRIBE_H
