#include "adminfunction.h"
#include "class/datakart.h"
#include "class/panelfunction.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/mustache/extra.h"

namespace bj = boost::json;

using namespace std;

std::string BLOCK_IP() {
	if (dk().user->isManager()) {
		return R"(
<a class="button manager" href="/blockip">
	<svg viewBox="0 0 1000 1000" xmlns="http://www.w3.org/2000/svg">
		<path d="M500 930q-117 0-217-59-97-57-154-154-59-100-59-217t59-217q57-97 154-154 100-59 217-59t217 59q97 57 154 154 59 100 59 217t-59 217q-57 97-154 154-100 59-217 59zM320 760q39 28 85.5 42.5T500 817q86 0 160-44 71-42 113-113 44-74 44-160 0-48-14.5-94.5T760 320zm180-577q-86 0-160 44-71 42-113 113-44 74-44 160 0 48 14.5 94.5T240 680l440-440q-39-28-85.5-42.5T500 183z"/>
	</svg>
	Block IP
</a>
		)";
	}
	return {};
}

std::string allDatabaseAccess() {
	if (dk().user->isManager()) {
		return R"(
<a class="button manager" href="/php/db.php" target="_blank">
    <svg viewBox="0 0 1000 1000" xmlns="http://www.w3.org/2000/svg">
        <path d="M500 930q-117 0-217-59-97-57-154-154-59-100-59-217t59-217q57-97 154-154 100-59 217-59t217 59q97 57 154 154 59 100 59 217t-59 217q-57 97-154 154-100 59-217 59zM320 760q39 28 85.5 42.5T500 817q86 0 160-44 71-42 113-113 44-74 44-160 0-48-14.5-94.5T760 320zm180-577q-86 0-160 44-71 42-113 113-44 74-44 160 0 48 14.5 94.5T240 680l440-440q-39-28-85.5-42.5T500 183z"/>
    </svg>
    Access All Databases
</a>
        )";
	}
	return {};
}

std::string userManageButton() {
	if (!dk().user->isAdmin()) {
		return {};
	}
	bj::object json;
	json["USER_COUNT"] = 0;
	json["PLUS_ICON"]  = plusIcon();
	json["COGS_ICON"]  = cogsIcon();

	auto raw = R"(
                <a class="button manager" href="/users/manage">
                    {{{COGS_ICON}}} Manage Users
                </a>
)"s;
	return mustache(raw, json);
}
