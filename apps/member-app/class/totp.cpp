#include "totp.h"
#include "class/datakart.h"
#include "class/tuser.h"
#include "config.h"

#include <QCryptographicHash>
#include <algorithm>

#include "extra.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/QR/qr_code.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/misc/b64.h"
#include "rbk/misc/base32.h"
#include "rbk/misc/echo.h"
#include "rbk/mustache/extra.h"
#include "rbk/totp/totp.h"
#include "class/pageview.h"
#include "class/useraudittrail.h"
#include "rbk/caching/apcu2.h"

using namespace std;
/**
 * The enable2FA_PX function only return an ajax status to proceed to next step and say
 * if the current one was ok or not,
 * they might send also a QR Code and a few additional code to be saved by the user
 * {{{payload2FA}}}
 */

//The secret must be DIFFERENT for each user! Same secret = Same Code!!!
std::string genBase32Secret(TUser* user) {
	auto base   = F8("{}_{}_{}", user->getId(), conf().pp, user->getEmail());
	auto sha    = QCryptographicHash::hash(base, QCryptographicHash::Algorithm::Sha512);
	auto secret = encodeBase32(sha.right(20).toStdString());
	//qDebug() << secret;
	return secret;
}

//Default uri function put too many useless info and produce a large QR Code...
//otpauth://totp/tthek.com:admin%40seisho.us?secret=DSHBJVYQN2B3W&issuer=tthek.com&algorithm=SHA1&digits=6&period=30
//auto uri = totp->build_uri();
//this is enought:
//otpauth://totp/admin%40seisho.us?secret=DSHBJVYQN2B3W&issuer=tthek.com
std::string genTOTPUri(TUser* user) {
	bj::object json;
	json["EMAIL"]  = user->getEmail().replace("@", "%40").toStdString();
	json["SECRET"] = genBase32Secret(user);
	json["ISSUER"] = "LoupiClub";
	string skel    = R"(otpauth://totp/{{ISSUER}}:{{EMAIL}}?secret={{{SECRET}}})";
	string uri     = mustache(skel, json);
	return uri;
}

/**
 * @brief generate2FAQrCode
 */
std::string generate2FAQrCode(TUser* user) {
	static const QR_decoration decoration = {R"DECO(<svg xmlns="http://www.w3.org/2000/svg" version="1.1" viewBox="%viewbox%" id="FA_QrSVG" stroke="none">
	<rect width="100%" height="100%" fill="#FFFFFF"/>
	<g transform="translate(%translate%)">
		%qr_code%
	</g>
</svg>
)DECO",
	                                         1000,
	                                         700,
	                                         0,
	                                         0};

	QR_code totp_qr;
	totp_qr.set_decoration(decoration);
	//custom shorter string
	totp_qr.set_content(genTOTPUri(user));
	//totp_qr.set_content(makeTOTP(user)->get_qr_string());
	auto totp_svg = totp_qr.get_svg();
	return totp_svg;
}

std::vector<std::string> recovery_codes(TUser* user) {
	/**
	 *  for the moment we just derive the recovery codes from the user id... no need to store extra stuff ecc
	 *  those should be considered just as "STRONGER" password
	 */
	std::vector<std::string> codes;
	for (int i = 0; i < 4; i++) {
		auto sha  = QCryptographicHash::hash(QByteArray::number(user->getId()).append(conf().pp).append(QByteArray::number(i)), QCryptographicHash::Algorithm::Sha3_256);
		auto code = toBase64(sha.right(20)).toStdString();
		codes.push_back(code);
	}
	return codes;
}

std::string prettyRecoveryCodes(TUser* user) {
	auto        codes = recovery_codes(user);
	std::string pretty;
	for (auto& c : codes) {
		pretty.append(c).append("\n");
	}
	return pretty;
}

bool verify2FA(int code, TUser* user) {
	auto secret = genBase32Secret(user);

	std::map<int, int> codes;
	for (auto i = -4; i < 4; i++) {
		auto ts   = time(NULL) + i * 30;
		auto tick = generateTotpAt(secret, ts / 30);
		//echo("{:06} {} \n", tick, QDateTime::fromSecsSinceEpoch(ts).toString(mysqlDateTimeFormat));
		codes[tick] = 1;
	}

	return codes.contains(code);
}

/**
 * @brief enable2FA_P2 is when the user has imported the QR Code, and is now asked to send the 6 digit
 * code that has just been generated now, so we check if the import is successfull
 * @param status
 * @param payload is an ajax will return ok if the check is ok, and THE RECOVERY THE CODE in case
 * the 2FA is not available (broken phone or whatever) or error
 */
