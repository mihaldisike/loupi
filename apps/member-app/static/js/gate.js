// Country picker for the sign-up forms. Theme handling lives in theme.js.
(function () {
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

    // After club.js has filled the options (it boots on DOMContentLoaded and loads first).
    function buildAll() {
        document.querySelectorAll(".gpt-auth select").forEach(buildCountry);
    }
    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", buildAll);
    } else {
        buildAll();
    }
})();
