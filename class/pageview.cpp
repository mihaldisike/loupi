#include "pageview.h"
#include "class/panelfunction.h"
#include "config.h"
#include "function.h"
#include "rbk/HTTP/Payload.h"
#include "rbk/mustache/extra.h"
#include <filesystem>

PageView::PageView(std::string_view page, Chrome chrome)
    : PageView(page, boost::json::object{}, chrome) {
}

PageView::PageView(std::string_view page, boost::json::object seed, Chrome chrome)
    : file("pages/" + std::string(page) + ".html"),
      json(std::move(seed)) {
	json["DEFAULT_HEADER"] = defaultHeader();
	json["BASE_PATH"]      = conf().http.basePath;
	json["ASSET_VERSION"]  = assetVersion();
	switch (chrome) {
	case Chrome::gate:
		json["GATE_OPEN"]  = fragment("gate_open");
		json["GATE_CLOSE"] = fragment("gate_close");
		break;
	case Chrome::panel:
		for (auto& [key, value] : panelContext()) {
			json[key] = value;
		}
		json["PANEL_OPEN"]  = fragment("panel_open");
		json["PANEL_CLOSE"] = fragment("panel_close");
		break;
	case Chrome::plain:
		break;
	}
}

// Shared markup in pages/partials/, rendered with the page's base values.
std::string PageView::fragment(std::string_view name) const {
	return mustache(std::filesystem::path("pages/partials/" + std::string(name) + ".html"), json);
}

boost::json::object& PageView::data() {
	return json;
}

void PageView::render(Payload& payload, unsigned statusCode) const {
	if (!payload.headers.contains("Pragma")) {
		payload.setStandardHeaders();
	}
	payload.statusCode = statusCode;
	payload.html       = mustache(std::filesystem::path(file), json);
}
