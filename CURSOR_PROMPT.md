# Build "Loom" — a reusable TypeScript drag-and-drop page builder with data views — and the Loupi sites on top of it

You are building a production system. Read this whole document before starting.
Work in the phases of section 17 and stop after each phase so I can test.

---

## 1. Goal
Build, in this GitHub repository, a **reusable TypeScript framework** called **Loom** that gives any project:

1. **Drag-and-drop page building** — creating a page takes under a minute and needs no code.
2. **No-code Data Views** — connect a data source in the admin, pick fields, and the data automatically
   becomes available to drag-and-drop blocks on public pages (static or live).
3. **No database** — all content is JSON files.
4. **Separated runtime** — an admin backend and read-only public site renderers, each in its own
   Incus container.
5. **Built-in, automated, secure updates** — dependencies and the vendored editor stay current via
   GitHub, with nothing reaching production without approval.

Then use Loom to build the Loupi websites. **Loom must contain nothing Loupi-specific** and be reusable
in future, unrelated projects.

---

## 2. The Loupi websites
- **`loupi`** — main site. The home page has 2 sections: one leads to **Club**, one leads to **Org**.
  Shows Club statistics (section 10).
- **`loupiorg`** — public pages organised by country and project
  (e.g. `/it`, `/it/projects/rent-milano`, `/fr/projects/xyz`).
- **Club (`loupiclub`)** — an existing, separate C++ application that manages subscriptions.
  **Do NOT modify it** and do not include it in this repo. It exposes aggregate stats as JSON (section 10).
- **Org management app** (users, employees, monthly charges, per-country payment collection) — a separate
  future project, **out of scope**. Only Org's public pages are built with Loom.

Domains are configured in `sites.config.ts`. Use `loupi.local`, `loupiorg.local` and `admin.loupi.local`
in development.

---

## 3. Runtime topology — Incus containers
Everything runs in separate **Incus** system containers (Incus 7.x, btrfs storage pool `default`,
private bridge `incusbr0`). The **host's nginx is the only public entry point** (TLS) and proxies to
containers over the private bridge.

| Container | Runs | Reachable from |
|---|---|---|
| `loom-backend` | Admin UI, editor, ContentStore (read-write), Data Views engine, publish pipeline | Host nginx only: `admin.<domain>`, IP-allowlisted. **Never serves public pages.** |
| `loupi-web` | Public renderer for site `loupi` (read-only) | Host nginx (public) |
| `loupiorg-web` | Public renderer for site `loupiorg` (read-only) | Host nginx (public) |
| `loupiclub` | Existing C++ app (not in this repo) | Host nginx (public); `loom-backend` over the private bridge |

How they connect — no database, no public backend:
- **Storage volumes**
  - `loom-private` (backend only, read-write): drafts, history, users, view definitions, audit log, uploads originals.
  - `loom-content-<site>` (one per site): published pages, processed images, data snapshots.
    Attached **read-write to `loom-backend`** and **read-only to that site's container**.
- **Publishing:** the backend writes published page JSON atomically to the site volume, then calls the
  site container's internal revalidate endpoint (private bridge only, shared-secret token).
- **Data views:** computed only in `loom-backend` (the only container that talks to data sources).
  Results are written as snapshots to the site volume. Each site container serves `/data/...json` and the
  SSE stream from those files (file watching) — public containers never need outbound network access.
- **Club refresh webhook:** `loupiclub` calls `loom-backend` over the private bridge.
- **Incus network ACLs:** site containers — no outbound traffic, inbound only from the host proxy.
  `loom-backend` — outbound only to configured data sources; inbound only from the host proxy and `loupiclub`.
- Every site container runs the **same public renderer build**, selected by env `LOOM_SITE`.
  A new site = new container + volume + `sites.config.ts` entry — no code change.

---

## 4. Repository architecture — pnpm monorepo
```
/
  packages/
    core/     @loom/core     page/site/view types, Zod schemas, ContentStore interface,
                             FileContentStore, versioning, publishing contracts. No React, no Next.
    data/     @loom/data     Data Views engine: source adapters, field mapping, transforms,
                             caching, snapshots, export, SSE helpers. No React.
    blocks/   @loom/blocks   standard block library: layout, content and data blocks.
    editor/   @loom/editor   React admin UI: editor (wraps vendored Puck), page tree,
                             data-view wizard, system status page.
    next/     @loom/next     Next.js adapters: backend app, public renderer app, middleware,
                             auth helpers, revalidation.
    cli/      @loom/cli      `pnpm loom ...` commands (users, vendor tools, content checks).
  apps/
    loupi-backend/           admin backend for Loupi (uses @loom/editor, @loom/data)
    loupi-site/              public renderer for Loupi sites (one build, LOOM_SITE selects the site)
    loupi-shared/            Loupi config: sites.config.ts, custom blocks, theme, templates
  examples/
    minimal/                 tiny second project: 1 site, 1 custom block, 1 data view —
                             proves the packages are reusable
  deploy/                    Incus setup/deploy scripts, systemd units, nginx config
  content/                   development content (mimics the volume layout)
```
Rules:
- All configuration is injected: `createLoom({ sites, blocks, dataSources, store, auth, templates })`.
- Adding a block = one file exporting `defineBlock({...})`.
  Adding a data source type = one file exporting `defineSource({...})`. Both registered via config.
