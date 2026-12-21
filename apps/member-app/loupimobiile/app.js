const ALLOWED = ["CA", "CI", "FR", "GB", "GH", "DE", "IN", "IT", "LT", "ES", "US"];
const COUNTRIES = [
    ["CA", "Canada"],
    ["CI", "Cote D'Ivoire"],
    ["FR", "France"],
    ["GB", "England"],
    ["GH", "Ghana"],
    ["DE", "Germany"],
    ["IN", "India"],
    ["IT", "Italia"],
    ["LT", "Lithuania"],
    ["ES", "Spain"],
    ["US", "United States of America"],
    ["NG", "Nigeria"],
    ["NL", "Netherlands"],
    ["PL", "Poland"],
    ["PT", "Portugal"],
    ["ZA", "South Africa"],
    ["OTHER", "My country is not listed"]
];

const SERVICES = [
    {
        id: "istos",
        company: "Digi",
        name: "istos",
        text: "Web hosting, from shared sites to dedicated servers.",
        path: "/digittheK"
    },
    {
        id: "drive",
        company: "Tepo",
        name: "Drive",
        text: "Car rental and purchase, opened by a Loupi Club membership.",
        path: "/tepo"
    },
    {
        id: "diamoni",
        company: "Hepo",
        name: "diamoni",
        text: "Places to stay, wherever the club can reach.",
        path: "/hepo"
    }
];

const CLUB = location.hostname === "app.loupiclub.local" || location.port === "8082" ? "" : "http://app.loupiclub.local";
const root = document.getElementById("app");
let tab = "home";

function country() {
    return sessionStorage.getItem("loupi-country") || "";
}

function allowed() {
    return ALLOWED.indexOf(country()) !== -1;
}

function club(path) {
    return CLUB + path;
}

function options(selected) {
    return COUNTRIES.map(function (item) {
        const on = item[0] === selected ? " selected" : "";
        return '<option value="' + item[0] + '"' + on + ">" + item[1] + "</option>";
    }).join("");
}

function row(title, text, attrs) {
    return '<button class="row" ' + attrs + '><strong>' + title + '</strong><span>' + text + '</span></button>';
}

function drawGate(message) {
    root.innerHTML =
        '<p class="mark"><img src="loupi-logo.png" alt="Λου.π.ι"></p>' +
        '<h1>Join</h1>' +
        '<p class="lead">Membership is open in the listed countries. It unlocks Digi, Tepo and Hepo.</p>' +
        '<label for="country">Country</label>' +
        '<select id="country">' +
        '<option value="">Country</option>' +
        options("") +
        "</select>" +
        (message ? '<p class="lock">' + message + "</p>" : "") +
        '<button class="primary" id="enter" disabled>Continue</button>';

    const select = document.getElementById("country");
    const button = document.getElementById("enter");
    select.addEventListener("change", function () {
        const code = select.value;
        const open = ALLOWED.indexOf(code) !== -1;
        button.disabled = !open;
        const note = root.querySelector(".lock");
        if (code && !open) {
            if (!note) {
                button.insertAdjacentHTML("beforebegin", '<p class="lock">You can\'t join the Loupi Club from this country.</p>');
            }
        } else if (note) {
            note.remove();
        }
    });
    button.addEventListener("click", function () {
        if (ALLOWED.indexOf(select.value) === -1) {
            return;
        }
        sessionStorage.setItem("loupi-country", select.value);
        tab = "home";
        draw();
    });
}

function tabs() {
    const names = [["home", "Home"], ["services", "Services"], ["membership", "Membership"], ["account", "Account"]];
    return '<nav class="tabs">' + names.map(function (item) {
        return '<button type="button" data-tab="' + item[0] + '"' + (tab === item[0] ? ' class="is-on"' : "") + ">" + item[1] + "</button>";
    }).join("") + "</nav>";
}

