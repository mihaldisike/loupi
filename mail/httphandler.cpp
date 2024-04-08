#include "httphandler.h"
#include "MailAccountManager.h"
#include "class/container.h"
#include "class/datakart.h"
#include "rbk/BoostJson/extra.h"
#include "rbk/HTTP/PMFCGI.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/QStacker/httpexception.h"

namespace bj = boost::json;

void createEmailFromForm(PMFCGI& status, Payload& payload) {
	auto decoder = parseJson(status.body);
	if (decoder.position) {
		throw HttpException(decoder.composeErrorMsg());
	}
	auto& json        = decoder.json;
	auto  containerId = QS(json.at("domainId")).toUInt();

	auto container = Container::fromId(containerId);

	auto user     = QS(json.at("user"));
	auto password = QS(json.at("password"));

	bj::object         res;
	MailAccountManager mail;
	auto               m = mail.createEmail(container, user, password);
	if (m != ErrorCode::ok) {
		res["error"]   = true;
		res["message"] = "Email Already Existent!";
	} else {
		res["error"]   = false;
		res["message"] = "Email Created";
	}

	payload.html = boost::json::serialize(res);
}

void updatePassword(PMFCGI& status, Payload& payload) {
	auto userName    = status.post.rq("userName");
	auto newPassword = status.post.rq("newPassword");
	auto domainId    = status.post.rq<uint>("domainId");

	//we need either ad admin or a user with access to that domain
	if (!dk().user->canManage(domainId)) {
		throw HttpException("The abuse has been reported");
	}
	auto container = Container::fromId(domainId);

	if (!userName.contains("@" + container.getDomain())) {
		dk().user->logout();
		throw HttpException("The abuse has been reported");
	}

	MailAccountManager mail;
	if (mail.updatePassword(container, userName, newPassword)) {
		payload.html = "Email Updated";
		return;
	}
	payload.html = "please check audit trail for error";
}