- Backend and public renderer are **separate entry points and separate builds**. The public build must
  not contain the editor, Puck, auth or data-source code.
- Each package has a README, a typed public API (`index.ts`) and its own tests.

---

## 5. Storage — no database
- Pages: `<site>/<path>.json` with `published` content and metadata (title, description, language,
  updatedAt, updatedBy). Drafts live in `loom-private`.
- Data view definitions: `loom-private/<site>/_views/<viewId>.json`.
- Data snapshots: `loom-content-<site>/_data/<viewId>.json`.
- History: last 20 published versions per page in `loom-private/.history/`, restorable from the admin.
- All access goes through the `ContentStore` interface (list/get/save/delete/move/watch) with a
  `FileContentStore` implementation, so a database store could be added later.
- Atomic writes (temp file + rename), per-file locks, conflict warning if a file changed since it was
  opened. Prevent path traversal. Slugs: lowercase `a-z0-9-` only.
- Pages, views and blocks use **Loom's own JSON format** (never the editor library's format).
  Every file has a `schemaVersion`; include migrations in `@loom/core`.

---

## 6. Drag-and-drop editor
- Based on **Puck** (MIT, `@puckeditor/core`, github.com/puckeditor/puck), **vendored from source**
  (section 14). Puck is imported ONLY inside `@loom/editor`; an adapter converts between Loom's JSON
  format and Puck's, so Puck can be replaced later without touching content or other packages.
- Editors drag blocks onto a page, edit fields in a side panel, see a live preview, then
  **Save Draft** or **Publish**.
- Every block renders identically in the editor preview and on the public site.

---

## 7. Page management — admin, must be extremely simple
- Tree view per site: site → country → project → pages.
- **New page:** choose site and parent, type a title (slug generated), pick a template
  (Blank, Landing, Country home, Project page, Stats page) → opens the editor.
- **New country / New project:** creates the section plus a default page from a template.
- Rename, move, duplicate, delete (with confirmation), unpublish, restore a previous version.
- Renames and moves create redirects automatically (stored per site, served by the public renderer).

---

## 8. Blocks (@loom/blocks)
**Layout/content:** Hero (title, subtitle, background image, up to 2 buttons), TwoPathChooser
(two large cards — Club / Org — with title, text, image, link), RichText, Image, ImageGallery,
Columns (2–4, nested blocks), CardGrid, CTA banner, FAQ/accordion, Contact info,
Embed (YouTube/Maps, allowlisted providers only), Spacer/Divider,
CountryList and ProjectList (generated from the content tree).

**Data blocks** — each has a **"Data view" dropdown** and field pickers populated from the selected
view's schema (never typing field names):
- **Stat:** one value, label, prefix/suffix, animated count-up, optional trend vs previous value
- **StatGrid:** 2–6 stats from one or more views
- **Chart:** line / bar / donut (Recharts)
- **Table:** columns picked from the view
- **Repeater:** repeats a chosen card layout for each item of an array field
- **CountryMap:** values per country on a simple world/Europe map (build last)
- **RichText placeholders:** `{{viewId.field}}` replaced with values

Data blocks render server-side with the snapshot value (fast first load, good SEO). Only if **"live"**
is enabled on the block do they ship JavaScript and subscribe to the view's SSE stream.

---

## 9. Data Views — the key feature
A **Data Source** is where data comes from. A **View** is a named, shaped, cached selection of that data
that blocks can display. Both are created in the admin with no code.

**Source types** (each a plugin via `defineSource`):
- **HTTP JSON:** URL, method, headers/tokens referenced by **env var name** (secrets never in content)
- **JSON file**, **CSV upload**
- **Computed:** combine fields of other views (sum, difference, percent, ratio)

**"New view" wizard:**
1. Pick a source → **Fetch sample** → JSON shown as a clickable tree.
2. Click fields to include; rename; choose a format (number, currency, percent, date, text);
   for arrays: filter, sort, limit, group.
