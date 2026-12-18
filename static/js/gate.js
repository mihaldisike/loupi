(function () {
    var root = document.documentElement;
    var saved = localStorage.getItem("loupi-theme");
    root.setAttribute("data-theme", saved === "light" ? "light" : "dark");

    function buildCountry(select) {
        if (select.dataset.ready) {
            return;
        }
        select.dataset.ready = "1";
        select.classList.add("country-native");
        var wrap = document.createElement("div");
        wrap.className = "country-pick";
        select.parentNode.insertBefore(wrap, select);
        wrap.appendChild(select);

        var face = document.createElement("button");
        face.type = "button";
        face.className = "country-face";
        face.setAttribute("aria-haspopup", "listbox");
        face.setAttribute("aria-expanded", "false");

        var menu = document.createElement("div");
        menu.className = "country-menu";
        menu.hidden = true;

        var search = document.createElement("input");
        search.type = "search";
        search.className = "country-search";
        search.placeholder = "Search";
        search.setAttribute("aria-label", "Search countries");

        var list = document.createElement("ul");
        list.className = "country-list";
        list.setAttribute("role", "listbox");

        var none = document.createElement("p");
        none.className = "country-empty";
        none.hidden = true;
        none.textContent = "No country matches.";

        Array.prototype.forEach.call(select.options, function (opt) {
            if (!opt.value) {
                return;
            }
            var item = document.createElement("li");
            item.setAttribute("role", "option");
            item.dataset.value = opt.value;
            item.textContent = opt.textContent;
            item.addEventListener("mousedown", function (event) {
                event.preventDefault();
                select.value = opt.value;
                select.dispatchEvent(new Event("change", { bubbles: true }));
                paint();
                close();
            });
            list.appendChild(item);
        });

        search.addEventListener("input", function () {
            var query = search.value.trim().toLowerCase();
            var shown = 0;
            Array.prototype.forEach.call(list.children, function (item) {
                var match = !query || item.textContent.toLowerCase().indexOf(query) !== -1;
                item.classList.toggle("is-hidden", !match);
                if (match) {
                    shown += 1;
                }
            });
            none.hidden = shown > 0;
        });
        search.addEventListener("keydown", function (event) {
            if (event.key === "Escape") {
                close();
            }
        });

        function paint() {
            var opt = select.options[select.selectedIndex];
            var empty = !select.value;
            face.textContent = opt ? opt.textContent : "Country";
            face.classList.toggle("is-empty", empty);
            Array.prototype.forEach.call(list.children, function (item) {
                item.classList.toggle("is-on", item.dataset.value === select.value);
            });
        }

        function close() {
            menu.hidden = true;
            face.setAttribute("aria-expanded", "false");
            search.value = "";
            search.dispatchEvent(new Event("input"));
        }

        function openMenu() {
            document.querySelectorAll(".country-menu").forEach(function (other) {
                other.hidden = true;
            });
            menu.hidden = false;
            face.setAttribute("aria-expanded", "true");
            search.focus();
        }

        face.addEventListener("click", function () {
            if (menu.hidden) {
                openMenu();
            } else {
                close();
            }
        });

        document.addEventListener("click", function (event) {
            if (!wrap.contains(event.target)) {
                close();
            }
        });

        select.addEventListener("change", paint);
        menu.appendChild(search);
        menu.appendChild(list);
        menu.appendChild(none);
        wrap.appendChild(face);
        wrap.appendChild(menu);
        paint();
    }

    document.querySelectorAll(".gpt-auth select").forEach(buildCountry);

    function paintLogo() {
        var light = root.getAttribute("data-theme") === "light";
        var file = light ? "loupi-logo-black.png" : "loupi-logo-white.png";
        document.querySelectorAll(".club-mark img, #tthek_White img").forEach(function (img) {
            img.src = img.src.replace(/loupi-logo[^/]*\.png(\?.*)?$/, file);
        });
    }

    paintLogo();

    var moon = '<svg viewBox="0 0 24 24" aria-hidden="true"><path d="M21 14.5A8.5 8.5 0 0 1 9.5 3 7 7 0 1 0 21 14.5z"/></svg>';
    var sun = '<svg viewBox="0 0 24 24" aria-hidden="true"><circle cx="12" cy="12" r="4"/>' +
        '<path d="M12 2.5v2.2M12 19.3v2.2M4.2 4.2l1.6 1.6M18.2 18.2l1.6 1.6M2.5 12h2.2M19.3 12h2.2M4.2 19.8l1.6-1.6M18.2 5.8l1.6-1.6"/></svg>';
    var theme = document.createElement("button");
    theme.type = "button";
    theme.className = "theme-switch";

    function paintTheme() {
        var light = root.getAttribute("data-theme") === "light";
        theme.setAttribute("aria-label", light ? "Switch to dark" : "Switch to light");
        theme.innerHTML = light ? sun : moon;
    }

    theme.addEventListener("click", function () {
        var next = root.getAttribute("data-theme") === "light" ? "dark" : "light";
        root.setAttribute("data-theme", next);
        localStorage.setItem("loupi-theme", next);
        paintLogo();
        paintTheme();
    });
    paintTheme();
    document.body.appendChild(theme);
})();
