/*
 * Light / dark theme for every page. Loaded in <head> (default_header.html)
 * so the right theme is applied before first paint.
 *
 * - One saved choice: localStorage "loupi-theme".
 * - Sets both markers the stylesheets use: html[data-theme] (gpt.css) and
 *   html.light-mode (interface.css).
 * - Any element with data-theme-toggle switches the theme. Pages without one
 *   (the sign-up pages) get a floating toggle in the corner dock.
 * - Floating buttons (theme toggle, .role-switch) share one .corner-dock so
 *   they stack instead of overlapping.
 */
(function (global) {
    "use strict";

    const KEY = "loupi-theme";
    const root = document.documentElement;

    const ICONS = {
        moon: '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M21 14.5A8.5 8.5 0 0 1 9.5 3 7 7 0 1 0 21 14.5z"/></svg>',
        sun: '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/>' +
            '<path d="M12 2.5v2.2M12 19.3v2.2M4.2 4.2l1.6 1.6M18.2 18.2l1.6 1.6M2.5 12h2.2M19.3 12h2.2M4.2 19.8l1.6-1.6M18.2 5.8l1.6-1.6"/></svg>'
    };

    class Theme {
        static saved() {
            try {
                return localStorage.getItem(KEY) === "light" ? "light" : "dark";
            } catch (e) {
                return "dark";
            }
        }

        static get current() {
            return root.getAttribute("data-theme") === "light" ? "light" : "dark";
        }

        static apply(mode) {
            root.setAttribute("data-theme", mode);
            root.classList.toggle("light-mode", mode === "light");
        }

        static set(mode) {
            Theme.apply(mode);
            try {
                localStorage.setItem(KEY, mode);
            } catch (e) {}
            Theme.paint();
        }

        static toggle() {
            Theme.set(Theme.current === "light" ? "dark" : "light");
        }

        // Logo and toggle buttons follow the theme.
        static paint() {
            const light = Theme.current === "light";
            const logo = light ? "loupi-logo-black.png" : "loupi-logo-white.png";
            document.querySelectorAll(".club-mark img, #tthek_White img").forEach(function (img) {
                img.src = img.src.replace(/loupi-logo[^/]*\.png(\?.*)?$/, logo);
            });
            document.querySelectorAll("[data-theme-toggle]").forEach(function (button) {
                button.setAttribute("aria-label", light ? "Switch to dark" : "Switch to light");
                if (button.classList.contains("dock-button")) {
                    button.innerHTML = light ? ICONS.sun : ICONS.moon;
                }
            });
        }

        // Fixed bottom-right stack for floating buttons.
        static dock() {
            let dock = document.querySelector(".corner-dock");
            if (!dock) {
                dock = document.createElement("div");
                dock.className = "corner-dock";
                document.body.appendChild(dock);
            }
            return dock;
        }

        static boot() {
            const dock = Theme.dock();
            document.querySelectorAll(".role-switch").forEach(function (el) {
                dock.appendChild(el);
            });
            if (!document.querySelector("[data-theme-toggle]")) {
                const button = document.createElement("button");
                button.type = "button";
                button.className = "dock-button";
                button.setAttribute("data-theme-toggle", "");
                dock.appendChild(button);
            }
            document.querySelectorAll("[data-theme-toggle]").forEach(function (button) {
                button.addEventListener("click", Theme.toggle);
            });
            if (!dock.children.length) {
                dock.remove();
            }
            Theme.paint();
        }
    }

    Theme.apply(Theme.saved());
    global.Theme = Theme;

    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", Theme.boot);
    } else {
        Theme.boot();
    }
})(window);
