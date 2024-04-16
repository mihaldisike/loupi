#include "totp.h"

#include "cotp/cotp.hpp"
#include "cotp/deps/QR-Code-generator/qrcodegen.hpp"
#include "cotp/otp_factory.hpp"
#include "cotp/otp_uri.hpp"
#include "cotp/qr_code.hpp"

#include "class/datakart.h"
#include "class/tuser.h"

#include <QCryptographicHash>

#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/Payload.h"

/**
 * The enable2FA_PX function only return an ajax status to proceed to next step and say
 * if the current one was ok or not,
 * they might send also a QR Code and a few additional code to be saved by the user
 * {{{payload2FA}}}
 */

//The secret must be DIFFERENT for each user! Same secret = Same Code!!!
std::string genBase32Secret(TUser* user) {
	auto sha = QCryptographicHash::hash(QByteArray::number(user->getId()), QCryptographicHash::Algorithm::Sha1);
	return sha.toHex().right(16).toUpper().toStdString();
}

std::shared_ptr<cotp::TOTP> getTOTP(TUser* user) {
	(void)user;
	const int   INTERVAL = 30;
	const int   DIGITS   = 6;
	auto        y        = genBase32Secret(user);
	//std::string x        = "THISISASECRET345";
	//SHA1 because google auth is retarded as of 2024
	return std::make_shared<cotp::TOTP>(y, "SHA1", DIGITS, INTERVAL);
}

//	auto now = time(NULL);

/**
 * @brief generate2FAQrCode
 */
std::string generate2FAQrCode(TUser* user) {
	auto totp = getTOTP(user);

	totp->set_account(user->getEmail().toStdString());
	totp->set_issuer("tthek.com");
	auto uri = totp->build_uri();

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
	totp_qr.set_content(*totp);
	auto totp_svg = totp_qr.get_svg();
	return totp_svg;
}

/**
 * @brief enable2FA_P1 will show the INITIAL QR CODE that the user has to scan into Twilio Authy or whatever he likes to use
 * @param status
 * @param payload will contain an ajax QR Code svg to be shown
 */
void enable2FA_P1(PMFCGI& status, Payload& payload) {
	(void)status;
	bj::object json;
	json["success"] = true;
	json["qrCode"]  = generate2FAQrCode(dk().user.get());
	payload.html    = boost::json::serialize(json);
}

/**
 * @brief enable2FA_P2 is when the user has imported the QR Code, and is now asked to send the 6 digit
 * code that has just been generated now, so we check if the import is successfull
 * @param status
 * @param payload is an ajax will return ok if the check is ok, and THE RECOVERY THE CODE in case
 * the 2FA is not available (broken phone or whatever) or error
 */
void enable2FA_P2(PMFCGI& status, Payload& payload) {
	(void)status;
	(void)payload;
}

/**
 * @brief enable2FA_P3 is called when the user confirm that hes stored is a safe place the recovery code
 * and confirm the want to enable the 2FA
 * @param status
 * @param payload is an ajax that return ok or error
 */
void enable2FA_P3(PMFCGI& status, Payload& payload) {
	(void)status;
	(void)payload;
}
