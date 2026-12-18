#include "panelfunction.h"
#include "boost/json.hpp"
#include "rbk/HTTP/PMFCGI.h"
#include <initializer_list>
#include "class/datakart.h"
#include "class/stripe.h"
#include "class/tuser.h"
#include "config.h"
#include "rbk/mustache/extra.h"

namespace bj = boost::json;
using namespace std;

std::string panelHeader() {
    //<div class="dark-light">
    //<svg viewBox="0 0 24 24" stroke="currentColor" stroke-width="1.5" fill="none" stroke-linecap="round" stroke-linejoin="round">
    //    <path d="M21 12.79A9 9 0 1111.21 3 7 7 0 0021 12.79z" /></svg>
    //    </div>
    /*
     *
                    <div class="notification">
                        <span class="notification-number">3</span>
                        <svg viewBox="0 0 24 24" fill="currentColor" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" class="feather feather-bell">
                            <path d="M18 8A6 6 0 006 8c0 7-3 9-3 9h18s-3-2-3-9M13.73 21a2 2 0 01-3.46 0" />
                        </svg>
                    </div>
*/


	static const auto html = R"(
        <div class="app">
            <div class="header">
                <div class="">
                    {{{WHITE_LOGO}}}
                </div>
                <nav class="org-switch" aria-label="Apps">
                    <a class="{{ORG_ON}}" href="/org">Org</a>
                    <a class="{{SUBS_ON}}" href="/subs">Subs</a>
                </nav>
                {{{MANAGER_MENU_HEAD}}}
                <div class="header-profile">
                    <button type="button" class="theme-switch" id="theme-switch" aria-label="Switch to light">
                        <svg class="icon-sun" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" aria-hidden="true"><circle cx="12" cy="12" r="4"/><path d="M12 3v2M12 19v2M3 12h2M19 12h2M5.6 5.6l1.4 1.4M17 17l1.4 1.4M18.4 5.6L17 7M7 17l-1.4 1.4"/></svg>
                        <svg class="icon-moon" viewBox="0 0 24 24" fill="currentColor" aria-hidden="true"><path d="M21 14.5A8.5 8.5 0 0 1 9.5 3 7 7 0 1 0 21 14.5z"/></svg>
                    </button>
                    <a class="logout" href="/login">Log out</a>
                </div>
                <script>
                (function () {
                    var button = document.getElementById("theme-switch");
                    if (!button) return;
                    function paint() {
                        var light = document.documentElement.classList.contains("light-mode");
                        button.setAttribute("aria-label", light ? "Switch to dark" : "Switch to light");
                    }
                    paint();
                    button.addEventListener("click", function () {
                        var light = document.documentElement.classList.toggle("light-mode");
                        try { localStorage.setItem("loupi-theme", light ? "light" : "dark"); } catch (e) {}
                        paint();
                    });
                })();
                </script>
                {{{ROLE_SWITCH}}}
            </div>
            <div class="wrapper">
                <div class="left-side">
                    <div class="side-wrapper">
                        <div class="side-title">Panorama</div>
                        <div class="side-menu">
                            <a class="home" href="/org">
                                <svg viewBox="0 0 512 512">
                                    <g xmlns="http://www.w3.org/2000/svg" fill="currentColor">
                                        <path d="M0 0h128v128H0zm0 0M192 0h128v128H192zm0 0M384 0h128v128H384zm0 0M0 192h128v128H0zm0 0" data-original="#bfc9d1" />
                                    </g>
                                    <path xmlns="http://www.w3.org/2000/svg" d="M192 192h128v128H192zm0 0" fill="currentColor" data-original="#82b1ff" />
                                    <path xmlns="http://www.w3.org/2000/svg" d="M384 192h128v128H384zm0 0M0 384h128v128H0zm0 0M192 384h128v128H192zm0 0M384 384h128v128H384zm0 0" fill="currentColor" data-original="#bfc9d1" />
                                </svg>
                                Organization
                            </a>
                            <a href="/subs">Subscriptions</a>
                            <!--                            <a class="equi" href="/equittheK">
                                                            {{{WHITE_LOGO}}}
                                                            Equi
                                                            <span class="notification-number updates">3</span>
                                                        </a>
                                                        <a class="digi" href="/digittheK">
                                                            {{{DIGI_LOGO}}}
                                                            Digi
                                                            <span class="notification-number updates">3</span>
                                                        </a>
                                                        <a class="tepo" href="/tepottheK">
                                                            {{{TEPO_LOGO}}}
                                                            Tepo
                                                            <span class="notification-number updates">3</span>
                                                        </a>
                                                        <a class="hepo" href="/hepottheK">
                                                            {{{HEPO_LOGO}}}
                                                            Hepo
                                                            <span class="notification-number updates">3</span>
                                                        </a>-->
                        </div>
                    </div>
                    <div class="side-wrapper">
                        <div class="side-title">Investors</div>
                        <div class="side-menu">
                            <a class="{{INVESTOR_ON}}" href="/investors">
                                <svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6"><path d="M4 10h16v3H4z"/><path d="M6 13v5M18 13v5M8 10V7h8v3"/></svg>
                                Investor seats
                            </a>
                        </div>
                    </div>
                    <div class="side-wrapper">
                        <div class="side-title">Account Profile</div>
                        <div class="side-menu">
                            <a href="/userProfile">
<svg viewBox="0 0 24 24" fill="currentColor" xmlns="http://www.w3.org/2000/svg">
  <circle cx="12" cy="8" r="4" stroke="currentColor" stroke-width="2" fill="none"/>
  <path d="M4 20C4 15.58 7.58 12 12 12C16.42 12 20 15.58 20 20" stroke="currentColor" stroke-width="2" fill="none"/>
</svg>

                                User Data
                            </a>
                        </div>
                    </div>
                </div>
                <div class="main-container">
                {{{TWO_FACTOR_NOTE}}}

	)"s;

    // hidi Breaking News
    /*<div class="main-header">
        {{{Breaking_News}}}
    </div>*/

