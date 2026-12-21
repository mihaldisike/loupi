# Loupi Club member app: next streamlining phase

## Context
Branch `streamline-signup-flow` gave the sign-up pages the shared design (`PageView`, `club.js`, `theme.js`, `gpt.css`). The rest of the app still has problems:
- **Old look:** the member panel still uses the old interface.css styling.
- **Dead code:** many dead pages and unused stylesheets remain.
- **Seats disagree:** Elite Seats are counted in two stores that don't sync, and neither one takes payment:
  - a JSON file, written by `class/stripe.cpp`, which the public site reads;
  - a DB seat table (now `elite_seat`), used by `router.cpp:365-426`. The `loupi_club` DB user has no grant on it, and the table isn't in `schema/schema.sql`.
- **Paddle not live:** the config is empty and only fixed monthly/yearly prices exist. Any paid transaction extends the subscription (`stripe.cpp:304-329`), so a one-time payment would wrongly grant membership time.
- **No points:** there is no points system.

### Decisions agreed
- **Membership** is monthly, and the member chooses the amount: €5, €10, €100 or their own (minimum €5). They get 1 point per €1 on every paid month.
- **Donation** was one-time, with a free amount. *Removed in Phase 5 at your request: the page, the server code and `paddle.donationProductId` are gone.*
- **Elite Seat** costs €1,000 each and gives 300 bonus points. A member may buy several. Payment goes through a real Paddle checkout, and the seat is recorded only after the webhook confirms it.
- **Source of truth** is the DB. The app rewrites the public seat file (`elite-seats.json`) after each change, so the public site keeps working unchanged.
- **Order:** cleanup first.
- **Plan copy** is saved to `apps/member-app/docs/streamlining-plan.md` (repo mihaldisike/loupi).
- **Standing rule:** OOP, no duplicated code; extend the shared classes and helpers.

Build and deploy after each phase: `make -j$(nproc)` in `apps/member-app/build`, then `sudo systemctl restart loupiclub-app`. Each phase is one commit (or a few) on the branch.

---

## Phase 1: Cleanup and housekeeping
1. **Delete unused pages:**
   - `pages/junk/`, plus `prove`, `user.html` and `digi.html`, which nothing references;
   - `createContainer`, `manageContainer`, `credits` and `email`, which only appear in the unbuilt `resources.qrc`.
2. **Retire `enableSubscriptionTEST.html`:** remove the page and the `devel.useTestSubscription` switch (`stripe.cpp:602`, `config.h:35`).
3. **Delete stylesheets and stale resource files:**
   - `payment.css`, `themify-icons.css` and `bootstrap.min.css`;
   - the unbuilt `resources.qrc` and `r1.qrc`, after confirming they aren't in `loupi-club.pro`.
   - Keep `verify.css` (`verify2FA.html` uses it).
   - `default-main.css` (about 56k lines, loaded on every page from `default_header.html:12`) gets removed in Phase 5, once the panel no longer needs it.
4. **Fix the cancel route:** rename `ajax::cancelSubscrition` to `cancelSubscription` (`handler/ajax.h:12`, `ajax.cpp:89`) and drop the misspelled route alias (`router.cpp:636`).
5. **Share the number-grouping helper:** move `thousands()` out of the anonymous namespace in `stripe.cpp:461` into `function.h/.cpp`, and replace the `grouped` lambda (`router.cpp:401-413`) with it.
6. **Remove the old Stripe code:** delete the leftover `createCheckoutSession` (`stripe.cpp:796`) if nothing calls it.
7. **Add a `.gitignore`** covering `apcu.dat`, `log/`, `logs/`, `*.lock*` and `loupi-server`. Ask about the untracked `loupimobiile/` (ignore or delete).
8. **Commit and open a PR:** save this plan as `docs/streamlining-plan.md`, commit, then open the PR for `streamline-signup-flow`.

## Phase 2: Points and DB foundation
1. **New schema** in `schema/schema.sql`, also as a migration file `schema/migrations/01-2026-12-points-seats.sql`:
   - `points_ledger(id, user_id, delta, reason ENUM('membership','donation','seat'), ref VARCHAR UNIQUE, created_at)`. `ref` holds the Paddle transaction id plus the line, which makes webhook retries idempotent.
   - the seat table `(id, user_id, amount_eur, paddle_txn, bought_at)`, one row per seat (renamed `elite_seat` in Phase 4).
   - The `payments` table, which the code already uses but the schema file is missing.
