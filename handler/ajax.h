#ifndef HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
#define HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H

class PMFCGI;
class Payload;

void emailList(PMFCGI& status, Payload& payload);

void userList(PMFCGI& status, Payload& payload);

void checkDomain(PMFCGI& status, Payload& payload);

void getContainerCreationProgress(PMFCGI& status, Payload& payload);

void userContainerList(PMFCGI& status, Payload& payload);
void userContainerAssign(PMFCGI& status, Payload& payload);

void impostaMainSMTP(PMFCGI& status, Payload& payload);
void domainDemoInfo(PMFCGI& status, Payload& payload);
void domainSetDemo(PMFCGI& status, Payload& payload);

void domainRemoveDemo(PMFCGI& status, Payload& payload);
#endif // HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
