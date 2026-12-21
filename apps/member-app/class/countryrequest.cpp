#include "countryrequest.h"
#include "class/ErrorCode.h"
#include "class/countrylock.h"
#include "class/pageview.h"
#include "class/tuser.h"
#include "function.h"
#include "class/useraudittrail.h"
#include "rbk/fmtExtra/includeMe.h"
#include "rbk/minMysql/min_mysql.h"
#include "rbk/minMysql/sqlcomposer.h"
#include <QByteArray>
#include <QDateTime>
#include <QRandomGenerator>
#include <boost/json.hpp>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>

extern DB* mainDB;

namespace bj = boost::json;
namespace fs = std::filesystem;
using std::string;

namespace {

constexpr const char* table      = "country_change_request";
const string          folder     = string(BasePath) + "/data/country-proofs/";
const string          retainFile = string(BasePath) + "/geo/document-retention.txt";
constexpr i64         staleAfter = 3600; // an upload left unfinished for an hour is closed

i64 now() {
	return QDateTime::currentSecsSinceEpoch();
}

// Accepted documents and the bytes each one must start with.
const std::map<string, std::pair<string, string>>& kinds() {
	static const std::map<string, std::pair<string, string>> list = {
	    {"image/jpeg", {"jpg", string("\xFF\xD8\xFF", 3)}},
	    {"image/png", {"png", string("\x89PNG", 4)}},
	    {"application/pdf", {"pdf", "%PDF"}},
	};
	return list;
}

sqlRow row(u64 id) {
	return mainDB->queryCacheLine2(F("SELECT * FROM {} WHERE id = {}", table, id), 0, false);
}

void update(u64 id, const std::initializer_list<std::pair<const char*, string>>& fields) {
	SqlComposer sql(mainDB);
	sql.setTable(table);
	for (const auto& [key, value] : fields) {
		sql.push(key, value);
	}
	sql.where->push("id", id);
	mainDB->query(sql.composeUpdate());
}

void removeFile(const string& file) {
	if (!file.empty()) {
		std::error_code ec;
		fs::remove(folder + file, ec);
	}
}

// Close uploads the member never finished, so they don't block a new request.
void closeStale(u64 userId) {
	for (auto& r : mainDB->query(F("SELECT id, document_file FROM {} WHERE user_id = {} AND status = 'uploading' AND created_at < {}", table, userId, now() - staleAfter))) {
		removeFile(r.rq<string>("document_file"));
		update(r.rq<u64>("id"), {{"status", "rejected"}, {"decision_note", "Upload not finished."}, {"decided_at", std::to_string(now())}});
	}
}

// Rows of the member's own request that is still being uploaded.
sqlRow uploading(const TUser& member, u64 id) {
	auto r = row(id);
	if (r.empty() || r.rq<u64>("user_id") != member.getId() || r.rq<string>("status") != "uploading") {
		return {};
	}
	return r;
}

i64 fileSize(const string& file) {
	std::error_code ec;
	auto            size = fs::file_size(folder + file, ec);
	return ec ? -1 : static_cast<i64>(size);
}

// Days to keep documents per country; "keep" (or no line) means keep.
std::map<string, i64> retention() {
	std::map<string, i64> out;
	std::ifstream         in(retainFile);
	string                code;
	string                value;
	string                line;
	while (std::getline(in, line)) {
		line = line.substr(0, line.find('#'));
		std::istringstream words(line);
		if (words >> code >> value && value != "keep") {
			if (auto days = std::strtoll(value.c_str(), nullptr, 10); days > 0) {
				out[code] = days;
			}
		}
	}
	return out;
}

} // namespace