void enable2FA_P2(PMFCGI& status, Payload& payload) {
	if (dk().user->isEnabled2Fa()) {
		payload.redirect("/index");
		return;
	}
	auto code = status.get.rq<uint>("2FA_code");
	auto ok   = verify2FA(static_cast<int>(code), dk().user.get());
	if (ok) {
		TwoFactor::noteSetupChecked(dk().user->getId());
	}

	bj::object json;
	json["success"] = ok;
	if (ok) {
		json["recovery_codes"] = prettyRecoveryCodes(dk().user.get());
	} else {
		json["message"] = "Impossible to verify the code, please retry the import procedure";
	}

	payload.html = boost::json::serialize(json);
}

/**
 * @brief enable2FA_P3 is called when the user confirm that he has stored is a safe place the recovery code
 * and confirm the want to enable the 2FA
 * @param status
 * @param payload is an ajax that return ok or error
 */
void enable2FA_P3(PMFCGI& status, Payload& payload) {
	if (dk().user->isEnabled2Fa()) {
		payload.redirect("/index");
		return;
	}
	bj::object json;
	// Only after step 2 checked a code from the member's app in the last 15 minutes.
	auto ok = status.get.rq<bool>("confirm") && TwoFactor::takeSetupChecked(dk().user->getId());
	if (ok) {
		dk().user->set2FAEnabled();
		if (auto session = status.cookies->get("session"); session) {
			TwoFactor::markPassed(session.val->toStdString()); // the code was just checked
		}
	} else {
		json["message"] = "Check a code from your app first.";
	}
	json["success"] = ok;
	payload.html    = boost::json::serialize(json);
}

namespace {
// A short-lived mark in the shared cache (APCU).
void mark(const std::string& key, uint ttl, const QByteArray& value = "1") {
	APCU::Row row;
	row.setPOD(value);
	row.key = key;
	row.setTTL(ttl);
	row.persistent = true;
	apcuStore(row);
}

QString sessionKey(const std::string& sessionId) {
	return QString::fromStdString("2fa-ok:" + sessionId);
}
} // namespace

bool TwoFactor::codeMatches(TUser& user, const std::string& input) {
	std::string code;
	for (char c : input) {
		if (c != ' ') { // recovery codes use '-' and '_', so only spaces go
			code += c;
		}
	}
	if (code.size() == 6 && std::all_of(code.begin(), code.end(), [](char c) { return c >= '0' && c <= '9'; })) {
		return verify2FA(std::stoi(code), &user);
	}
	for (const auto& recovery : recovery_codes(&user)) {
		if (!code.empty() && code == recovery) {
			userAuditTrail(user.getId(), "signed in with a recovery code", ErrorCode::ok);
			return true;
		}
	}
	return false;
}

bool TwoFactor::sessionPassed(const std::string& sessionId) {
	return !sessionId.empty() && static_cast<bool>(fetchPOD(sessionKey(sessionId)));
}

void TwoFactor::markPassed(const std::string& sessionId) {
	mark(sessionKey(sessionId).toStdString(), conf().userSessionTTL);
}

bool TwoFactor::noteFailure(const std::string& sessionId) {
	const auto key   = "2fa-tries:" + sessionId;
	auto       found = fetchPOD(key);
	const int  tries = (found ? found.value.toInt() : 0) + 1;
	mark(key, 3600, QByteArray::number(tries));
	return tries >= maxTries;
}

void TwoFactor::noteSetupChecked(u64 userId) {
	mark("2fa-setup:" + std::to_string(userId), 15 * 60);
}

bool TwoFactor::takeSetupChecked(u64 userId) {
	const auto key   = "2fa-setup:" + std::to_string(userId);
	const bool found = static_cast<bool>(fetchPOD(key));
	apcuRemove(key);
	return found;
}

void loginCode(PMFCGI& status, Payload& payload) {
	payload.setStandardHeaders();
	auto& user = *dk().user;
	if (!user.isEnabled2Fa()) {
		payload.redirect("/index");
		return;
	}
	std::string sessionId;
	if (auto session = status.cookies->get("session"); session) {
		sessionId = session.val->toStdString();
	}
	if (TwoFactor::sessionPassed(sessionId)) {
		payload.redirect("/index");
		return;
	}
	PageView page("loginCode", PageView::Chrome::gate);
	if (auto code = status.post.get("code"); code) {
		if (TwoFactor::codeMatches(user, code.val->trimmed().toStdString())) {
			TwoFactor::markPassed(sessionId);
			user.auditTrail("two-factor code accepted", ErrorCode::ok);
			payload.redirect("/index");
			return;
		}
		user.auditTrail("wrong two-factor code", ErrorCode::invalidPassword);
		if (TwoFactor::noteFailure(sessionId)) {
			user.logout();
			payload.redirect("/login?error=8");
			return;
		}
		page.set("errorMessage", "That code didn't work. Use the newest code from your app.");
	}
	page.render(payload);
}
