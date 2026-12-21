/*
 * Shared behaviour for every page (sign-up and member panel).
 *
 * A page opts in by marking an element with data-club="<name>"; the matching
 * class below is created with that element. Page-specific values travel in
 * data-* attributes, so pages carry no inline scripts.
 */
(function (global) {
    "use strict";

    // Inline status line under a form: info, ok or error.
    class Notice {
        constructor(el) {
            this.el = el;
        }

        show(text, tone) {
            if (!this.el) {
                return;
            }
            this.el.textContent = text;
            this.el.dataset.tone = tone || "info";
            this.el.hidden = false;
        }

        hide() {
            if (this.el) {
                this.el.hidden = true;
            }
        }
    }

    // Small fetch wrapper: same-origin cookies, readable errors.
    class Api {
        static async text(url, options) {
            const response = await fetch(url, Object.assign({ credentials: "same-origin" }, options));
            const body = await response.text();
            if (!response.ok) {
                throw new Error(body || "The server didn't answer.");
            }
            return body;
        }

        static async json(url, data) {
            const body = await Api.text(url, {
                method: "POST",
                headers: { "Content-Type": "application/json" },
                body: JSON.stringify(data)
            });
            return JSON.parse(body);
        }

        // POST as a classic form (for handlers that read status.post).
        static async form(url, data) {
            return JSON.parse(await Api.text(url, { method: "POST", body: new URLSearchParams(data) }));
        }

        static async get(url, params) {
            const query = params ? "?" + new URLSearchParams(params) : "";
            return JSON.parse(await Api.text(url + query));
        }
    }

    // Country codes shown as names, e.g. "IT" -> "Italy (IT)".
    class Countries {
        static label(code) {
            try {
                return new Intl.DisplayNames(["en"], { type: "region" }).of(code) + " (" + code + ")";
            } catch (error) {
                return code;
            }
        }

        // Every [data-country-name="IT"] shows the name.
        static fill(root) {
            root.querySelectorAll("[data-country-name]").forEach((el) => (el.textContent = Countries.label(el.dataset.countryName)));
        }

        // A select from data-countries="CA,CI,..." (minus data-skip).
        static options(select) {
            const codes = (select.dataset.countries || "").split(",").filter((code) => code && code !== select.dataset.skip);
            select.replaceChildren(...codes.map((code) => new Option(Countries.label(code), code)));
        }
    }

    // Base for every page controller: root element, helpers, busy state.
    class Controller {
        constructor(root) {
            this.root = root;
            this.data = root.dataset;
            this.notice = new Notice(root.querySelector("[data-notice]"));
        }

        find(selector) {
            return this.root.querySelector(selector);
        }

        findAll(selector) {
            return Array.prototype.slice.call(this.root.querySelectorAll(selector));
        }

        static filled(value) {
            return !!value && value.indexOf("{" + "{") !== 0;
        }

        async busy(button, label, work) {
            const idle = button.textContent;
            button.disabled = true;
            button.textContent = label;
            try {
                return await work();
            } finally {
                button.disabled = false;
                button.textContent = idle;
            }
        }
    }

    // Whole-number chooser built from data-* on a [data-amount-picker] placeholder:
    // preset buttons (data-presets="5,10,100") plus a custom field.
    //   data-min / data-max   allowed range (max optional)
    //   data-prefix           shown before each preset, "€" by default ("" for counts)
    //   data-note             fixed note under each preset, or
    //   data-each             unit price: the note shows the preset's total in euros
    class AmountPicker {
        constructor(el) {
            this.min = Number(el.dataset.min || 1);
            this.max = el.dataset.max ? Number(el.dataset.max) : Infinity;
            this.value = null;
            const prefix = el.dataset.prefix === undefined ? "€" : el.dataset.prefix;
            this.prefix = prefix;
            const each = Number(String(el.dataset.each || "").replace(/,/g, ""));
            const noteFor = (n) => (each > 0 ? "€" + (n * each).toLocaleString("en-GB") : el.dataset.note || "");

            const group = document.createElement("div");
            group.className = "gpt-plans gpt-plans-3";
            group.setAttribute("role", "group");
            group.setAttribute("aria-label", el.dataset.label || "Amount");
            this.presets = (el.dataset.presets || "").split(",").map(Number).filter((n) => n > 0 && n <= this.max).map((n) => {
                const button = document.createElement("button");
                button.type = "button";
                button.className = "gpt-plan";
                button.dataset.amount = String(n);
                button.setAttribute("aria-pressed", "false");
                const price = document.createElement("span");
                price.className = "gpt-plan-price";
                price.textContent = prefix + n;
                const note = document.createElement("span");
                note.className = "gpt-plan-note";
                note.textContent = noteFor(n);
                button.append(price, note);
                button.addEventListener("click", () => this.choose(button));
                group.append(button);
                return button;
            });

            const label = document.createElement("label");
            label.className = "gpt-amount";
            label.textContent = el.dataset.customLabel || "Other amount";
            this.custom = document.createElement("input");
            Object.assign(this.custom, { type: "number", min: String(this.min), step: "1", inputMode: "numeric", placeholder: prefix || "#" });
            if (Number.isFinite(this.max)) {
                this.custom.max = String(this.max);
            }
            this.custom.addEventListener("input", () => this.choose(null));
            label.append(this.custom);

            el.replaceChildren(group, label);
        }

        choose(button) {
            this.presets.forEach((b) => b.setAttribute("aria-pressed", String(b === button)));
            if (button) {
                this.custom.value = "";
            }
            this.value = button ? Number(button.dataset.amount) : null;
        }

        amount() {
            return this.custom.value !== "" ? Number(this.custom.value) : this.value;
        }

        valid(amount) {
            return Number.isInteger(amount) && amount >= this.min && amount <= this.max;
        }

        // What to tell the member when valid() fails.
        rule() {
            const unit = this.prefix === "" ? "" : "€";
            return Number.isFinite(this.max)
                ? "Choose a whole number from " + unit + this.min + " to " + unit + this.max + "."
                : "Choose an amount of at least " + unit + this.min + ", in whole euros.";
        }
    }

    // Payment page: each [data-pay] form asks the server for a Paddle
    // transaction at the chosen amount, then opens checkout for it.
    class PaddleCheckout extends Controller {
        constructor(root) {
            super(root);
            this.started = false;
            this.order = null;

            const forms = this.findAll("[data-pay]");
            const ready = typeof global.Paddle !== "undefined" && Controller.filled(this.data.paddleToken) && this.data.paddleReady === "true";
            forms.forEach((form) => {
                // Each form reports next to its own button.
                const order = {
                    kind: form.dataset.pay,
                    field: form.dataset.field || "amount",
                    thanks: form.dataset.thanks || "Thank you.",
                    picker: new AmountPicker(form.querySelector("[data-amount-picker]")),
                    submit: form.querySelector("[type=submit]"),
                    notice: new Notice(form.querySelector("[data-notice]"))
                };
                if (!ready) {
                    // Choosing an amount stays possible; only paying waits.
                    order.submit.disabled = true;
                    order.notice.show("Online payment isn't open yet. Please check back soon.", "info");
                    return;
                }
                form.addEventListener("submit", (event) => {
                    event.preventDefault();
                    this.pay(order);
                });
            });

            if (forms.length && !ready) {
                console.warn("Paddle checkout is off: set paddle.clientToken, paddle.apiKey and the product ids in config.json.");
            }
        }

        start() {
            if (this.started) {
                return;
            }
            if (this.data.paddleEnv === "sandbox") {
                global.Paddle.Environment.set("sandbox");
            }
            global.Paddle.Initialize({
                token: this.data.paddleToken,
                eventCallback: (event) => {
                    if (event && event.name === "checkout.completed") {
                        this.completed();
                    }
                }
            });
            this.started = true;
        }

        async pay(order) {
            const amount = order.picker.amount();
            if (!order.picker.valid(amount)) {
                order.notice.show(order.picker.rule(), "error");
                return;
            }
            order.notice.hide();
            try {
                const reply = await this.busy(order.submit, "Opening…", () => Api.json("/ajax/paddleTransaction", { kind: order.kind, [order.field]: amount }));
                if (!reply.ok) {
                    throw new Error(reply.error || "Payment couldn't start. Please try again.");
                }
                this.order = order;
                this.start();
                global.Paddle.Checkout.open({ transactionId: reply.transactionId });
            } catch (err) {
                order.notice.show(err.message, "error");
            }
        }

        completed() {
            if (!this.order || this.order.kind === "membership") {
                global.location = "/checkSubscription";
                return;
            }
            global.Paddle.Checkout.close();
            this.order.notice.show(this.order.thanks, "ok");
        }
    }

    // Verify email page: send (and resend) the code, then check it.
    class EmailVerification extends Controller {
        constructor(root) {
            super(root);
            this.sendButton = this.find("[data-send]");
            this.form = this.find("form");
            this.code = this.find("input[name=code]");
            this.cooldown = 0;

            this.sendButton.addEventListener("click", () => this.send());
            this.form.addEventListener("submit", (event) => {
                event.preventDefault();
                this.verify();
            });
        }

        async send() {
            try {
                const answer = await this.busy(this.sendButton, "Sending…", () => Api.text("/verifyEmailSendMail"));
                if (answer.trim() !== "ok") {
                    throw new Error(answer);
                }
                this.notice.show("Code sent. Check your inbox and spam folder.", "ok");
                this.sendButton.textContent = "Send a new code";
                this.startCooldown(30);
                this.code.focus();
            } catch (error) {
                console.error("verification mail:", error);
                this.notice.show("We couldn't send the email. Try again in a minute.", "error");
            }
        }

        startCooldown(seconds) {
            const label = this.sendButton.textContent;
            this.cooldown = seconds;
            this.sendButton.disabled = true;
            const tick = () => {
                if (this.cooldown <= 0) {
                    this.sendButton.disabled = false;
                    this.sendButton.textContent = label;
                    return;
                }
                this.sendButton.textContent = label + " (" + this.cooldown-- + ")";
                setTimeout(tick, 1000);
            };
            tick();
        }

        async verify() {
            const code = this.code.value.trim();
            if (!code) {
                this.notice.show("Enter the code from the email.", "error");
                this.code.focus();
                return;
            }
            const submit = this.form.querySelector("button[type=submit]");
            try {
                const answer = await this.busy(submit, "Checking…", () => Api.json("/verifyEmailCode", { code: code }));
                if (!answer.success) {
                    this.notice.show("That code isn't right. Check the latest email and try again.", "error");
                    return;
                }
                this.notice.show("Email confirmed.", "ok");
                global.location = this.data.next || "/verify2FA";
            } catch (error) {
                console.error("verification code:", error);
                this.notice.show("We couldn't check the code. Try again.", "error");
            }
        }
    }

    // Payment check page: a webhook can land a few seconds after checkout, so retry a few times.
    class SubscriptionRetry extends Controller {
        constructor(root) {
            super(root);
            const url = new URL(global.location.href);
            const attempt = parseInt(url.searchParams.get("attempt") || "0", 10);
            const limit = parseInt(this.data.retries || "5", 10);
            if (attempt >= limit) {
                return;
            }
            this.notice.show("Payments can take a moment to arrive. Checking again…", "info");
            url.searchParams.set("attempt", String(attempt + 1));
            setTimeout(() => global.location.replace(url.toString()), 4000);
        }
    }

    // A button that needs a second click to act; the first click asks.
    class ConfirmStep {
        constructor(button, question) {
            this.button = button;
            this.idle = button.textContent;
            this.question = question;
            this.armed = false;
        }

        // True when this click is the confirming one.
        ask() {
            if (this.armed) {
                this.reset();
                return true;
            }
            this.armed = true;
            this.button.textContent = this.question;
            this.timer = setTimeout(() => this.reset(), 6000);
            return false;
        }

        reset() {
            clearTimeout(this.timer);
            this.armed = false;
            this.button.textContent = this.idle;
        }
    }

    // Membership page: next payment date and cancellation.
    class Membership extends Controller {
        constructor(root) {
            super(root);
            const next = this.find("[data-next-payment]");
            const cancel = this.find("[data-cancel]");
            if (next) {
                next.addEventListener("click", () => this.nextPayment(next));
            }
            if (cancel) {
                const step = new ConfirmStep(cancel, "Click again to cancel");
                cancel.addEventListener("click", () => step.ask() && this.cancel(cancel));
            }
        }

        async nextPayment(button) {
            try {
                const reply = await this.busy(button, "Checking…", () => Api.form("/ajax/getNextInvoiceTs", {}));
                if (!reply.success) {
                    throw new Error(reply.message || "No payment is scheduled.");
                }
                const when = new Date(reply.ts * 1000).toLocaleDateString(undefined, { day: "numeric", month: "long", year: "numeric" });
                this.notice.show("Your next payment is on " + when + ".", "info");
            } catch (error) {
                this.notice.show(error.message, "error");
            }
        }

        async cancel(button) {
            try {
                const reply = await this.busy(button, "Cancelling…", () => Api.form("/ajax/cancelSubscription", {}));
                this.notice.show(reply.message, reply.success ? "ok" : "error");
                if (reply.success) {
                    button.disabled = true;
                }
            } catch (error) {
                this.notice.show("We couldn't reach the server. Try again.", "error");
            }
        }
    }

    // Users page (managers): create accounts and reset passwords.
    class UserAdmin extends Controller {
        constructor(root) {
            super(root);
            this.ids = new Map(); // email -> user id, from the search suggestions
            this.matches = this.find("datalist");

            const create = this.find("[data-create]");
            if (create) {
                Countries.options(create.elements.country);
                create.addEventListener("submit", (event) => {
                    event.preventDefault();
                    this.create(create);
                });
            }

            // Every email field tied to the shared suggestions searches as you type.
            this.findAll('input[list="user-matches"]').forEach((email) => {
                let pending;
                email.addEventListener("input", () => {
                    clearTimeout(pending);
                    pending = setTimeout(() => this.suggest(email.value.trim()), 250);
                });
            });

            const reset = this.find("[data-reset]");
            reset.addEventListener("submit", (event) => {
                event.preventDefault();
                this.reset(reset);
            });

            const country = this.find("[data-country]");
            if (country) {
                Countries.options(country.elements.country);
                country.addEventListener("submit", (event) => {
                    event.preventDefault();
                    this.changeCountry(country);
                });
            }
        }

        // The id of the user picked from the suggestions, or null after telling the admin.
        userOf(form, notice) {
            const id = this.ids.get(form.elements.email.value.trim());
            if (!id) {
                notice.show("Pick the user from the suggestions.", "error");
            }
            return id || null;
        }

        static notice(form) {
            return new Notice(form.querySelector("[data-notice]"));
        }

        async create(form) {
            const notice = UserAdmin.notice(form);
            const data = { email: form.elements.email.value.trim(), password: form.elements.password.value, country: form.elements.country.value, level: form.elements.level.value };
            if (!data.email || !data.password || !data.country) {
                notice.show("Enter an email, a password and a country.", "error");
                return;
            }
            try {
                const reply = await this.busy(form.querySelector("[type=submit]"), "Creating…", () => Api.json("/users/createUser", data));
                notice.show(reply.error ? "Not created: " + reply.message : "User created.", reply.error ? "error" : "ok");
                if (!reply.error) {
                    form.reset();
                }
            } catch (error) {
                notice.show(error.message, "error");
            }
        }

        async suggest(term) {
            if (term.length < 2) {
                return;
            }
            try {
                const reply = await Api.get("/ajax/userList", { search: term });
                this.matches.replaceChildren(...(reply.results || []).map((row) => {
                    this.ids.set(row.text, row.id);
                    const option = document.createElement("option");
                    option.value = row.text;
                    return option;
                }));
            } catch (error) {
                console.error("user search:", error);
            }
        }

        async reset(form) {
            const notice = UserAdmin.notice(form);
            const id = this.userOf(form, notice);
            if (!id) {
                return;
            }
            if (!form.elements.password.value) {
                notice.show("Enter the new password.", "error");
                return;
            }
            try {
                const reply = await this.busy(form.querySelector("[type=submit]"), "Changing…", () => Api.form("/users/updateUserPassword", { userId: id, newPassword: form.elements.password.value }));
                notice.show(reply.message, reply.error ? "error" : "ok");
                if (!reply.error) {
                    form.reset();
                }
            } catch (error) {
                notice.show(error.message, "error");
            }
        }

        async changeCountry(form) {
            const notice = UserAdmin.notice(form);
            const id = this.userOf(form, notice);
            if (!id) {
                return;
            }
            if (form.elements.reason.value.trim().length < 10) {
                notice.show("Give a reason of at least 10 characters.", "error");
                return;
            }
            try {
                const data = { userId: id, country: form.elements.country.value, reason: form.elements.reason.value.trim() };
                const reply = await this.busy(form.querySelector("[type=submit]"), "Changing…", () => Api.form("/users/changeCountry", data));
                notice.show(reply.message, reply.error ? "error" : "ok");
                if (!reply.error) {
                    form.reset();
                }
            } catch (error) {
                notice.show(error.message, "error");
            }
        }
    }

    // Join page: country gate, terms dialog and account creation.
    class Registration extends Controller {
        constructor(root) {
            super(root);
            this.allowed = new Set((this.data.allowedCountries || "").split(",").filter(Boolean));
            this.form = this.find("form");
            this.country = this.form.elements.country;
            // Allowed countries, then one entry for everyone else (shows the lock message).
            Countries.options(this.country);
            this.country.prepend(new Option("Country", "", true, true));
            this.country.append(new Option("My country is not listed", "OTHER"));
            this.agree = this.form.elements.agree;
            this.join = this.form.querySelector("[type=submit]");
            this.lock = this.find("[data-country-lock]");
            this.confirmNote = this.find("[data-country-confirm]");
            this.fromLookup = false;

            const terms = this.find("dialog");
            this.findAll("[data-open-terms]").forEach((link) => link.addEventListener("click", () => terms.showModal()));
            terms.addEventListener("click", (event) => event.target === terms && terms.close());

            this.country.addEventListener("change", () => {
                this.refresh();
                if (!this.fromLookup) {
                    this.confirmCountry(null);
                }
            });
            this.agree.addEventListener("change", () => this.refresh());
            this.form.addEventListener("submit", (event) => {
                event.preventDefault();
                this.submit();
            });
            this.guessCountry();
            this.refresh();
        }

        blocked() {
            return !!this.country.value && !this.allowed.has(this.country.value);
        }

        refresh() {
            const blocked = this.blocked();
            this.lock.hidden = !blocked;
            ["email", "password", "agree"].forEach((name) => (this.form.elements[name].disabled = blocked));
            const ready = !blocked && this.agree.checked;
            this.join.disabled = !ready;
            this.join.classList.toggle("greenlight", ready);
        }

        confirmCountry(foundName) {
            this.confirmNote.hidden = !this.country.value;
            this.confirmNote.textContent = foundName ? "We found " + foundName + ". Confirm this is your country." : "Confirm this is your country.";
        }

        // The server looked up the visitor's IP country; the member still confirms it.
        guessCountry() {
            const code = (this.data.ipCountry || "").toUpperCase();
            if (!code || this.country.value) {
                return;
            }
            this.fromLookup = true;
            this.country.value = this.allowed.has(code) ? code : "OTHER";
            this.country.dispatchEvent(new Event("change"));
            this.fromLookup = false;
            this.confirmCountry(Countries.label(code));
        }

        async submit() {
            if (!this.allowed.has(this.country.value)) {
                this.refresh();
                return;
            }
            const data = { country: this.country.value, email: this.form.elements.email.value, password: this.form.elements.password.value };
            try {
                const reply = await this.busy(this.join, "Creating…", () => Api.json("/users/userRegistration", data));
                if (reply.error) {
                    throw new Error(reply.message);
                }
                global.location.href = "/login";
            } catch (error) {
                this.notice.show(error.message || "Could not create the account. Try again.", "error");
            } finally {
                this.refresh();
            }
        }
    }

    // Two-factor setup: check the first code, show recovery codes, then switch it on.
    class TwoFactor extends Controller {
        constructor(root) {
            super(root);
            this.steps = { scan: this.find("[data-step=scan]"), save: this.find("[data-step=save]") };
            this.find("[data-verify]").addEventListener("submit", (event) => {
                event.preventDefault();
                this.verify(event.target);
            });
            const confirm = this.find("[data-confirm]");
            const step = new ConfirmStep(confirm, "Click again: I saved them");
            confirm.addEventListener("click", () => step.ask() && this.enable(confirm));
        }

        async verify(form) {
            try {
                const reply = await this.busy(form.querySelector("[type=submit]"), "Checking…", () => Api.get("/enable2FA_P2", { "2FA_code": form.elements.code.value.trim() }));
                if (!reply.success) {
                    throw new Error(reply.message || "That code didn't work. Try the newest one.");
                }
                this.find("[data-recovery]").value = reply.recovery_codes;
                this.steps.scan.hidden = true;
                this.steps.save.hidden = false;
                this.notice.hide();
            } catch (error) {
                this.notice.show(error.message, "error");
            }
        }

        async enable(button) {
            try {
                const reply = await this.busy(button, "Turning on…", () => Api.get("/enable2FA_P3", { confirm: "true" }));
                if (!reply.success) {
                    throw new Error(reply.message || "Two-factor sign-in couldn't be turned on.");
                }
                global.location.href = "/index";
            } catch (error) {
                this.notice.show(error.message, "error");
            }
        }
    }

    // Account page: ask for a country change with a document. Photos are shrunk in
    // the browser; the file goes up in pieces because the server takes 64 KB per request.
    class CountryRequestForm extends Controller {
        constructor(root) {
            super(root);
            this.form = this.find("[data-request]");
            if (!this.form) {
                return; // a request is already waiting
            }
            this.maxBytes = Number(this.data.maxMb || 8) * 1024 * 1024;
            Countries.options(this.form.elements.country);
            this.form.addEventListener("submit", (event) => {
                event.preventDefault();
                this.send();
            });
        }

        // Photos become a JPEG of at most 1600 px; PDFs go as they are.
        async prepare(file) {
            if (file.type === "application/pdf") {
                return file;
            }
            const image = await createImageBitmap(file);
            const scale = Math.min(1, 1600 / Math.max(image.width, image.height));
            const canvas = document.createElement("canvas");
            canvas.width = Math.round(image.width * scale);
            canvas.height = Math.round(image.height * scale);
            canvas.getContext("2d").drawImage(image, 0, 0, canvas.width, canvas.height);
            const shrunk = await new Promise((resolve) => canvas.toBlob(resolve, "image/jpeg", 0.82));
            return shrunk && shrunk.size < file.size ? shrunk : file;
        }

        static base64(buffer) {
            const bytes = new Uint8Array(buffer);
            let text = "";
            for (let i = 0; i < bytes.length; i += 0x8000) {
                text += String.fromCharCode.apply(null, bytes.subarray(i, i + 0x8000));
            }
            return btoa(text);
        }

        async send() {
            const f = this.form.elements;
            const file = f.document.files[0];
            if (f.reason.value.trim().length < 10) {
                this.notice.show("Tell us why in at least 10 characters.", "error");
                return;
            }
            if (!file || !["image/jpeg", "image/png", "application/pdf"].includes(file.type)) {
                this.notice.show("Attach a photo (JPEG or PNG) or a PDF.", "error");
                return;
            }
            const button = this.form.querySelector("[type=submit]");
            const idle = button.textContent;
            button.disabled = true;
            try {
                button.textContent = "Preparing…";
                const blob = await this.prepare(file);
                if (blob.size > this.maxBytes) {
                    throw new Error("The document is larger than " + this.data.maxMb + " MB.");
                }
                const start = await Api.json("/ajax/countryRequest/start", {
                    country: f.country.value,
                    reason: f.reason.value.trim(),
                    name: file.name,
                    type: blob.type || file.type,
                    size: blob.size
                });
                if (!start.ok) {
                    throw new Error(start.error);
                }
                for (let offset = 0; offset < blob.size; offset += start.pieceBytes) {
                    button.textContent = "Sending " + Math.round((offset / blob.size) * 100) + "%";
                    const piece = await blob.slice(offset, offset + start.pieceBytes).arrayBuffer();
                    const sent = await Api.json("/ajax/countryRequest/piece", { id: start.id, offset, data: CountryRequestForm.base64(piece) });
                    if (!sent.ok) {
                        throw new Error(sent.error);
                    }
                }
                const done = await Api.json("/ajax/countryRequest/finish", { id: start.id });
                if (!done.ok) {
                    throw new Error(done.error);
                }
                this.notice.show("Request sent. A manager will check your document.", "ok");
                setTimeout(() => global.location.reload(), 1500);
            } catch (error) {
                this.notice.show(error.message || "The request could not be sent. Try again.", "error");
                button.disabled = false;
            } finally {
                button.textContent = idle;
            }
        }
    }

    // Managers: approve or reject country change requests.
    class CountryReview extends Controller {
        constructor(root) {
            super(root);
            this.findAll("[data-request]").forEach((card) => {
                const notice = new Notice(card.querySelector("[data-notice]"));
                card.querySelectorAll("[data-decide]").forEach((button) => {
                    const step = button.dataset.decide === "approve" ? new ConfirmStep(button, "Click again to approve") : null;
                    button.addEventListener("click", () => (!step || step.ask()) && this.decide(card, button, notice));
                });
            });
        }

        async decide(card, button, notice) {
            const data = { id: card.dataset.request, decision: button.dataset.decide, note: card.querySelector("[name=note]").value.trim() };
            try {
                const reply = await this.busy(button, "Saving…", () => Api.form("/users/countryRequests/decide", data));
                notice.show(reply.message, reply.error ? "error" : "ok");
                if (!reply.error) {
                    card.querySelectorAll("button, input").forEach((el) => (el.disabled = true));
                }
            } catch (error) {
                notice.show(error.message, "error");
            }
        }
    }

    const controllers = {
        "paddle-checkout": PaddleCheckout,
        "email-verification": EmailVerification,
        "subscription-retry": SubscriptionRetry,
        membership: Membership,
        "user-admin": UserAdmin,
        registration: Registration,
        "two-factor": TwoFactor,
        "country-request": CountryRequestForm,
        "country-review": CountryReview
    };

    function boot() {
        Countries.fill(document);
        document.querySelectorAll("[data-club]").forEach((el) => {
            const Type = controllers[el.dataset.club];
            if (Type) {
                el.clubController = new Type(el);
            }
        });
    }

    global.Club = { Notice, Api, Controller, AmountPicker, Countries, controllers, boot };

    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", boot);
    } else {
        boot();
    }
})(window);