3. Set refresh interval, fallback value, visibility (public / private), and a minimum-count rule
   (hide any grouped value below N).
4. Preview → Save. The output schema is inferred and stored.

**Automatic export once a view is saved:**
- The backend refreshes each view on its interval and writes the snapshot to the site volume
  (keeping the previous value for trends). If the source fails, the last snapshot stays.
- Site containers serve every **public** view at `GET /data/<viewId>.json` (cache headers) and live updates
  at `GET /data/<viewId>/stream` (Server-Sent Events, triggered by snapshot file changes).
- `POST /api/data/<site>/<viewId>/refresh` on the backend (private bridge only, bearer token from env)
  forces a refresh — used by the Club app to push changes.
- **Private** views are usable in server-side rendering only, never exposed as endpoints.

---

## 10. Club stats — input contract from the C++ app
`GET {CLUB_API_URL}/api/stats` returns:
```json
{
  "updated_at": "ISO date",
  "members_total": 0,
  "members_active": 0,
  "new_members_7d": 0,
  "new_members_30d": 0,
  "countries_count": 0,
  "members_by_country": [{ "country": "IT", "count": 0 }],
  "members_by_plan": [{ "plan": "monthly", "count": 0 }],
  "growth_monthly": [{ "month": "2026-01", "total": 0 }]
}
```
- Privacy: the C++ app omits countries with fewer than 5 members; Loom must also never display a
  per-country count below 5 (minimum-count rule on the view).
- Seed Loupi with a "Club stats" HTTP source (`CLUB_API_URL` from env), a view per field, and a
  **mock server + fixtures** for development.
- Loupi home page uses a StatGrid (total, active, new this month, countries) and a growth Chart.

---

## 11. Multi-site, auth, i18n, media
- `sites.config.ts`: site id, hostnames, default language, theme (colors, logo, fonts).
  The public renderer serves the site in `LOOM_SITE`; in development `?site=` may override.
- **Auth without a database:** `users.json` in `loom-private` with email, bcrypt hash, role
  (admin | editor), allowed sites/countries/projects. Signed httpOnly session cookie via `jose`.
  Editors only see and edit what they are allowed. CLI: `pnpm loom user:add`. Optional TOTP 2FA.
- Pages store their language; country sections have a default language; hreflang tags; sitemap.xml and
  robots.txt per site. Admin UI in English.
- **Images:** uploaded in the admin (images only, max 5 MB), re-encoded and resized with `sharp`
  in the backend; processed files written to the site volume and served by the site container.

---

## 12. Security
- Public pages render to HTML/CSS on the server; JavaScript only for blocks that need it.
- Sanitize all rich text (allowlist of tags/attributes). Strict Content Security Policy and security
  headers (HSTS, X-Content-Type-Options, Referrer-Policy, frame-ancestors) on all apps.
- Admin: rate-limited login, CSRF protection, session expiry, audit log of every change;
  only on the admin hostname with an nginx IP allowlist.
- Validate every JSON file read and every API input with Zod. No `any`.
- Internal endpoints (revalidate, refresh) bound to the private bridge and token-protected.
- Dependencies: commit `pnpm-lock.yaml`, pnpm `minimumReleaseAge` of 3 days, install scripts allowed
  only for listed packages (`onlyBuiltDependencies`).
- GitHub: Dependabot security alerts, secret scanning with push protection, CodeQL workflow.
  Document branch protection for `main` (PR required, CI must pass, no force pushes).

---

## 13. CI — GitHub Actions
On every PR and on `main`: typecheck, lint, Vitest, Playwright e2e
(create page → add StatGrid bound to a view → publish → visit public site → value shown;
then change the mock data → refresh → new value shown), build all apps,
verify the public build contains no editor/Puck/auth code, `pnpm audit --prod`, dependency diff report.

---

## 14. Update system (built in, GitHub-based)
Keeps the vendored Puck AND all npm dependencies current. Nothing reaches production without approval.

**Vendored Puck: pristine upstream + our patches**
- Upstream Puck stored **unmodified** in `packages/editor/vendor/puck/upstream` at a pinned release tag
  (keep its LICENSE). Our changes are ordered patch files in `packages/editor/vendor/puck/patches/*.patch`,
  each explained in `PATCHES.md`. The build applies the patches to a copy.
- Remove/disable Puck features we don't use via patches.
- `vendor.lock.json` records tag, commit hash, tarball SHA-256, import date.
- `pnpm loom vendor:puck:diff <tag>` shows upstream changes since our pinned version.

**npm dependencies — Renovate** (`renovate.json`): group related updates, respect the 3-day minimum
release age, auto-merge patch/minor updates when CI passes, majors need manual review, security updates
bypass the age delay, weekly lock-file maintenance.