CountryRequest::Started CountryRequest::start(const TUser& member, const string& country, const string& reason,
                                              const string& name, const string& type, i64 size) {
	Started out;
	closeStale(member.getId());
	if (!mainDB->queryCacheLine2(F("SELECT id FROM {} WHERE user_id = {} AND status IN ('uploading', 'pending')", table, member.getId()), 0, false).empty()) {
		out.error = "You already have a country change request waiting.";
		return out;
	}
	if (!CountryLock::isAllowed(country)) {
		out.error = "That country is not on the allowed list.";
		return out;
	}
	if (country == member.getCountry()) {
		out.error = "That is already your country.";
		return out;
	}
	if (reason.size() < 10 || reason.size() > 1000) {
		out.error = "Tell us why in 10 to 1000 characters.";
		return out;
	}
	const auto kind = kinds().find(type);
	if (kind == kinds().end()) {
		out.error = "Send a photo (JPEG or PNG) or a PDF.";
		return out;
	}
	if (size <= 0 || size > maxBytes) {
		out.error = "The document can be at most 8 MB.";
		return out;
	}

	SqlComposer insert(mainDB);
	insert.setTable(table);
	insert.push("user_id", member.getId());
	insert.push("from_country", member.getCountry());
	insert.push("to_country", country);
	insert.push("reason", reason);
	insert.push("document_name", fs::path(name).filename().string().substr(0, 200));
	insert.push("document_type", type);
	insert.push("document_size", size);
	insert.push("created_at", now());
	mainDB->query(insert.composeInsert());
	out.id = mainDB->lastId();

	// Unguessable file name; the folder is never served directly.
	const auto file = F("{}-{:016x}.{}", out.id, QRandomGenerator::system()->generate64(), kind->second.first);
	fs::create_directories(folder);
	std::ofstream(folder + file, std::ios::binary | std::ios::trunc);
	update(out.id, {{"document_file", file}});
	return out;
}

string CountryRequest::addPiece(const TUser& member, u64 id, i64 offset, const string& base64) {
	auto r = uploading(member, id);
	if (r.empty()) {
		return "This upload is no longer open. Start again.";
	}
	const auto file  = r.rq<string>("document_file");
	const auto result = QByteArray::fromBase64Encoding(QByteArray::fromStdString(base64), QByteArray::AbortOnBase64DecodingErrors);
	const auto bytes  = &result.decoded;
	if (!result || bytes->isEmpty() || bytes->size() > pieceBytes) {
		return "A piece of the document was damaged. Start again.";
	}
	if (fileSize(file) != offset || offset + bytes->size() > r.rq<i64>("document_size")) {
		return "Pieces arrived out of order. Start again.";
	}
	std::ofstream out(folder + file, std::ios::binary | std::ios::app);
	out.write(bytes->constData(), bytes->size());
	return out ? string() : "The document could not be saved.";
}

string CountryRequest::finish(const TUser& member, u64 id) {
	auto r = uploading(member, id);
	if (r.empty()) {
		return "This upload is no longer open. Start again.";
	}
	const auto file = r.rq<string>("document_file");
	if (fileSize(file) != r.rq<i64>("document_size")) {
		return "The document didn't arrive completely. Start again.";
	}
	// The file must really be what it says it is.
	const auto& signature = kinds().at(r.rq<string>("document_type")).second;
	string      head(signature.size(), '\0');
	std::ifstream(folder + file, std::ios::binary).read(head.data(), static_cast<std::streamsize>(head.size()));
	if (head != signature) {
		removeFile(file);
		update(id, {{"status", "rejected"}, {"decision_note", "The file was not a valid photo or PDF."}, {"decided_at", std::to_string(now())}});
		return "That file is not a valid photo or PDF.";
	}
	update(id, {{"status", "pending"}});
	member.auditTrail(F("asked to change country {} -> {} (request {})", r.rq<string>("from_country"), r.rq<string>("to_country"), id), ErrorCode::ok);
	return {};
}

bj::array CountryRequest::pending() {
	bj::array out;
	for (auto& r : mainDB->query(F("SELECT r.*, u.email, u.name, u.surname FROM {} r JOIN user u ON u.id = r.user_id WHERE r.status = 'pending' ORDER BY r.id", table))) {
		bj::object item;
		item["ID"]       = r.rq<u64>("id");
		item["EMAIL"]    = r.rq<string>("email");
		item["NAME"]     = r.rq<string>("name") + " " + r.rq<string>("surname");
		item["FROM"]     = r.rq<string>("from_country");
		item["TO"]       = r.rq<string>("to_country");
		item["REASON"]   = r.rq<string>("reason");
		item["DATE"]     = day(r.rq<i64>("created_at"));
		item["DOC_NAME"] = r.rq<string>("document_name");
		item["DOC_KB"]   = (r.rq<i64>("document_size") + 1023) / 1024;
		out.push_back(std::move(item));
	}
	return out;
}