2. **DB grants (your step):** run the migration and grant SELECT/INSERT on the new tables to `loupi_club@localhost` as DB root. I'll give you the exact SQL.
3. **New `Points` class** (`class/points.h/.cpp`):
   - `award(userId, delta, reason, ref)` uses INSERT IGNORE on `ref`;
   - `balance(userId)` returns the member's total;
   - `history(userId)` returns their entries.

## Phase 3: Paddle go-live (custom amounts)
1. **Split out a `PaddleClient` class** (`class/paddle.h/.cpp`). Move `paddleApiRoot`, `paddleCall`, `paddleSignatureOk`, `loadPaddleUser` and the event handling there from `stripe.cpp`. `Stripe` keeps only membership state.
2. **Server-created checkouts:** add `PaddleClient::createTransaction(userId, kind, amountCents, qty)`. It sends Paddle a price built for this order instead of a catalog price ID:
   - `membership`: recurring monthly, the chosen amount, minimum €5;
   - `donation`: one-time, free amount;
   - `seat`: one-time, €1,000 × quantity.

   The request includes `custom_data {club, userId, kind}`. A new route `ajax/paddleTransaction` returns the `transactionId`, and the `PaddleCheckout` controller in `club.js` opens `Paddle.Checkout.open({transactionId})`.
3. **Webhook dispatch by `custom_data.kind`**, replacing the logic at `stripe.cpp:304-329`:
   - `membership`: extend the subscription (current behaviour) and award the amount in points;
   - `donation`: award points only;
   - `seat`: `EliteSeat::recordPaid` (Phase 4).
4. **Config:** remove `monthlyPriceId`/`yearlyPriceId`, and keep `clientToken`, `environment`, `apiKey` and `webhookSecret`. You fill these in from the Paddle sandbox dashboard, and the webhook URL points to `/paddle/webhook`.
5. **Pages:**
   - The subscribe page (`enableSubscription.html`) gets an amount picker: €5, €10, €100 or a custom amount.
   - A donation block reuses the same picker component, defined in `gpt.css` and `club.js`.

## Phase 4: Elite Seats paid, and dead references removed (done)
1. **`EliteSeat` class** (`class/eliteseat.h/.cpp`) owns all seat logic.
   - Rules: 100,000 seats, €1,000 each, 300 bonus points per seat, members only, up to 10 per order.
   - `recordPaid()` writes the seat rows and the points in one DB transaction, gated by the unique points ref.
   - `writeSnapshot()` rewrites `elite-seats.json` for the public site.
   - `describe()` fills the seat values that pages show.
2. **Checkout:** seats are bought in the "Elite Seat" section of the payment page through Paddle (`kind: "seat"`, `paddle.seatProductId`). The panel menu links there. Seats are recorded only from the paid webhook.
3. **Pages and routes removed:** `/investors` and `/digittheK`, `/tepo`, `/hepo` with the company page. The unpaid buy paths and the old JSON seat code are gone too.
4. **Investment wording removed:** no investment wording is left in either app. The DB table is now `elite_seat`, and the public site reads `elite-seats.ts` / `elite-seats.json` through the block field `seatNote`.
5. **Digi, Tepo and Hepo removed everywhere:**
   - member home cards, menu, logos and styles;
   - the billing mock-up;
   - public site copy;
   - the product catalog and its pictures;
   - the Org site's product data;
   - the DB tables `user_has_product`, `product` and `project`.
6. **Profile:** shows the member's points balance.
7. **Migration:** `schema/migrations/02-2026-12-elite-seat-and-cleanup.sql`.

## Phase 5: Member panel redesign (done)
1. **One panel shell** (`pages/partials/panel_open.html` / `panel_close.html`, the "Member panel" section of `gpt.css`). It provides the header, the side menu (a scrolling row on phones) and the main column. Colours are CSS variables, so light mode only swaps them.
2. **Menu as data:** `panelContext()` (`class/panelfunction.cpp`) holds one list of entries, the current page is marked, and Users shows for managers only.
3. **`MemberAccount` class** gives panel pages the member's status, points, seats, payments and points history. `memberPage()` in `router.cpp` fills them in.
4. **Pages:**
   - Home: status, points and seats.
   - Membership: next payment and cancel, which asks for a second click.
   - Payments: real history from `payments` and `points_ledger`.
   - Account, Help.
   - Users (admin): create a user, reset a password with email search. The container assignment is gone.
