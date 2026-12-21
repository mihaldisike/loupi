#pragma once

#include "rbk/number/intTypes.h"
#include <boost/json/array.hpp>
#include <optional>
#include <string>

class PageView;
class TUser;

/**
 * A member asks to change country and shows a document; any manager decides
 * (Phase 7, docs/streamlining-plan.md). Approval goes through CountryLock::write.
 *
 * The app takes at most 64 KB per request, so a document arrives in pieces:
 *
 *   start(user, "FR", reason, "bill.pdf", "application/pdf", size) -> request id
 *   addPiece(user, id, offset, base64)                              -> repeated, in order
 *   finish(user, id)                                                -> waits for a manager
 *
 * Documents live in data/country-proofs/ (outside the web folder) and are only
 * served to managers. cleanup() deletes them when the period in
 * geo/document-retention.txt for the member's country has passed.
 */
class CountryRequest {
      public:
	static constexpr i64 maxBytes   = 8 * 1024 * 1024;
	static constexpr i64 pieceBytes = 40 * 1024; // raw bytes per piece; ~54 KB once in base64 JSON

	struct Started {
		u64         id = 0;
		std::string error;
	};
	static Started     start(const TUser& member, const std::string& country, const std::string& reason,
	                         const std::string& name, const std::string& type, i64 size);
	static std::string addPiece(const TUser& member, u64 id, i64 offset, const std::string& base64);
	static std::string finish(const TUser& member, u64 id);

	// Requests waiting for a manager: [{ID, EMAIL, NAME, FROM, TO, REASON, DATE, DOC_NAME, DOC_KB}].
	static boost::json::array pending();
	// Approve or reject; returns an error message, empty on success.
	static std::string decide(const TUser& manager, u64 id, bool approve, const std::string& note);

	struct Document {
		std::string path;
		std::string type;
		std::string name;
	};
	static std::optional<Document> document(const TUser& manager, u64 id);

	// REQUEST_* values for the member's Account page.
	static void describe(PageView& page, const TUser& member);

	// Deletes documents past their retention period; run daily.
	static void cleanup();
};