//hidding menu userBilling finances for the mean time
 /*   <a href="/userBilling">
        <svg viewBox="0 0 24 24" fill="currentColor" xmlns="http://www.w3.org/2000/svg">
        <rect x="1" y="4" width="22" height="16" rx="2" ry="2" stroke="currentColor" stroke-width="2" fill="none"/>
        <line x1="1" y1="10" x2="23" y2="10" stroke="currentColor" stroke-width="2"/>
        <rect x="4" y="14" width="6" height="2" fill="currentColor"/>
        <rect x="12" y="14" width="6" height="2" fill="currentColor"/>
        </svg>

                Finances
        </a>
*/

	QString path;
	if (dk().status) {
		path = dk().status->url.path;
	}
	auto mark = [&](std::initializer_list<const char*> names) -> const char* {
		for (auto name : names) {
			if (path == name) {
				return "is-active";
			}
		}
		return "";
	};

	bj::object json;
	json["DIGI_LOGO"]     = digiLogo();
	json["TEPO_LOGO"]     = tepoLogo();
	json["WHITE_LOGO"]    = whiteLogo();
	json["ORG_APP_URL"]   = conf().orgAppUrl;
	json["ORG_ON"]        = mark({"index", "", "org", "digittheK", "tepo", "hepo"});
	json["SUBS_ON"]       = mark({"subs", "enableSubscription", "checkSubscription", "userBilling"});
	json["INVESTOR_ON"]   = mark({"investors"});
	json["PLUS_ICON"]     = plusIcon();
	json["WEBWINDOW"]     = webwindow();
	json["MAIL_ICON"]     = mailIcon();
	json["ADD_USER_PLUS"] = addManageUserPlus();
	json["USER_NAME"]     = dk().user->getName();
	json["ROLE_SWITCH"] = "";
	auto dutyRank = static_cast<int>(dk().user->getDuty());
	if (dk().user->isLogged() && dutyRank >= 1 && dutyRank < 7) {
		json["ROLE_SWITCH"] = R"(<a class="role-switch" href="http://app.loupiorg.local/" aria-label="Switch to team"><svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.6" aria-hidden="true"><circle cx="8" cy="9" r="2"/><circle cx="16" cy="9" r="2"/><path d="M3 18c.8-2 2.2-3 5-3s4.2 1 5 3M13 18c.6-1.6 1.8-2.5 3.5-2.5 1.4 0 2.6.6 3.5 2"/></svg></a>)";
	}
	json["TWO_FACTOR_NOTE"] = "";
	if (dk().user->isLogged() && !dk().user->isEnabled2Fa()) {
		json["TWO_FACTOR_NOTE"] = R"(<div class="twofa-nag">Two-factor sign-in is still off. Add it with a free authenticator app such as Aegis, Google Authenticator, or FreeOTP. There is no text-message charge. <a href="/verify2FA">Set it up now</a></div>)";
	}
	json["MANAGER_MENU_HEAD"] = "";

	return mustache(html, json);
}