5. **No more page scripts:** the `club.js` controllers `membership`, `user-admin`, `registration` and `two-factor` replace them. jQuery, select2 and `interface.js` are deleted.
6. **Stylesheets deleted:** `interface.css`, `default-main.css` (56k lines), `userpanel.css`, `billing.css`, `help-support.css` and `verify.css`.
7. **Register page:** the terms pop-up is now a `<dialog>`, which fixes the empty-box bug. The allowed-country list comes from the server.
9. **Elite Seats have their own panel page** (`/eliteSeats`, menu "Elite Seats"). The payment page is membership only. `PaddleClient::describe()` fills the checkout values for both pages, and the picker styles are shared through colour variables.
8. **Donations removed completely**, at your request: the page section, the Paddle `donation` kind, the points reason and `paddle.donationProductId`. Phase 8 dropped the `donation` value from `points_ledger.reason`.

## Phase 6: Country lock (built 2026-12-21; SMS still to come)

**Built:**
- **Rules:** `CountryLock` (`class/countrylock.*`) holds the allowed list and every country rule.
- **Lookups:** `GeoCountry` (`class/geocountry.*`) reads the DB-IP Lite country and network databases in `data/geoip/`.
  - Refresh: `script/geoip-refresh.sh`, run on the 3rd of every month by `deploy/systemd/loupi-geoip.timer`.
  - VPN and hosting networks: listed in `geo/hosting-asns.txt`, plus obvious name words.
- **Sign-up refusals** are logged to `userAuditTrail`. The development setting `devel.allowLocalSignup` (off by default) lets sign-ups from your local network through for testing.
- **First membership payment:** the billing country must equal `user.country`. Otherwise the subscription is cancelled at once, Paddle refunds in full, and `/checkSubscription` shows why.
- **Lock:** `schema/migrations/03-2026-12-country-lock.sql` adds the trigger. The users page has a top-admin "Change a member's country" card with a required reason.
- **Credit:** the register page credits "IP Geolocation by DB-IP".

**Decisions:**
- **IP check at sign-up**, on the server:
  - the visitor's IP country must be on the allowed list *and* equal the country they chose;
  - lookups use **DB-IP Lite** (no account; CC BY 4.0, so the site shows a small "IP data by DB-IP" credit), read through `libmaxminddb` and refreshed monthly by a systemd timer.
- **VPN and data-centre networks are blocked at sign-up.** The DB-IP Lite ASN database identifies the network, which is matched against a maintained list of hosting/VPN networks.
- **Payment country at the first payment** (Paddle billing address):
  - it must equal `user.country`;
  - if it doesn't: membership is **not activated**, the subscription is cancelled, and Paddle **refunds automatically**; the member is told why.
- **Phone (SMS) check: later.** It ships in a separate step once a provider and budget are chosen.
- **On any mismatch:** refuse outright.
- **Changing a country:** only the top admin (sudosu), with a required reason in `userAuditTrail`. A database trigger blocks every other change.
- **Existing members:** none (the app has no sign-ups yet), so every member goes through the checks.

**Build order:**
1. A `GeoCountry` class (country and network lookup) and the database refresh timer.
2. Sign-up checks in `userRegistration`: the IP country matches the chosen country and is allowed, and the network isn't a VPN or data centre.
3. The database trigger plus the admin-only change path on the users page, with a reason field.
4. The first-payment billing-country check in `PaddleClient::apply`, with cancel and automatic refund.
5. The credit line and an explanation on the register page.

**Draft notes (kept for reference):**

**Goal:** only people living in an allowed country can join, and a member's country can't be changed after sign-up.

**Today:**
- At sign-up the member *chooses* a country. *(Before Phase 6.)* The page pre-filled it from the browser (ipwho.is; replaced in Phase 9 by the server lookup), and the server only checks that the chosen code is on the list (`registrationCountries()` in `router.cpp`).
- Anyone, anywhere, can pick an allowed country.
- The value is stored in `user.country`. There is no screen to change it, but nothing in the database stops a change either.

**Proposed layers** (each one makes it harder to cheat; pick which to use):

1. **IP check at sign-up, on the server.** Look up the visitor's IP in a country database, using the free GeoLite2/DB-IP Lite file read through the already-installed `libmaxminddb`, refreshed monthly. Sign-up is refused unless the IP country is on the list *and* equals the chosen country. Optional: a hosting/VPN check using the ASN database, so VPNs need more effort to pass.
2. **Payment country at first payment.** Paddle collects the billing address country. On the first paid membership webhook, that country must be on the list and equal `user.country`. If not, membership is not activated and the account goes to review.
3. **Phone number country.** *Optional; costs money per SMS.* The verified phone number's country code must match.
4. **Locked field.**
   - Members have no way to change `user.country`.
   - A database trigger refuses any change to `user.country` unless the change comes from the admin path.
   - Only the top admin role (sudosu) can change it, with a required reason written to `userAuditTrail`.
