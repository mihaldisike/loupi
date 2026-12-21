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

BOOST_DESCRIBE_STRUCT(SMTP, (), (server, user, password))

BOOST_DESCRIBE_STRUCT(PaddleConf, (), (clientToken, environment, membershipProductId, donationProductId, seatProductId, apiKey, webhookSecret))

BOOST_DESCRIBE_STRUCT(Http, (BeastConf), (basePath))

BOOST_DESCRIBE_STRUCT(Devel, (), (sqlCache, cacheBusterOn, logStackTrace, testMODE, deleteByEmail, develUser, noAuditTrailOnLogin))

BOOST_DESCRIBE_STRUCT(DBMaintainance, (), (checkCongruency, refreshDBSchema))

BOOST_DESCRIBE_STRUCT(Config, (), (dbConf, smtp, devel, pp, cryptKey, mainAdmin, userSessionTTL, spamConf, dbMaintainance, http, stripeKey, paddle, orgAppUrl))

namespace boost {
namespace json {

//Obj with inheritance are not automatically registered

template <>
struct is_described_class<Http> : std::true_type {};

} // namespace json
} // namespace boost

#endif // HOME_ROY_PUBLIC_DITER_MISC_DESCRIBE_H
