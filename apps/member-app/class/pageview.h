#pragma once

#include <boost/json/object.hpp>
#include <boost/json/value.hpp>
#include <string>
#include <string_view>

class Payload;

/**
 * One HTML page: a template in pages/ plus the values every page shares.
 *
 * The constructor fills DEFAULT_HEADER, BASE_PATH and ASSET_VERSION (use it as
 * ?v={{ASSET_VERSION}} on CSS/JS links), plus the shared chrome:
 * GATE_OPEN / GATE_CLOSE for sign-up pages, PANEL_OPEN / PANEL_CLOSE for
 * member pages (pages/partials/).
 * Handlers only add their own values:
 *
 *   PageView("userPending", PageView::Chrome::gate).render(payload);
 *
 *   PageView page("userProfile", PageView::Chrome::panel);
 *   page.set("POINTS", points).render(payload);
 */
class PageView {
      public:
	enum class Chrome {
		plain, // page brings its own layout
		gate,  // sign-up shell: photo panel, logo, gate.js and club.js (pages/partials/gate_*.html)
		panel  // member panel: header, menu, main column (pages/partials/panel_*.html)
	};

	explicit PageView(std::string_view page, Chrome chrome = Chrome::plain);
	PageView(std::string_view page, boost::json::object seed, Chrome chrome = Chrome::plain);

	// Accepts anything boost::json can assign (strings, numbers, bools, json values).
	template <typename T>
	PageView& set(std::string_view key, T&& value) {
		json[key] = std::forward<T>(value);
		return *this;
	}

	boost::json::object& data();

	// Adds the no-cache headers once, then renders the template into payload.html.
	void render(Payload& payload, unsigned statusCode = 200) const;

      private:
	std::string fragment(std::string_view name) const;

	std::string         file;
	boost::json::object json;
};
