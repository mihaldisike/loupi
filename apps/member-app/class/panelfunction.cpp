#include "panelfunction.h"
#include "class/datakart.h"
#include "class/tuser.h"
#include "rbk/HTTP/PMFCGI.h"
#include <boost/json.hpp>
#include <initializer_list>
#include <string_view>

namespace bj = boost::json;

namespace {

struct NavItem {
	std::string_view                         label;
	std::string_view                         href;
	std::initializer_list<std::string_view> paths; // request paths that mark it current
	std::string_view                         icon;  // inner SVG markup, 24x24 stroke icon
	bool                                     managersOnly = false;
};

// One list drives the whole menu; add a page here and it appears everywhere.
const NavItem menu[] = {
    {"Home", "/index", {"index", "", "org"}, R"(<path d="M4 11l8-7 8 7"/><path d="M6 10v10h12V10"/>)"},
    {"Membership", "/subs", {"subs", "enableSubscription", "checkSubscription"}, R"(<rect x="3" y="6" width="18" height="13" rx="2"/><path d="M3 10h18"/>)"},
    {"Elite Seats", "/eliteSeats", {"eliteSeats"}, R"(<path d="M4 10h16v3H4z"/><path d="M6 13v5M18 13v5M8 10V7h8v3"/>)"},
    {"Payments", "/userBilling", {"userBilling"}, R"(<path d="M5 4h14v16l-3-2-2 2-2-2-2 2-2-2-3 2z"/><path d="M9 9h6M9 13h4"/>)"},
    {"Account", "/userProfile", {"userProfile", "verify2FA"}, R"(<circle cx="12" cy="8" r="4"/><path d="M4 20c0-4.4 3.6-8 8-8s8 3.6 8 8"/>)"},
    {"Help", "/help", {"help"}, R"(<circle cx="12" cy="12" r="9"/><path d="M9.5 9.5a2.5 2.5 0 1 1 3.5 2.3c-.7.3-1 .9-1 1.7M12 17h.01"/>)"},
    {"Requests", "/users/countryRequests", {"users/countryRequests"}, R"(<path d="M4 4h16v12H8l-4 4z"/><path d="M8 9h8M8 12h5"/>)", true},
    {"Users", "/users/manage", {"users/manage"}, R"(<circle cx="9" cy="8" r="3"/><path d="M3 19c0-3 2.7-5 6-5s6 2 6 5"/><path d="M16 5a3 3 0 0 1 0 6M18 14c2 .6 3 2.2 3 5"/>)", true},
};

} // namespace

bj::object panelContext() {
	const auto& user = dk().user;
	QString     path;
	if (dk().status) {
		path = dk().status->url.path;
	}

	bj::array nav;
	for (const auto& item : menu) {
		if (item.managersOnly && !(user && user->can(Action::manageUser))) {
			continue;
		}
		bool current = false;
		for (auto p : item.paths) {
			current = current || path == QLatin1StringView(p.data(), static_cast<qsizetype>(p.size()));
		}
		bj::object entry;
		entry["LABEL"]   = item.label;
		entry["HREF"]    = item.href;
		entry["ICON"]    = item.icon;
		entry["CURRENT"] = current;
		nav.push_back(std::move(entry));
	}

	bj::object json;
	json["PANEL_NAV"]       = std::move(nav);
	json["USER_NAME"]       = user ? user->getName() : std::string();
	json["TEAM_APP_URL"]    = "http://app.loupiorg.local/"; // where the role switch leads, as before
	json["ROLE_SWITCH"]     = false;
	json["TWO_FACTOR_NOTE"] = false;
	if (user && user->isLogged()) {
		const auto duty         = static_cast<int>(user->getDuty());
		json["ROLE_SWITCH"]     = duty >= 1 && duty < 7; // team members also use the Org app
		json["TWO_FACTOR_NOTE"] = !user->isEnabled2Fa();
	}
	return json;
}