string CountryRequest::decide(const TUser& manager, u64 id, bool approve, const string& note) {
	if (!manager.can(Action::manageUser)) {
		manager.auditTrail(F("tried to decide country request {}", id), ErrorCode::privilegeError);
		return "Only managers can decide country change requests.";
	}
	auto r = row(id);
	if (r.empty() || r.rq<string>("status") != "pending") {
		return "This request is no longer waiting for a decision.";
	}
	if (!approve && note.size() < 5) {
		return "Say why the request is rejected.";
	}
	const auto memberId = r.rq<u64>("user_id");
	const auto to       = r.rq<string>("to_country");
	if (memberId == manager.getId()) {
		return "Another manager has to decide your own request.";
	}
	if (TUser member; approve && (member.loadFromId(memberId) != ErrorCode::ok || member.getCountry() != r.rq<string>("from_country"))) {
		return "The member's country changed since the request; ask them to send a new one.";
	}
	if (approve) {
		CountryLock::write(memberId, to);
	}
	update(id, {{"status", approve ? "approved" : "rejected"},
	            {"decided_at", std::to_string(now())},
	            {"decided_by", std::to_string(manager.getId())},
	            {"decision_note", note.substr(0, 1000)}});
	manager.auditTrail(F("{} country change request {} for user {} ({} -> {}){}", approve ? "approved" : "rejected", id, memberId,
	                     r.rq<string>("from_country"), to, note.empty() ? "" : ": " + note),
	                   ErrorCode::ok);
	return {};
}

std::optional<CountryRequest::Document> CountryRequest::document(const TUser& manager, u64 id) {
	if (!manager.can(Action::manageUser)) {
		return std::nullopt;
	}
	auto r = row(id);
	if (r.empty() || r.rq<string>("document_file").empty() || r.rq<i64>("document_deleted_at") != 0) {
		return std::nullopt;
	}
	Document doc{folder + r.rq<string>("document_file"), r.rq<string>("document_type"), r.rq<string>("document_name")};
	if (!fs::exists(doc.path)) {
		return std::nullopt;
	}
	manager.auditTrail(F("viewed the document of country request {}", id), ErrorCode::ok);
	return doc;
}

void CountryRequest::describe(PageView& page, const TUser& member) {
	closeStale(member.getId());
	auto last = mainDB->queryCacheLine2(F("SELECT * FROM {} WHERE user_id = {} AND status <> 'uploading' ORDER BY id DESC LIMIT 1", table, member.getId()), 0, false);
	const bool waiting = !last.empty() && last.rq<string>("status") == "pending";
	page.set("COUNTRY", member.getCountry())
	    .set("ALLOWED_COUNTRIES", CountryLock::allowedList())
	    .set("REQUEST_WAITING", waiting)
	    .set("REQUEST_MAX_MB", maxBytes / (1024 * 1024));
	if (last.empty()) {
		return;
	}
	page.set("REQUEST_TO", last.rq<string>("to_country"))
	    .set("REQUEST_DATE", day(last.rq<i64>("created_at")))
	    .set("REQUEST_APPROVED", last.rq<string>("status") == "approved")
	    .set("REQUEST_REJECTED", last.rq<string>("status") == "rejected")
	    .set("REQUEST_NOTE", last.rq<string>("decision_note"));
}

void CountryRequest::cleanup() {
	const auto days = retention();
	// Uploads abandoned for a day.
	for (auto& r : mainDB->query(F("SELECT id, document_file FROM {} WHERE status = 'uploading' AND created_at < {}", table, now() - 86400))) {
		removeFile(r.rq<string>("document_file"));
		update(r.rq<u64>("id"), {{"status", "rejected"}, {"decision_note", "Upload not finished."}, {"decided_at", std::to_string(now())}});
	}
	if (days.empty()) {
		return; // every country is set to "keep"
	}
	// Decided requests: the period of the country the member lives in after the decision.
	for (auto& r : mainDB->query(F("SELECT id, status, from_country, to_country, decided_at, document_file FROM {} WHERE status IN ('approved', 'rejected') AND document_deleted_at = 0 AND document_file <> ''", table))) {
		const auto country = r.rq<string>("status") == "approved" ? r.rq<string>("to_country") : r.rq<string>("from_country");
		const auto period  = days.find(country);
		if (period == days.end() || r.rq<i64>("decided_at") + period->second * 86400 > now()) {
			continue;
		}
		removeFile(r.rq<string>("document_file"));
		update(r.rq<u64>("id"), {{"document_deleted_at", std::to_string(now())}});
	}
}