**Puck updater — GitHub Action** (daily schedule + manual trigger):
1. Check for new Puck release tags older than 3 days (or flagged as security fixes).
2. Fetch the tag, verify the commit hash, place it in `upstream/`, re-apply our patches.
   If a patch no longer applies, open an issue naming the failing patch instead of a PR.
3. Open PR `update/puck-<tag>` with a report: old → new version, changelog link, upstream diff summary,
   new/removed transitive dependencies, any package that gained install scripts.
4. Never auto-merged.

**Major-version help:** the PR description lists the official codemods (e.g. `npx @next/codemod`)
and the breaking changes from the changelog.

**Admin page `/system`** (admin role only, read-only): versions of Node, Next.js, React, TypeScript and
Puck (tag + patches), open update PRs, recent deployments per container.
**No install/deploy buttons in the web UI** — approvals happen on GitHub only, so a stolen admin login
cannot push code to the server.

---

## 15. Deployment — GitHub Actions into Incus containers
- **Build only in GitHub Actions**, never on the server. Produce two artifacts — `loom-backend` and
  `loom-site` (the same site artifact is used by every site container) — as Next.js standalone output
  with production dependencies included, plus SHA-256 checksums. Containers never run `pnpm install`
  and never contact the npm registry.
- Merge to `main` → deploy to **staging** containers automatically (`*-staging` containers, same layout).
- **Production** uses a GitHub Environment with required reviewer approval.
- Transfer: SSH to the host with a dedicated deploy user/key (GitHub Environment secrets) whose only
  permission (forced command) is running `deploy/incus-deploy.sh`.
- `deploy/incus-deploy.sh <artifact> <container...>`:
  1. verify the checksum,
  2. `incus snapshot create` each target container (keep 5),
  3. `incus file push` the artifact to `/opt/loom/releases/<version>`,
  4. switch the `current` symlink, restart the systemd service inside the container,
  5. health-check; on failure switch back automatically. Keep the last 5 releases per container.
- `rollback` workflow (manual trigger): switch the symlink back, or restore the Incus snapshot.
- `deploy/incus-setup.sh` (idempotent): creates containers (openSUSE base image with Node LTS),
  profiles, storage volumes with the read-only/read-write attachments, network ACLs, systemd units,
  and the host nginx config. Document every `incus` command it runs.
- systemd units: backend on port 3100, site renderers on port 3000, running as an unprivileged user.
- Host nginx: one server block per domain proxying to its container over `incusbr0`; admin hostname
  with IP allowlist; `/data/*` cache headers; SSE without buffering; TLS via certbot.
- **Local development** needs no Incus: `pnpm dev` runs the backend, one site renderer per site and the
  Club mock as separate processes, using a local folder layout that mirrors the volumes.

---

## 16. Tech stack — exactly this, latest stable versions
Node LTS (pinned in `.nvmrc` and `engines`), pnpm workspaces, Next.js (App Router), React,
TypeScript `strict: true`, Puck (vendored), Tailwind CSS, Zod, Recharts, sharp, jose, bcrypt,
Vitest, Playwright. No other CMS, no ORM, no database.

Documentation: README per package; root README explaining how to add a site (incl. its container),
country, project, page, block, data source, view and user, and how updates, approvals, deploys and
rollbacks work; a "Use Loom in a new project" guide that `examples/minimal` follows exactly.

---

## 17. How to work — phases; stop after each so I can test
1. **Foundation:** monorepo scaffold, CI workflow, `@loom/core` + FileContentStore + schema versions +
   tests, separate backend and public renderer apps (public renderer shows a hard-coded JSON page).
2. **Editor:** vendored Puck (upstream + patches setup), `@loom/editor` with the Loom↔Puck adapter,
   layout/content blocks, save draft / publish to the site content folder + revalidate call.
3. **Page management:** page tree, templates, new page/country/project, rename/move/delete with
   redirects, history/restore.
4. **Auth & security:** users, roles, permissions, 2FA, security headers, sanitizing, audit log.
5. **Data Views:** `@loom/data`, sources, wizard UI, refresh scheduler, snapshots, `/data` endpoints,
   SSE, refresh webhook, data blocks, Club stats mock, Loupi home page.
6. **Media, i18n, SEO:** images, languages, hreflang, sitemap, robots.
7. **Operations:** Renovate, Puck updater action, CodeQL, build artifacts, Incus setup/deploy/rollback
   scripts, staging/production workflows, `/system` page, nginx/systemd files, docs,
   `examples/minimal`, full Playwright e2e.

Before writing code in each phase, list the files you will create. Don't add features I didn't ask for;
if something is unclear, ask me instead of guessing.