std::string webwindow() {
	return R"(
<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" viewBox="0 0 512 512" xml:space="preserve">
<g>
	<path class="st0" d="M268.726,393.156c-2.219,1.805-4.43,3.211-6.68,4.282c-1.508,0.164-3.039,0.289-4.578,0.367v-17.813   c-3.657-3.007-7.36-6.125-11.07-9.328v27.141c-1.524-0.078-3.07-0.203-4.578-0.367c-2.234-1.07-4.446-2.477-6.656-4.282   c-7.211-5.859-13.954-15.75-19.118-28.5h23.539c-4.016-3.578-8.031-7.273-12.047-11.07h-15.374   c-1.836-6.094-3.313-12.68-4.438-19.586c-4.359-4.523-8.618-9.054-12.734-13.586c0.922,11.781,2.828,22.969,5.664,33.172h-28.297   c-7.93-12.797-12.836-27.633-13.766-43.578h27.164c-3.203-3.711-6.328-7.398-9.352-11.07h-17.812   c0.382-6.539,1.461-12.867,3.125-18.961c-3.774-5.133-7.289-10.187-10.554-15.141c-4.836,12.297-7.516,25.649-7.516,39.641   c0,59.797,48.477,108.281,108.297,108.281c13.985,0,27.352-2.687,39.618-7.515c-6.586-4.344-13.383-9.156-20.282-14.383   C270.437,391.672,269.578,392.454,268.726,393.156z M185.812,370.602c-1.906-1.89-3.71-3.89-5.422-5.946h23.851   c1.782,4.852,3.719,9.462,5.914,13.711c2.578,4.985,5.43,9.516,8.546,13.531C206.25,387.164,195.078,379.859,185.812,370.602z"/>
	<path class="st0" d="M181.226,243.359c1.476-1.718,2.969-3.406,4.586-5.007c9.282-9.282,20.485-16.594,32.961-21.329   c-5.797,7.438-10.671,16.688-14.546,27.266h-22.414c2.367,3.609,4.922,7.304,7.633,11.062h11.226   c-1.031,3.671-1.89,7.5-2.695,11.406c2.985,3.813,6.078,7.672,9.321,11.563c1.164-8.141,2.797-15.883,4.922-22.969h34.18v43.586   h-21.039c3.438,3.695,6.922,7.398,10.523,11.07h10.516v10.531c3.671,3.578,7.382,7.086,11.07,10.516v-21.047h40.922   c-0.446,15.906-2.867,30.734-6.742,43.578h-8.102c5.321,4.281,10.57,8.328,15.719,12.078c0.117-0.343,0.273-0.656,0.398-1.008   h23.828c-1.726,2.055-3.531,4.055-5.422,5.946c-1.609,1.61-3.289,3.125-5.007,4.594c4.546,2.954,8.961,5.641,13.179,8.008   c20.914-19.742,33.993-47.695,33.993-78.726c-0.016-59.805-48.493-108.289-108.29-108.289c-31.046,0-59,13.07-78.726,33.976   C175.586,234.398,178.281,238.813,181.226,243.359z M331.523,353.586h-28.328c3.656-13.172,5.867-27.914,6.297-43.578h35.781   C344.343,325.954,339.437,340.79,331.523,353.586z M331.507,255.352c7.93,12.797,12.836,27.64,13.766,43.586h-35.812   c-0.43-15.641-2.578-30.414-6.234-43.586H331.507z M318.07,238.352c1.891,1.89,3.696,3.874,5.406,5.938H299.64   c-1.781-4.852-3.734-9.469-5.914-13.703c-2.578-4.985-5.446-9.508-8.562-13.531C297.617,221.79,308.789,229.102,318.07,238.352z    M257.469,211.133c1.538,0.094,3.07,0.219,4.594,0.375c2.234,1.062,4.445,2.469,6.664,4.282c7.203,5.859,13.93,15.75,19.11,28.5   h-30.367V211.133z M257.469,255.352h34.234c3.875,12.843,6.258,27.703,6.727,43.586h-40.961V255.352z M235.164,215.79   c2.21-1.813,4.422-3.219,6.656-4.282c1.508-0.172,3.031-0.282,4.578-0.375v33.157h-30.305c1.242-3.024,2.508-5.938,3.898-8.618   C224.437,227.039,229.687,220.258,235.164,215.79z"/>
	<path class="st0" d="M150.398,242.321c14.687,26.359,40.148,58.953,72.445,91.266c32.29,32.289,64.891,57.75,91.25,72.437   c7.718,4.298,14.906,7.665,21.546,10.024c6.641,2.343,12.688,3.71,18.383,3.734c2.859,0,5.656-0.367,8.336-1.258   c2.664-0.898,5.218-2.39,7.274-4.453c2.078-2.078,3.57-4.625,4.469-7.297c0.906-2.687,1.266-5.484,1.266-8.344   c-0.016-6.031-1.563-12.484-4.172-19.562c-2.242-6.046-5.352-12.578-9.164-19.515c-2.602,5.203-5.555,10.203-8.852,14.953   c1.664,3.453,3.07,6.695,4.172,9.68c2.266,6.054,3.274,11.078,3.258,14.445c0,1.594-0.218,2.797-0.5,3.61   c-0.273,0.813-0.562,1.234-0.906,1.586c-0.343,0.321-0.758,0.618-1.578,0.914c-0.805,0.266-2.008,0.477-3.602,0.477   c-3.18,0.015-7.844-0.883-13.454-2.883c-5.594-1.992-12.133-5.031-19.304-9.015c-24.57-13.657-56.508-38.469-87.993-69.977   c-31.484-31.477-56.32-63.414-69.976-87.992c-3.977-7.172-7.016-13.703-9.008-19.313c-2.008-5.594-2.898-10.25-2.883-13.438   c0-1.594,0.203-2.797,0.485-3.602c0.289-0.82,0.578-1.226,0.906-1.57c0.359-0.351,0.773-0.64,1.594-0.922   c0.805-0.266,2.008-0.492,3.602-0.492c3.367-0.023,8.39,0.992,14.438,3.242c3,1.109,6.258,2.515,9.726,4.195   c4.75-3.297,9.742-6.242,14.946-8.867c-6.954-3.813-13.508-6.938-19.563-9.172c-7.07-2.61-13.523-4.141-19.546-4.164   c-2.859,0.008-5.656,0.367-8.336,1.274c-2.68,0.89-5.234,2.39-7.289,4.469c-2.078,2.054-3.57,4.601-4.462,7.266   c-0.898,2.687-1.258,5.484-1.273,8.343c0.015,5.703,1.39,11.75,3.742,18.391C142.726,227.414,146.102,234.602,150.398,242.321z"/>
	<path class="st0" d="M464,0H48C21.492,0,0,21.492,0,48v416c0,26.508,21.492,48,48,48h416c26.507,0,48-21.492,48-48V48   C512,21.492,490.507,0,464,0z M444.664,35c10.492,0,19,8.508,19,19s-8.508,19-19,19c-10.493,0-19-8.508-19-19   S434.171,35,444.664,35z M374.164,35c10.492,0,19,8.508,19,19s-8.508,19-19,19c-10.493,0-19-8.508-19-19S363.671,35,374.164,35z    M303.664,35c10.492,0,19,8.508,19,19s-8.508,19-19,19c-10.493,0-19-8.508-19-19S293.171,35,303.664,35z M472,464   c0,4.406-3.586,8-8,8H48c-4.414,0-8-3.594-8-8V104h432V464z"/>
</g>
</svg>
)";
}

