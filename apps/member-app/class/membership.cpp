#include "membership.h"
#include "class/datakart.h"
#include "class/paddle.h"
#include "class/pageview.h"
#include "class/tuser.h"
#include "class/useraudittrail.h"
#include "config.h"
#include "function.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/minMysql/min_mysql.h"
#include <QDateTime>
#include <unistd.h>

using std::string;
extern DB* mainDB;

void enableSubscription(PMFCGI& status, Payload& payload) {
	(void)status;
	payload.setStandardHeaders();
	bool member = dk().user->isSubscriptionActive();
	if (!member && !dk().user->storedCustomerId().empty()) {
		Membership m;
		member = m.refresh(*dk().user).isActive();
	}
	if (member) {
		userAuditTrail("member opened the payment page", ErrorCode::ok);
	}

	PageView page("enableSubscription", PageView::Chrome::gate);
	page.set("SUBSCRIBED", member)
	    .set("USER_EMAIL", dk().user->getEmail().toStdString())
	    .set("MEMBERSHIP_MIN", PaddleClient::range(PaddleClient::Kind::membership).minCents / 100)
	    .set("AMOUNT_PRESETS", "5,10,100");
	PaddleClient::describe(page);
	page.render(payload);
}

MembershipStatus Membership::refresh(TUser& user) {
	state = PaddleClient::refresh(user, error);
	return state;
}

u32 Membership::nextPaymentAt(TUser& user) {
	refresh(user);
	const auto sub = user.storedSubscriptionId();
	if (conf().paddle.apiKey.empty() || sub.rfind("sub_", 0) != 0) {
		return 0;
	}
	auto call = PaddleClient::call("GET", "/subscriptions/" + sub, {});
	if (!call.ok || !call.json.is_object()) {
		error = call.error;
		state = MembershipStatus::error;
		return 0;
	}
	auto data = call.json.as_object().if_contains("data");
	if (data == nullptr || !data->is_object()) {
		state = MembershipStatus::subscriptionNotFound;
		return 0;
	}
	const auto& obj = data->as_object();
	if (auto change = obj.if_contains("scheduled_change"); change && change->is_object()) {
		if (jsonText(change->as_object().if_contains("action")) == "cancel") {
			state = MembershipStatus::rebillingNotActive;
			return 0;
		}
	}
	auto when = PaddleClient::unixTime(obj.if_contains("next_billed_at"));
	if (when <= 0) {
		state = MembershipStatus::rebillingNotActive;
		return 0;
	}
	state = MembershipStatus::active;
	return static_cast<u32>(when);
}

MembershipStatus Membership::cancel(TUser& user) {
	if (conf().paddle.apiKey.empty()) {
		error = "Paddle API key is not set.";
		return MembershipStatus::error;
	}
	refresh(user);
	const auto sub = user.storedSubscriptionId();
	if (sub.rfind("sub_", 0) != 0) {
		error = "No membership subscription found for this account.";
		return MembershipStatus::subscriptionNotFound;
	}
	auto call = PaddleClient::call("POST", "/subscriptions/" + sub + "/cancel", R"({"effective_from":"next_billing_period"})");
	if (!call.ok) {
		if (call.error.find("scheduled") != string::npos || call.error.find("cancel") != string::npos) {
			return MembershipStatus::notActive; // already cancelled
		}
		error = call.error;
		return MembershipStatus::error;
	}
	if (call.json.is_object()) {
		if (auto data = call.json.as_object().if_contains("data"); data && data->is_object()) {
			PaddleClient::writeSubscription(user, data->as_object());
		}
	}
	return MembershipStatus::notActive;
}

void Membership::expiryWatch() {
	while (true) {
		try {
			// Paid period over for two hours but still marked active: ask Paddle. A renewal
			// arrives by webhook; if none came for a day, the membership has ended.
			auto res = mainDB->queryV2("SELECT * FROM user WHERE subscriptionValidUntil < UNIX_TIMESTAMP() - 7200 AND strypeSubscriptionStatus = 'active'");
			for (auto& row : res) {
				TUser user;
				user.fromRow(row);
				Membership m;
				if (m.refresh(user).status == MembershipStatus::notActive
				    && user.getSubscriptionValidUntil() < static_cast<u64>(QDateTime::currentSecsSinceEpoch()) - 86400) {
					user.setMembershipStatus(MembershipStatus::notActive);
				}
			}
		} catch (ExceptionV2& e) {
			qCritical() << e.what();
		} catch (...) {
		}
		sleep(3600 * 12);
	}
}

MembershipStatus::MembershipStatus() {
	status = NA;
}

MembershipStatus::MembershipStatus(Status state_) {
	status = state_;
}

bool MembershipStatus::isActive() const {
	return status == active;
}

string MembershipStatus::toString() const {
	switch (status) {
	case active:
		return "Your membership is active. Welcome to the Loupi Club.";
	case userNotFound:
		return "We couldn't find a payment for your account yet.";
	case subscriptionNotFound:
		return "We couldn't find your membership payment.";
	case notActive:
	case subscriptionNotActive:
		return "Your membership isn't active.";
	case rebillingNotActive:
		return "Your membership won't renew.";
	default:
		return "We couldn't check your membership right now.";
	}
}
