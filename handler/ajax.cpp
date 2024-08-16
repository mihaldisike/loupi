#include "ajax.h"
#include "class/datakart.h"
#include "config.h"
#include "function.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/router.h"
#include "rbk/HTTP/select2.h"
#include "rbk/filesystem/filefunction.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/misc/executor.h"
#include "rbk/mustache/extra.h"

extern DB* mainDB;

namespace bj = boost::json;
using namespace std;

void userList(PMFCGI& status, Payload& payload) {
	if (!dk().user->can(Action::manageUser)) {
		dk().user->auditTrail("tried to access user list", ErrorCode::privilegeError);
		dk().user->logout();
	}
	string w;
    if (auto s = Select2::search(mainDB, "email", "email", status); !s.empty()) {
        w += F(" AND {}", s);
	}
    if (auto s = Select2::search(mainDB, "level", "level", status, Select2::SearchPattern::EXACT); !s.empty()) {
		w += F(" AND {}", s);
	}

    string sql = F("SELECT id, email as name FROM user WHERE 1 {} ORDER BY `email` {}", w, Select2::limits(status));
	auto   res = mainDB->queryCache2(sql, conf().devel.sqlCache, true);
	Select2::packer2(res, payload);
}

void regionList(PMFCGI& status, Payload& payload) {
    string w;
    if (auto s = Select2::search(mainDB, "search", "name", status); !s.empty()) {
        w += F(" AND {}", s);
    }
    if (auto s = Select2::search(mainDB, "country", "country", status, Select2::SearchPattern::EXACT); !s.empty()) {
        w += F(" AND {}", s);
    }
    string sql = F("SELECT `admin1` as id, `name` FROM geonames.`admin1CodesAscii` WHERE 1 {} ORDER BY name {}", w, Select2::limits(status));
    auto   res = mainDB->queryCache2(sql, conf().devel.sqlCache, true);
    Select2::packer2(res, payload);
}


void cityList(PMFCGI& status, Payload& payload) {
    string w;
    if (auto s = Select2::search(mainDB, "search", "name", status); !s.empty()) {
        w += F(" AND {}", s);
    }
    if (auto s = Select2::search(mainDB, "admin1", "admin1", status, Select2::SearchPattern::EXACT); !s.empty()) {
        w += F(" AND {}", s);
    }
    if (auto s = Select2::search(mainDB, "country", "country", status, Select2::SearchPattern::EXACT); !s.empty()) {
        w += F(" AND {}", s);
    }
    string sql = F(R"(
SELECT `geonameid` as id, `name` FROM geonames.`geoname`
WHERE 1 {}
AND fclass = "P" AND `fcode` NOT IN ('PPLCH','PPLH', 'PPLQ', 'PPLR')
ORDER BY name {})", w, Select2::limits(status));
    auto   res = mainDB->queryCache2(sql, conf().devel.sqlCache, true);
    Select2::packer2(res, payload);
}
