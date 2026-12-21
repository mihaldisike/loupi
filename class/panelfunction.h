#pragma once

#include <boost/json/object.hpp>

/**
 * Values for the member panel shell (pages/partials/panel_open.html):
 * PANEL_NAV (menu entries, the current one marked), ROLE_SWITCH for team
 * members and TWO_FACTOR_NOTE until two-factor sign-in is on.
 * PageView adds them for every Chrome::panel page.
 */
boost::json::object panelContext();