std::string mailIcon() {
	return R"(
<svg viewBox="0 0 24 24" xmlns="http://www.w3.org/2000/svg">
				<path d="M22,5V9L12,13,2,9V5A1,1,0,0,1,3,4H21A1,1,0,0,1,22,5ZM2,11.154V19a1,1,0,0,0,1,1H21a1,1,0,0,0,1-1V11.154l-10,4Z"/>
</svg>
)";
}

std::string digiLogo() {
	return {};
}

std::string tepoLogo() {
	return {};
}

std::string hepoLogo() {
	return {};
}

std::string whiteLogo() {
	return R"EOD(<p class="club-mark" id="tthek_White"><img src="/img/loupi-logo.png" alt="Λου.π.ι"></p>)EOD";
}

std::string plusIcon() {
	return R"(
<svg id="PLUS" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 100 100">
    <path class="cls-3" d="m66.33,33.67v-17.33c0-9.02-7.31-16.33-16.33-16.33h0c-9.02,0-16.33,7.31-16.33,16.33v17.33h-17.33C7.31,33.67,0,40.98,0,50h0c0,9.02,7.31,16.33,16.33,16.33h17.33v17.33c0,9.02,7.31,16.33,16.33,16.33h0c9.02,0,16.33-7.31,16.33-16.33v-17.33h17.33c9.02,0,16.33-7.31,16.33-16.33h0c0-9.02-7.31-16.33-16.33-16.33h-17.33Z"/>
</svg>
)";
}

