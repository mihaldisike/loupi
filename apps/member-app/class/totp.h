#ifndef HOME_ROY_PUBLIC_CLUBTTHEK_CLASS_TOTP_H
#define HOME_ROY_PUBLIC_CLUBTTHEK_CLASS_TOTP_H

class PMFCGI;
class Payload;

class TUser;
#include "rbk/number/intTypes.h"
#include <string>

std::string generate2FAQrCode(TUser* user);
std::string genTOTPUri(TUser* user);

//second stage is the user send the validation code, we check it and send back the Recovery Codes
//TODO this function can be called multiple time to show AGAIN the QR code if the user want to sync another device ?
void enable2FA_P2(PMFCGI& status, Payload& payload);

//The user confirm that the recovery codes are stored and want to start to use the 2FA mechanism
void enable2FA_P3(PMFCGI& status, Payload& payload);

/**
 * Two-factor sign-in: after the password, a member with two-factor on must give a
 * code (from the authenticator app, or a recovery code) before any other page.
 * A session counts as checked only once the code passed, so an expired mark asks
 * again (fails closed).
 */
class TwoFactor {
      public:
	static constexpr int maxTries = 5; // wrong codes per session, then signed out

	static bool codeMatches(TUser& user, const std::string& input);
	static bool sessionPassed(const std::string& sessionId);
	static void markPassed(const std::string& sessionId);
	// Wrong code: returns true when the session has used up its tries.
	static bool noteFailure(const std::string& sessionId);

	// Setup: step 2 (code checked) must come before step 3 (turn on).
	static void noteSetupChecked(u64 userId);
	static bool takeSetupChecked(u64 userId);
};

// GET shows the code form; POST checks the code.
void loginCode(PMFCGI& status, Payload& payload);

#endif // HOME_ROY_PUBLIC_CLUBTTHEK_CLASS_TOTP_H
