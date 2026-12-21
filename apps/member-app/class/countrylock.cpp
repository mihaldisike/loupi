#include "countrylock.h"
#include "class/ErrorCode.h"
#include "class/geocountry.h"
#include "class/tuser.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include <algorithm>

extern DB* mainDB;

using std::string;

const std::array<std::string_view, 11>& CountryLock::allowed() {
	static const std::array<std::string_view, 11> codes = {"CA", "CI", "FR", "GB", "GH", "DE", "IN", "IT", "LT", "ES", "US"};
	return codes;
}

bool CountryLock::isAllowed(std::string_view code) {
	const auto& codes = allowed();
	return std::find(codes.begin(), codes.end(), code) != codes.end();
}

string CountryLock::allowedList() {
	string out;
	for (auto code : allowed()) {
		out += (out.empty() ? "" : ",") + string(code);
	}
	return out;
}

string CountryLock::signupRefusal(const string& ip, const string& chosen) {
	if (!isAllowed(chosen)) {
		return "You can't join the Loupi Club from this country.";
	}
	const auto place = GeoCountry::lookup(ip);
	if (place.local) {
		// Only a development setup reaches the app from a private network.
		return conf().devel.allowLocalSignup ? string() : "We couldn't confirm where you are connecting from.";
	}
	if (!place.found) {
		return "We couldn't confirm where you are connecting from.";
	}
	if (place.hosting) {
		return "Please sign up from your home or mobile connection, not through a VPN, proxy or data centre.";
	}
	if (place.country != chosen) {
		return "Your connection isn't in the country you chose. Sign up from the country where you live.";
	}
	return {};
}

string CountryLock::paymentRefusal(const TUser& user, const string& billingCountry) {
	if (billingCountry.empty()) {
		return "We couldn't confirm the country of your billing address.";
	}
	if (!isAllowed(billingCountry) || billingCountry != user.getCountry()) {
		return "Your billing address must be in the country you signed up from.";
	}
	return {};
}

string CountryLock::change(const TUser& admin, u64 userId, const string& country, const string& reason) {
	if (admin.getDuty() != TUser::Duty::sudosu) {
		admin.auditTrail(F("tried to change the country of user {}", userId), ErrorCode::privilegeError);
		return "Only the top administrator can change a member's country.";
	}
	if (!isAllowed(country)) {
		return "That country is not on the allowed list.";
	}
	if (reason.size() < 10) {
		return "Give a reason of at least 10 characters.";
	}
	write(userId, country);
	admin.auditTrail(F("changed the country of user {} to {} (emergency): {}", userId, country, reason), ErrorCode::ok);
	return {};
}

void CountryLock::write(u64 userId, const string& country) {
	// The trigger only lets this through with the session flag set, in this same connection.
	mainDB->query("SET @loupi_country_change = 1");
	SqlComposer sql(mainDB);
	sql.setTable("user");
	sql.push("country", country);
	sql.where->push("id", userId);
	try {
		mainDB->query(sql.composeUpdate());
	} catch (...) {
		mainDB->query("SET @loupi_country_change = NULL");
		throw;
	}
	mainDB->query("SET @loupi_country_change = NULL");
}
