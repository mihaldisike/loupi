#ifndef HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
#define HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H

class PMFCGI;
class Payload;

void userList(PMFCGI& status, Payload& payload);
void regionList(PMFCGI& status, Payload& payload);
void cityList(PMFCGI& status, Payload& payload);

#endif // HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
