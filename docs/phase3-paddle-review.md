# Phase 3 review: Paddle with member-chosen amounts

> **Later change:** donations were removed completely in Phase 5. Read the donation parts below as history. The Paddle setup needs two products, membership and Elite Seat.

Status: built and tested locally on branch `streamline-signup-flow`. **Not live.** Paddle stays switched off until the keys below are filled in, so the payment buttons show "Online payment isn't open yet".

## What changed

| Area | Change |
|---|---|
| `class/paddle.h/.cpp` (new) | `PaddleClient` now holds all Paddle code: API calls, signed webhook, membership refresh and checkout creation. It was moved out of `class/stripe.cpp`, so `Stripe` only calls into it. |
| Checkout | The server creates a Paddle **transaction** with a price built for the order, and the browser opens `Paddle.Checkout.open({ transactionId })`. This replaces the fixed monthly/yearly price IDs. |
| Membership | Recurring monthly at €5, €10, €100 or a custom whole-euro amount (minimum €5). |
| Donation | One-time, €1 minimum, and it **does not** touch membership. |
| Webhook | Handles each payment by its `custom_data.kind`:<br>- **membership:** extends membership and awards 1 point per €1;<br>- **donation:** awards points only;<br>- **other product** (`custom_data.club` isn't `loupi`): ignored;<br>- **renewal without custom data:** treated as membership, matched through `subscription_id`. |
| Points | `Points::award(..., ref = txn_id + ":" + kind)`. Paddle sends both `transaction.paid` and `transaction.completed`, and the second one adds nothing. |
| New route | `POST /ajax/paddleTransaction` with `{kind, amount}`, returning `{ok, transactionId}` or `{ok:false, error}`. Logged-in users only. It refuses `membership` if the member is already active. |
| Page | `enableSubscription.html` has the amount picker for membership and a donation block. Each form shows its own messages. |
| JS | `club.js`: the new `AmountPicker` class builds the presets and custom field from `data-*`, so there's no repeated markup. `PaddleCheckout` was rewritten. |
| CSS | `gpt.css`: three-column presets and the selected state, in dark and light themes. |
| Shared helper | `jsonText()` moved to `function.h`. |
| Config | Removed `paddle.monthlyPriceId` and `paddle.yearlyPriceId`; added `paddle.membershipProductId` and `paddle.donationProductId`. The local `config.json` is updated. The loader rejects unknown keys, so update any other `config.json` the same way. |

## Tested (2026-12-21, local)

**Signed webhooks** were sent to the real `/paddle/webhook` using a temporary secret and a temporary test user. Both were removed afterwards.

| Case | Result |
|---|---|
| Donation €10 (`transaction.paid`) | +10 points, payment recorded, membership unchanged |
| Same donation again (`transaction.completed`) | no extra points |
| Membership €5 with billing period | +5 points, status active, valid until the period end |
| Same membership replayed | no extra points |
| Renewal with no `custom_data` | user found through the subscription, +5 points |
| Event with `custom_data.club = "other"` | ignored |
| Bad signature | 403 |
| No secret configured | 503 |

**Page UI** was checked in the browser pane using the real template, `gpt.css` and `club.js`, with Paddle and the server reply stubbed:
- a preset sends `{kind:"membership", amount:10}`;
- a custom amount sends `{kind:"donation", amount:25}`;
- €0 is blocked in the browser with an error next to the Donate button;
- dark and light themes, desktop and 375px phone width, no sideways scroll.

**Not yet tested:**
- **The real Paddle sandbox.** It needs the keys below.
- **The page rendered by the server for a logged-in member.** No test login was available.

## To set up in the Paddle sandbox

1. **Catalog > Products.** Create two products: "Loupi Club membership" and "Elite Seat". Choose a tax category for each. Copy their `pro_…` ids into `paddle.membershipProductId` and `paddle.seatProductId`.
2. **Developer tools > Authentication.**
   - Copy a **client-side token** into `paddle.clientToken`.
   - Create an **API key** with read/write on transactions and subscriptions and read on customers, and put it in `paddle.apiKey`.
3. **Developer tools > Notifications.** Add a destination for `https://<public host>/paddle/webhook` with these events:
   - `transaction.paid`, `transaction.completed`, `transaction.payment_failed`;
   - `subscription.created`, `subscription.updated`, `subscription.canceled`.

   Copy its secret into `paddle.webhookSecret`. Paddle has to reach a public URL; `app.loupiclub.local` won't work for this.
4. Keep `paddle.environment` as `"sandbox"`. Restart `loupiclub-app`.

## Decisions to review before going live

1. **VAT.** Prices use `tax_mode: "account_setting"`.
   - If your Paddle account adds tax on top, a member choosing €5 pays €5 plus VAT.
   - If you want €5 to be the total, set the account to tax-inclusive prices, or switch the code to `"internal"`.
   - Either way, points are counted on the chosen amount (€5 = 5 points), not on the total including tax.
2. **Email prefill.** Opening checkout by transaction id doesn't prefill the member's email unless Paddle already knows them as a customer. On a member's first payment, Paddle asks for the email.
3. **Changing the amount later.** An active member can't change their monthly amount yet. They'd have to cancel and subscribe again. This could be a later feature.
4. **Upper limit.** Custom amounts are capped at €1,000,000 to catch typing mistakes. You can change this in `PaddleClient::range()`.
5. **Elite Seats (done in Phase 4).** Seats are now bought through Paddle with `kind: "seat"`. Create a third product, "Elite Seat", and put its id in `paddle.seatProductId`. Webhook tests passed: 2 seats gave 2 rows and +600 points, a replay added nothing, and the public count updated.
6. **Webhook body logs** go to `build/log/paddle/` and are named to the second. Two events in the same second overwrite each other's log file. This was already the case and doesn't affect processing.
7. **Going live** means `environment: "production"` plus the production product ids, token, API key and webhook secret.
