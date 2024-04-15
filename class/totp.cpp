#include "totp.h"

/**
 * The enable2FA_PX function only return an ajax status to proceed to next step and say
 * if the current one was ok or not,
 * they might send also a QR Code and a few additional code to be saved by the user
 * {{{payload2FA}}}
 */


/**
 * @brief enable2FA_P1 will show the INITIAL QR CODE that the user has to scan into Twilio Authy or whatever he likes to use
 * @param status
 * @param payload will contain an ajax QR Code svg to be shown
 */
void enable2FA_P1(PMFCGI& status, Payload& payload) {
	(void)status;
	(void)payload;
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
