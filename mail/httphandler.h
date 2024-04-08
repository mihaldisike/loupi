#ifndef HOME_ROY_PUBLIC_DITER_MAIL_HTTPHANDLER_H
#define HOME_ROY_PUBLIC_DITER_MAIL_HTTPHANDLER_H

class PMFCGI;
class Payload;

void createEmailFromForm(PMFCGI& status, Payload& payload);
void updatePassword(PMFCGI& status, Payload& payload);

#endif // HOME_ROY_PUBLIC_DITER_MAIL_HTTPHANDLER_H