5. **Ongoing signal, not a block.** Log when a login comes from outside the member's country, so long stays abroad can be reviewed. Members can still travel.

**What happens on a mismatch** (to decide): refuse outright, or create the account as *pending review* for a manager to approve.

**Files this would touch:**
- `router.cpp`, for registration and the IP lookup through a new `GeoCountry` class;
- `class/paddle.cpp`, for the first-payment check;
- `class/tuser.cpp` and the admin users page, for the admin-only change;
- a migration for the trigger;
- a monthly refresh of the country database (systemd timer).

## Phase 7: Country change requests with document proof (built 2026-12-21)

**Built:**
- **`CountryRequest` class** (`class/countryrequest.*`).
- **Member:** the "Country" card on Account, using the `club.js` `country-request` controller.
- **Managers:** the "Requests" page at `/users/countryRequests`, using the `country-review` controller.
- **Upload in pieces:** the `ajax/countryRequest/*` routes.
- **Retention:** a daily cleanup thread, reading `geo/document-retention.txt` (periods set in Phase 9).
- **Tested end to end** with two test accounts:
  - a fake PDF was refused;
  - an 8 MB photo went through in 202 pieces;
  - a second open request was refused;
  - the document was served only to the manager, byte-identical;
  - approval changed the country through the lock;
  - a reject without a note was refused, and the note shows to the member.

**Goal:** a member's country changes only when the member asks, shows a document, and a manager checks it.

**Decisions:**
- **Members request it** from the Account page: new country (from the allowed list), a reason, and one document (photo or PDF) as proof of residence. One open request at a time.
- **Any manager decides:** anyone who can manage users approves or rejects, with a note. Approval changes the country through the database lock path. Every step goes to the audit trail.
- **The top admin's direct change card stays** for emergencies, with a required reason.
- **Uploads stay within the server's 64 KB request limit,** with no change to the shared rbk library:
  - photos are shrunk in the browser (longest side 1600 px, JPEG);
  - the file is sent in pieces under 64 KB each and joined on the server;
  - PDFs work the same way, up to 8 MB.
- **Documents are stored outside the web folder** (`data/country-proofs/`, not in git) and are served only to managers, through a checked route.
- **Retention:** each country keeps documents as long as its law requires.
  - The periods live in `geo/document-retention.txt`.
  - Phase 9 set the periods (30 days; 365 for CA and IN). See Phase 9.
  - A daily cleanup deletes documents whose period has passed; the decision record stays.

**Build:**
1. **Migration:** a `country_change_request` table (member, from/to country, reason, document name/type/size/path, status pending/approved/rejected, decided by/at, note) plus grants. Needs your admin SQL run.
2. **`CountryRequest` class:**
   - create a request, then take the document pieces and finish it;
   - list the requests that are waiting;
   - approve or reject;
   - serve the document to managers;
   - run the retention cleanup.
3. **Account page card:** current country (locked), the open request's status, or the request form (`club.js` controller with in-browser shrinking and piece-by-piece upload).
4. **Managers' "Country requests" panel page:** waiting requests, document viewer, approve or reject with a note.
5. **Retention file** and the daily cleanup.

## Phase 8: Clean builds and final cleanup (2026-12-21)

1. **Clean builds:** since Boost 1.93, `rbk/BoostJson/extra.cpp` needs the charconv library. Install `libboost_charconv1_93_0-devel` (openSUSE OSS) and link `-lboost_charconv` from `loupi-club.pro` (rbk unchanged), then do a full clean rebuild.
2. **Stripe removed:**
   - no more calls to Stripe's API, and the `stripeKey` setting is gone;
   - the `Stripe` class becomes `Membership` (Paddle only);
   - `StripeSubscription` becomes `MembershipStatus`.

   The DB column names stay as they are.
3. **The `--test` mode and `test/` are removed** (their code deleted all users).
4. **Leftovers:**
   - the unused image `chrootibg.jpg` is deleted;
   - a migration drops the unused `subscriptions` table and the unused `donation` value of `points_ledger.reason`.

## Phase 9: Consistency review and document retention (2026-12-21)

A read-through of Phases 1–8 against the decisions above, then fixes.