std::string cogsIcon() {
	return R"(
<svg version="1.1" xmlns="http://www.w3.org/2000/svg" viewBox="0 0 512 512" xmlns:xlink="http://www.w3.org/1999/xlink" enable-background="new 0 0 512 512">
	<g>
		<g>
			<g>
				<g>
					<path d="m301.9,501h-91.7c-11.3,0-20.4-9.1-20.4-20.4v-34.7c-7.2-2.5-14.2-5.4-21.1-8.8l-24.6,24.6c-8,8-20.9,8-28.9,0l-64.8-64.8c-8-8-8-20.9 0-28.9l24.6-24.6c-3.3-6.9-6.3-13.9-8.8-21.1h-34.8c-11.3,0-20.4-9.1-20.4-20.4v-91.7c0-11.3 9.1-20.4 20.4-20.4h34.7c2.5-7.2 5.4-14.2 8.8-21.1l-24.5-24.7c-8-8-8-20.9 0-28.9l64.8-64.8c8-8 20.9-8 28.9,0l24.6,24.6c6.9-3.3 13.9-6.3 21.1-8.8v-34.7c0-11.3 9.1-20.4 20.4-20.4h91.7c11.3,0 20.4,9.1 20.4,20.4v34.7c7.2,2.5 14.2,5.4 21.1,8.8l24.6-24.5c8-8 20.9-8 28.9,0l64.8,64.8c3.8,3.8 6,9 6,14.4 0,5.4-2.2,10.6-6,14.4l-24.6,24.6c3.3,6.9 6.3,13.9 8.8,21.1h34.7c11.3,0 20.4,9.1 20.4,20.4v91.7c0,11.3-9.1,20.4-20.4,20.4h-34.7c-2.5,7.2-5.4,14.2-8.8,21.1l24.6,24.6c3.8,3.8 6,9 6,14.4 0,5.4-2.2,10.6-6,14.4l-64.8,64.8c-8,8-20.9,8-28.9,0l-24.6-24.6c-6.9,3.3-13.9,6.3-21.1,8.8v34.7c5.68434e-14,11.5-9.2,20.6-20.4,20.6zm-71.3-40.8h50.8v-29.4c0-9.3 6.3-17.4 15.3-19.8 14-3.7 27.5-9.3 40.1-16.7 8-4.7 18.2-3.4 24.7,3.2l20.8,20.8 35.9-35.9-20.8-20.8c-6.6-6.6-7.9-16.7-3.2-24.8 7.4-12.6 13-26.1 16.7-40.1 2.3-9 10.5-15.2 19.7-15.2h29.4v-50.8h-29.4c-9.3,0-17.4-6.3-19.7-15.2-3.7-14-9.3-27.5-16.7-40.1-4.7-8-3.4-18.2 3.2-24.7l20.8-20.8-35.9-35.9-20.8,20.8c-6.6,6.6-16.7,7.9-24.7,3.2-12.6-7.4-26.1-13-40.1-16.7-9-2.4-15.3-10.5-15.3-19.8v-29.7h-50.8v29.4c0,9.3-6.3,17.4-15.3,19.8-14,3.7-27.5,9.3-40.1,16.7-8,4.7-18.2,3.4-24.7-3.2l-20.8-20.8-35.9,35.9 20.8,20.8c6.6,6.6 7.9,16.7 3.2,24.7-7.4,12.6-13,26.1-16.7,40.1-2.4,9-10.5,15.3-19.8,15.3h-29.4v50.8h29.4c9.3,0 17.4,6.3 19.8,15.3 3.7,14 9.3,27.5 16.7,40.1 4.7,8 3.4,18.2-3.2,24.7l-20.8,20.8 35.9,35.9 20.8-20.8c6.6-6.6 16.8-7.9 24.7-3.2 12.6,7.4 26.1,13 40.1,16.7 9,2.4 15.3,10.5 15.3,19.8v29.6z"/>
				</g>
				<g>
					<path d="m256,376.2c-66.3,0-120.2-53.9-120.2-120.2s53.9-120.2 120.2-120.2 120.3,53.9 120.3,120.2-54,120.2-120.3,120.2zm0-199.6c-43.8,0-79.4,35.6-79.4,79.4s35.6,79.4 79.4,79.4c43.8,0 79.4-35.6 79.4-79.4s-35.6-79.4-79.4-79.4z"/>
				</g>
			</g>
		</g>
	</g>
</svg>
)";
}

