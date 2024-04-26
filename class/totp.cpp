#include "totp.h"
#include "config.h"

#include "cotp/cotp.hpp"
#include "cotp/deps/QR-Code-generator/qrcodegen.hpp"
#include "cotp/otp_factory.hpp"
#include "cotp/otp_uri.hpp"
#include "cotp/qr_code.hpp"

#include "class/datakart.h"
#include "class/tuser.h"

#include <QCryptographicHash>

#include "extra.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/misc/b64.h"
#include "rbk/misc/base32.h"
#include "rbk/misc/echo.h"
#include "rbk/mustache/extra.h"

using namespace std;
/**
 * The enable2FA_PX function only return an ajax status to proceed to next step and say
 * if the current one was ok or not,
 * they might send also a QR Code and a few additional code to be saved by the user
 * {{{payload2FA}}}
 */

//The secret must be DIFFERENT for each user! Same secret = Same Code!!!
std::string genBase32Secret(TUser* user) {
	auto sha = QCryptographicHash::hash(QByteArray::number(user->getId()).append(conf().pp), QCryptographicHash::Algorithm::Sha1);
	return encodeBase32(sha.right(8).toStdString());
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
	json["ISSUER"] = "tthek.com";
	string skel    = R"(otpauth://totp/{{ISSUER}}:{{EMAIL}}?secret={{{SECRET}}})";
	string uri     = mustache(skel, json);
	return uri;
}

//	auto now = time(NULL);
std::shared_ptr<cotp::TOTP> makeTOTP(TUser* user) {
	auto uri  = genTOTPUri(user);
	auto totp = dynamic_pointer_cast<cotp::TOTP>(cotp::TOTP::create(uri));
	return totp;
}

/**
 * @brief generate2FAQrCode
 */
std::string generate2FAQrCode(TUser* user) {
	static const cotp::QR_decoration decoration = {R"DECO(<svg xmlns="http://www.w3.org/2000/svg" version="1.1" viewBox="%viewbox%" id="FA_QrSVG" stroke="none">
	<rect width="100%" height="100%" fill="#FFFFFF"/>
	<g transform="translate(%translate%)">
		%qr_code%
	</g>
</svg>
)DECO",
	                                               1000,
	                                               1000,
	                                               0,
	                                               0};

	cotp::QR_code totp_qr;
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

bool verify2FA(const std::string& code, TUser* user) {
	// auto uri   = genTOTPUri(user);
	// auto totp0 = dynamic_pointer_cast<cotp::TOTP>(cotp::TOTP::create(uri));
	//auto c0    = totp0->code();
	auto totp = makeTOTP(user);
	auto q    = totp->get_qr_string();
	echo("QR Code: {}\n", q);
	std::map<std::string, int> codes;
	for (auto i = -4; i < 4; i++) {
		//codes.insert({totp->code_at(time(NULL), i), i});
		echo("{:>2} {} \n", totp->code_at(time(NULL), i), i);
	}
	// for (auto& [cur, time] : codes) {
	// 	//echo("{:>2} {} \n", cur, time);
	// }
	//up to 1 min old or in the future
	auto ok = totp->verify(code, 2);
	return ok;
}
/**
 * @brief enable2FA_P2 is when the user has imported the QR Code, and is now asked to send the 6 digit
 * code that has just been generated now, so we check if the import is successfull
 * @param status
 * @param payload is an ajax will return ok if the check is ok, and THE RECOVERY THE CODE in case
 * the 2FA is not available (broken phone or whatever) or error
 */
void enable2FA_P2(PMFCGI& status, Payload& payload) {
	auto code = status.get.rq("2FA_code").toStdString();
	auto ok   = verify2FA(code, dk().user.get());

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
	auto ok = status.get.rq<bool>("confirm");
	if (ok) {
		dk().user->set2FAEnabled();
	}
	bj::object json;
	json["success"] = ok;
	payload.html    = boost::json::serialize(json);
}