**Bugs fixed:**
1. **First payment blocked:** unpaid members were redirected away from `ajax/paddleTransaction` (and `/help`), so checkout never opened (`TUser::usageOk`).
2. **Refused payment still granted access:** a refused first payment (country lock) now clears the paid-until date, and Paddle subscription events can't turn the membership back on while the member's only payments were refused (`onlyRefused` in `class/paddle.cpp`). A cancelled subscription never extends the paid period.
3. **Payments:** one row per Paddle transaction (`UNIQUE paymentId`, migration `06-…-payments-unique.sql`). A failed payment that is paid later is updated, except refusals.
4. **Membership status column:** now written as `'active'` / `'notActive'` (the column's values) and read back with the subscription id on load.
5. **Admin "Create user":** it inserted the admin's own record. Now top-admin only, with a country (must be allowed) and account type (member or manager).
6. **Email links:** `cryptKey` was empty. It must now be 64 hex characters (`openssl rand -hex 32`), or the app refuses to start; a key was generated in the local `config.json`.
7. **Country requests:** a manager can't decide their own request, and approval checks that the member's country hasn't changed since.
8. **Smaller fixes:**
   - The audit trail now records the IP and browser.
   - The low-memory check works again.
   - Config defaults no longer write into an object that is still being built.
   - The email-code reply now says "Email verified."

**Consistency:**
- **Register page:** the countries come from the server's allowed list. The page is pre-filled from our own IP lookup (`GeoCountry`); the browser no longer calls ipwho.is.
- **Prices on pages** come from one place (`MemberAccount::prices`: `MEMBERSHIP_MIN`, `SEAT_PRICE`, `SEAT_BONUS`).
- **One shared date helper:** `day()` lives in `function.cpp`.
- **Unused template values removed.**
- **Migrations are numbered in run order (01–06).** `schema.sql` now has the country-lock trigger and the `paymentId` unique key.
- **Stripe leftovers:** the `log/stripe` folder is no longer created, and the schema comment is updated.

**Document retention** (`geo/document-retention.txt`): only the uploaded proof file is deleted; the request record stays.

| Countries | Delete the file after the decision | Basis |
|---|---|---|
| EU (FR, DE, IT, ES, LT) and GB | 30 days | GDPR / UK GDPR storage limitation; the CNIL faulted keeping ID copies for 1 to 6 months. |
| GH | 30 days | Data Protection Act 2012, s.24. |
| CI | 30 days | Law 2013-450. |
| US | 30 days | No federal period. |
| CA | 365 days | PIPEDA: data used for a decision is kept long enough for the person to access it. |
| IN | 365 days | DPDP Rules 2025, rule 8(3): a one-year minimum. |

This is not legal advice; confirm with counsel.

**Two-factor sign-in (added after the review):**
- After the password, a member with two-factor on goes to `/loginCode` and must give a code from their authenticator app, or a recovery code. Until then every other page redirects there (`loginManager`), and 5 wrong codes sign the session out.
- Turning two-factor on now needs a code checked in step 2 within the last 15 minutes (`TwoFactor` in `class/totp.*`).
- Fixed a crash that took the server down whenever a two-factor code was checked (OpenSSL 3 `HMAC` with no output buffer). The fix is in the shared `rbk/totp/totp.cpp` (/srv/www/diter/rbk), a local change not in this repo.

**Left for later (need a decision):**
- **Email:** the sender address and the old tthek addresses.
- **Points:** taking points back on a refund.
- **Seat sales:** re-checking seats left when a payment arrives.
- **Leftover files and stubs:** `adminfunction`, `geoname`, `mail/httphandler`, nbproject.
- **Front end:** `gate.js` and `theme.js` folded into `club.js`; `login.css` and `register.css` merged into `gpt.css`.

---

## Verification
- **Phase 1:** builds cleanly. Every route still renders:
  ```bash
  curl -s -o /dev/null -w '%{http_code}' http://app.loupiclub.local/<route>
  ```
  Cancel subscription still works from `userProfile`.
- **Phase 2:** the migration applies, and the seat-table permission error is gone from `log/`. Calling `Points::award` twice with the same `ref` adds the points only once.
- **Phase 3 (Paddle sandbox, end to end):** €5, €10, €100 and custom memberships, each go checkout → webhook (logged in `log/paddle`) → `/checkSubscription` → the correct points.
  - A replayed webhook must not award points twice.
- **Phase 4:** a sandbox purchase of 2 seats creates 2 `elite_seat` rows and +600 points. `elite-seats.json` updates, and the public club site's seat counter reflects it. Restart `loupi-club.service` if it caches.
- **Phase 5:** check each panel page in the in-app browser, in light and dark mode and at phone width. No console errors, and no 404 requests for CSS or JS files.