function drawHome() {
    return '<p class="mark"><img src="loupi-logo.png" alt="Λου.π.ι"></p>' +
        '<h1>Where do you want to go?</h1>' +
        '<p class="lead">One membership opens every company.</p>' +
        '<div class="stack">' +
        row("Loupi Club", "Membership for the whole organization.", 'data-go="membership"') +
        SERVICES.map(function (service) {
            return row(service.company, service.name + ". " + service.text, 'data-service="' + service.id + '"');
        }).join("") +
        "</div>";
}

function drawServices() {
    return '<h1>Services</h1>' +
        '<p class="lead">Digi, Tepo and Hepo, in one subscriber app.</p>' +
        '<div class="stack">' +
        SERVICES.map(function (service) {
            return row(service.name, service.company + ". " + service.text, 'data-service="' + service.id + '"');
        }).join("") +
        "</div>";
}

function drawService(service) {
    return '<h1>' + service.name + '</h1>' +
        '<p class="lead">' + service.company + '</p>' +
        '<p class="muted">' + service.text + '</p>' +
        '<a class="primary" href="' + club(service.path) + '">Open ' + service.company + '</a>' +
        '<button class="ghost" id="back" type="button">All services</button>';
}

function drawMembership() {
    return '<h1>Membership</h1>' +
        '<p class="lead">€5 or €10, the same membership. Pay what you are willing to pay to see the project grow. If the amount is more than 1% of your salary, do not sign up.</p>' +
        '<div class="stack">' +
        '<a class="row" href="' + club("/enableSubscription") + '"><strong>Choose a plan</strong><span>Pay with Paddle.</span></a>' +
        '<a class="row" href="' + club("/checkSubscription") + '"><strong>Membership status</strong><span>See whether the subscription is active.</span></a>' +
        '<a class="row" href="' + club("/subs") + '"><strong>Subs</strong><span>Membership on the club.</span></a>' +
        '<a class="row" href="' + club("/org") + '"><strong>Org</strong><span>The organization and its companies.</span></a>' +
        "</div>";
}

function drawAccount() {
    const code = country();
    const name = (COUNTRIES.find(function (item) { return item[0] === code; }) || ["", code])[1];
    return '<h1>Account</h1>' +
        '<p class="lead">Signed in for ' + name + '.</p>' +
        '<a class="primary" href="' + club("/login") + '">Club log in</a>' +
        '<a class="ghost" href="' + club("/register") + '">Create a club account</a>' +
        '<button class="ghost" id="leave" type="button">Change country</button>';
}

function draw() {
    if (!allowed()) {
        drawGate(country() ? "You can't join the Loupi Club from this country." : "");
        return;
    }
    let body = "";
    if (tab === "services") {
        body = drawServices();
    } else if (tab === "membership") {
        body = drawMembership();
    } else if (tab === "account") {
        body = drawAccount();
    } else if (tab.indexOf("service:") === 0) {
        const service = SERVICES.find(function (item) { return item.id === tab.slice(8); });
        body = service ? drawService(service) : drawServices();
    } else {
        body = drawHome();
    }
    root.innerHTML = body + tabs();
    root.querySelectorAll("[data-tab]").forEach(function (button) {
        button.addEventListener("click", function () {
            tab = button.getAttribute("data-tab");
            draw();
        });
    });
    root.querySelectorAll("[data-go]").forEach(function (button) {
        button.addEventListener("click", function () {
            tab = button.getAttribute("data-go");
            draw();
        });
    });
    root.querySelectorAll("[data-service]").forEach(function (button) {
        button.addEventListener("click", function () {
            tab = "service:" + button.getAttribute("data-service");
            draw();
        });
    });
    const back = document.getElementById("back");
    if (back) {
        back.addEventListener("click", function () {
            tab = "services";
            draw();
        });
    }
    const leave = document.getElementById("leave");
    if (leave) {
        leave.addEventListener("click", function () {
            sessionStorage.removeItem("loupi-country");
            draw();
        });
    }
}

if ("serviceWorker" in navigator && location.protocol !== "file:") {
    navigator.serviceWorker.register("sw.js").catch(function () {});
}

draw();