std::string addManageUserPlus() {
	if (dk().user->can(Action::manageStaff)) {
		return R"(
    <div class="three adds">
        <a href="/users/manage" title="Add New User">
            <svg data-name="Layer 1" id="Layer_1" viewBox="0 0 32 32" xmlns="http://www.w3.org/2000/svg">
            <defs>
            <style>
             .cls-1,.cls-2{
              fill:none;
              stroke-linecap:round;
              stroke-linejoin:round;
              stroke-width:2px;
          }
          .cls-1{
          stroke:#fff;
          }
          .cls-2{
          stroke:#76b8ff;
          }
            </style>
            </defs>
            <title/>
            <circle class="cls-1" cx="19.92" cy="7.94" r="4.03"/>
            <path class="cls-2" d="M15.22,16h1.21a4.36,4.36,0,0,0-4.24-3.36H6.37a4.37,4.37,0,0,0,0,8.74H9.84A5.38,5.38,0,0,1,15.22,16Z"/>
            <path class="cls-2" d="M9.28,9.73A2.92,2.92,0,1,0,6.37,6.82,2.91,2.91,0,0,0,9.28,9.73Z"/><rect class="cls-1" height="12.1" rx="5.38" ry="5.38" width="20.16" x="9.84" y="16"/>
            </svg>
        </a>
    </div>
)";
	}
	return "";
}

std::string digiProducts() {

	//foreach products make query and display details
	return R"EOD(

        <div class="content-section">
            <div class="content-section-title">Services Available</div>
            <ul>
                <li class="product">
                    <div class="products">
                        {{{DIGI_LOGO}}}
                        {{{Project_Name}}}Project Name
                    </div>
                    <span class="status">
                        <span class="status-circle green"></span>
                        {{{Project_Short_Description}}}Subscribed</span>
                    <div class="button-wrapper">
                        <a href="{{{webpage}}}"><button class="content-button open">Visit Webpage</button></a>
                    </div>
                </li>
            </ul>
        </div>

)EOD";
}
