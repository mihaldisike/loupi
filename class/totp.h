#ifndef HOME_ROY_PUBLIC_CLUBTTHEK_CLASS_TOTP_H
#define HOME_ROY_PUBLIC_CLUBTTHEK_CLASS_TOTP_H

class PMFCGI;
class Payload;

class TUser;
#include <string>

std::string generate2FAQrCode(TUser* user);

//The first stage will generate the secret, save into the db and show to the user a QR code
void enable2FA_P1(PMFCGI& status, Payload& payload);

//second stage is the user send the validation code, we check it and send back the Recovery Codes
//TODO this function can be called multiple time to show AGAIN the QR code if the user want to sync another device ?
void enable2FA_P2(PMFCGI& status, Payload& payload);

//The user confirm that the recovery codes are stored and want to start to use the 2FA mechanism
void enable2FA_P3(PMFCGI& status, Payload& payload);

//It is OF COURSE not possible to disable the 2FA...

class TOTP {
      public:
	TOTP() = default;
};

#endif // HOME_ROY_PUBLIC_CLUBTTHEK_CLASS_TOTP_H
