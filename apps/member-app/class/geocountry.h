#pragma once

#include "rbk/number/intTypes.h"
#include <string>

/**
 * Where a visitor's IP address is: country and network, from the DB-IP Lite
 * databases in data/geoip (script/geoip-refresh.sh keeps them current; a new
 * file is picked up without a restart).
 *
 *   auto where = GeoCountry::lookup(status.remoteIp);
 *   if (where.hosting) ... // cloud, hosting or VPN network
 *
 * IP data by DB-IP (https://db-ip.com), CC BY 4.0.
 */
class GeoCountry {
      public:
	struct Place {
		bool        found = false; // the address is in the database
		bool        local = false; // loopback or private network
		std::string country;       // ISO code, e.g. "IT"
		u32         asn = 0;
		std::string network;       // registered name of the network
		bool        hosting = false; // cloud, hosting or VPN network (geo/hosting-asns.txt or its name)
	};

	static Place lookup(const std::string& ip);
};
