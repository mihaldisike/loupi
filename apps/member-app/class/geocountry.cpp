#include "geocountry.h"
#include <QDateTime>
#include <algorithm>
#include <boost/asio/ip/address.hpp>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <maxminddb.h>
#include <mutex>
#include <optional>
#include <set>

namespace fs = std::filesystem;
using std::string;

namespace {

const string root        = string(BasePath);
const string countryFile = root + "/data/geoip/dbip-country-lite.mmdb";
const string asnFile     = root + "/data/geoip/dbip-asn-lite.mmdb";
const string hostingFile = root + "/geo/hosting-asns.txt";

// One open database; reopened when its file changes (monthly refresh).
class Database {
      public:
	explicit Database(string path_)
	    : path(std::move(path_)) {
	}

	~Database() {
		close();
	}

	// Called with the shared lock held.
	MMDB_s* get() {
		const auto now = QDateTime::currentSecsSinceEpoch();
		if (open && now - checkedAt < 600) {
			return &db;
		}
		checkedAt = now;
		std::error_code ec;
		const auto      stamp = fs::last_write_time(path, ec);
		if (ec) {
			return open ? &db : nullptr;
		}
		if (!open || stamp != loadedStamp) {
			close();
			open        = MMDB_open(path.c_str(), MMDB_MODE_MMAP, &db) == MMDB_SUCCESS;
			loadedStamp = stamp;
		}
		return open ? &db : nullptr;
	}

      private:
	void close() {
		if (open) {
			MMDB_close(&db);
			open = false;
		}
	}

	string                   path;
	MMDB_s                   db{};
	bool                     open      = false;
	i64                      checkedAt = 0;
	fs::file_time_type       loadedStamp{};
};

std::mutex lock;
Database   countries(countryFile);
Database   networks(asnFile);

string text(MMDB_lookup_result_s& hit, const char* const* path) {
	MMDB_entry_data_s data{};
	if (MMDB_aget_value(&hit.entry, &data, path) != MMDB_SUCCESS || !data.has_data || data.type != MMDB_DATA_TYPE_UTF8_STRING) {
		return {};
	}
	return string(data.utf8_string, data.data_size);
}

u32 number(MMDB_lookup_result_s& hit, const char* const* path) {
	MMDB_entry_data_s data{};
	if (MMDB_aget_value(&hit.entry, &data, path) != MMDB_SUCCESS || !data.has_data) {
		return 0;
	}
	return data.type == MMDB_DATA_TYPE_UINT32 ? data.uint32 : data.type == MMDB_DATA_TYPE_UINT16 ? data.uint16 : 0;
}

std::optional<MMDB_lookup_result_s> find(MMDB_s* db, const string& ip) {
	if (db == nullptr) {
		return std::nullopt;
	}
	int  gaiError = 0;
	int  mmdbError = 0;
	auto hit       = MMDB_lookup_string(db, ip.c_str(), &gaiError, &mmdbError);
	if (gaiError != 0 || mmdbError != MMDB_SUCCESS || !hit.found_entry) {
		return std::nullopt;
	}
	return hit;
}

const std::set<u32>& hostingAsns() {
	static const std::set<u32> list = [] {
		std::set<u32> out;
		std::ifstream in(hostingFile);
		string        line;
		while (std::getline(in, line)) {
			line = line.substr(0, line.find('#'));
			if (auto n = std::strtoul(line.c_str(), nullptr, 10); n > 0) {
				out.insert(static_cast<u32>(n));
			}
		}
		return out;
	}();
	return list;
}

// Network names that only a provider would carry.
bool hostingName(string name) {
	std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	for (const char* word : {"hosting", "datacenter", "data center", "data centre", "colocation", "vpn", "vps", "dedicated server"}) {
		if (name.find(word) != string::npos) {
			return true;
		}
	}
	return false;
}

bool isLocal(const string& ip) {
	boost::system::error_code ec;
	const auto                addr = boost::asio::ip::make_address(ip, ec);
	if (ec) {
		return false;
	}
	if (addr.is_loopback()) {
		return true;
	}
	if (addr.is_v4()) {
		const auto b = addr.to_v4().to_bytes();
		return b[0] == 10 || (b[0] == 172 && (b[1] & 0xf0) == 16) || (b[0] == 192 && b[1] == 168) || (b[0] == 169 && b[1] == 254);
	}
	const auto v6 = addr.to_v6();
	return v6.is_link_local() || (v6.to_bytes()[0] & 0xfe) == 0xfc;
}

} // namespace

GeoCountry::Place GeoCountry::lookup(const string& ip) {
	Place place;
	place.local = isLocal(ip);
	if (place.local) {
		return place;
	}
	static const char* const countryPath[] = {"country", "iso_code", nullptr};
	static const char* const asnPath[]     = {"autonomous_system_number", nullptr};
	static const char* const orgPath[]     = {"autonomous_system_organization", nullptr};

	std::lock_guard guard(lock);
	if (auto hit = find(countries.get(), ip)) {
		place.country = text(*hit, countryPath);
		place.found   = !place.country.empty();
	}
	if (auto hit = find(networks.get(), ip)) {
		place.asn     = number(*hit, asnPath);
		place.network = text(*hit, orgPath);
	}
	place.hosting = (place.asn != 0 && hostingAsns().contains(place.asn)) || hostingName(place.network);
	return place;
}
