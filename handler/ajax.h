#ifndef HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
#define HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H

class PMFCGI;
class Payload;

namespace ajax {
void userList(PMFCGI& status, Payload& payload);
void regionList(PMFCGI& status, Payload& payload);
void cityList(PMFCGI& status, Payload& payload);
void getNextInvoiceTs(PMFCGI& status, Payload& payload);
void cancelSubscription(PMFCGI& status, Payload& payload);
// POST {kind: "membership"|"donation", amount: whole euros} or {kind: "seat", quantity}
//   -> {ok, transactionId | error}
void paddleTransaction(PMFCGI& status, Payload& payload);
} // namespace ajax

#endif // HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
