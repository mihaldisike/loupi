/*
 * Shared behaviour for the sign-up pages.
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

        disable() {
            this.presets.forEach((b) => (b.disabled = true));
            this.custom.disabled = true;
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
                    order.picker.disable();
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

    const controllers = {
        "paddle-checkout": PaddleCheckout,
        "email-verification": EmailVerification,
        "subscription-retry": SubscriptionRetry
    };

    function boot() {
        document.querySelectorAll("[data-club]").forEach((el) => {
            const Type = controllers[el.dataset.club];
            if (Type) {
                el.clubController = new Type(el);
            }
        });
    }

    global.Club = { Notice, Api, Controller, AmountPicker, controllers, boot };

    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", boot);
    } else {
        boot();
    }
})(window);
