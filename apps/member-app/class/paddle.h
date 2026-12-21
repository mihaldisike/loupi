#pragma once

#include "class/membership.h"
#include "rbk/number/intTypes.h"
#include <boost/json/object.hpp>
#include <boost/json/value.hpp>
#include <optional>
#include <string>
#include <string_view>

class TUser;
class PMFCGI;
class Payload;
class PageView;

/**
 * Everything that talks to Paddle Billing: API calls, server-created
 * checkouts, membership refresh and the signed webhook.
 *
 * Checkouts are created on the server with a price built for the order
 * (the member picks the amount), then opened in the browser by transaction id:
 *
 *   auto co = PaddleClient::createTransaction(user, PaddleClient::Kind::membership, 1000);
 *   // browser: Paddle.Checkout.open({ transactionId: co.transactionId })
 *
 * The webhook tells purchases apart by custom_data.kind, so a seat never
 * extends membership, seats are recorded only once paid, and every paid
 * transaction awards points once.
 */
class PaddleClient {
      public:
	enum class Kind {
		membership, // recurring monthly, member-chosen amount
		seat        // one-time, EliteSeat::priceEuros x quantity
	};

	// Whole-euro limits for a member-chosen amount, in cents.
	struct Range {
		i64 minCents;
		i64 maxCents;
	};

	struct Call {
		bool               ok   = false;
		long               http = 0;
		boost::json::value json;
		std::string        error;
	};

	struct Checkout {
		bool        ok = false;
		std::string transactionId;
		std::string error;
	};

	static constexpr i64 pointsPerEuro = 1;

	static Range                   range(Kind kind);
	static std::string_view        toString(Kind kind);
	static std::optional<Kind>     kindFrom(std::string_view text);
	static bool                    ready(); // client token and API key are set

	// PADDLE_CLIENT_TOKEN, PADDLE_ENV, PADDLE_READY for a page with a checkout.
	static void describe(PageView& page);

	static Call     call(const std::string& method, const std::string& path, const std::string& body);
	// amountCents is the unit price; seats are the only kind sold in quantity.
	static Checkout createTransaction(const TUser& user, Kind kind, i64 amountCents, i64 quantity = 1);

	// Membership state, kept on the user row.
	static MembershipStatus refresh(TUser& user, std::string& error);
	static void               writeSubscription(TUser& user, const boost::json::object& subscription);
	static i64                unixTime(const boost::json::value* isoDate);

	static void webhook(PMFCGI& status, Payload& payload);
	// Keeps a copy of what Paddle sent, in log/paddle/ (unique per millisecond).
	static void saveLog(const std::string& body, std::string_view name);

	// Why the member's latest payment was refused (country lock); empty if it wasn't.
	static std::string lastRefusal(u64 userId);

      private:
	static bool signatureOk(const PMFCGI& status);
	static void apply(const std::string& event, const boost::json::object& data);
};
