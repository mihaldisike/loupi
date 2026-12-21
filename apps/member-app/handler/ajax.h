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
// POST {kind: "membership", amount: whole euros} or {kind: "seat", quantity}
//   -> {ok, transactionId | error}
void paddleTransaction(PMFCGI& status, Payload& payload);

// Country change request upload (CountryRequest), each answers {ok, ... | error}:
// start {country, reason, name, type, size} -> {ok, id, pieceBytes}
// piece {id, offset, data (base64)}         -> {ok}
// finish {id}                               -> {ok}
void countryRequestStart(PMFCGI& status, Payload& payload);
void countryRequestPiece(PMFCGI& status, Payload& payload);
void countryRequestFinish(PMFCGI& status, Payload& payload);
} // namespace ajax

#endif // HOME_ROY_PUBLIC_DITER_HANDLER_AJAX_H
