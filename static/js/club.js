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

    // Payment page: each fee button opens Paddle checkout directly.
    class PaddleCheckout extends Controller {
        constructor(root) {
            super(root);
            this.prices = { monthly: this.data.priceMonthly, yearly: this.data.priceYearly };
            this.started = false;

            const plans = this.findAll("[data-plan]");
            let ready = 0;
            plans.forEach((button) => {
                const plan = button.dataset.plan;
                if (!this.ready(plan)) {
                    button.disabled = true;
                    return;
                }
                ready++;
                button.addEventListener("click", () => this.open(plan));
            });

            if (plans.length && !ready) {
                this.notice.show("Online payment isn't open yet. Please check back soon.", "info");
                console.warn("Paddle checkout is off: set paddle.clientToken, paddle.monthlyPriceId and paddle.yearlyPriceId in config.json.");
            }
        }

        ready(plan) {
            return typeof global.Paddle !== "undefined" && Controller.filled(this.data.paddleToken) && Controller.filled(this.prices[plan]);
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
                        global.location = "/checkSubscription";
                    }
                }
            });
            this.started = true;
        }

        open(plan) {
            this.start();
            global.Paddle.Checkout.open({
                items: [{ priceId: this.prices[plan], quantity: 1 }],
                customer: Controller.filled(this.data.email) ? { email: this.data.email } : undefined,
                customData: { club: "loupi", userId: this.data.userId }
            });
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

    global.Club = { Notice, Api, Controller, controllers, boot };

    if (document.readyState === "loading") {
        document.addEventListener("DOMContentLoaded", boot);
    } else {
        boot();
    }
})(window);
