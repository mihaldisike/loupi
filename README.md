# Loupi

Loupi's sites are built on **Loom**, a reusable TypeScript page builder. The public pages and the admin editor share `@loom/blocks`. Drag a block in the admin, save a draft or publish, and the public site renders that same block. `@loom/*` has no Loupi-specific code; Loupi configuration lives in `apps/loupi-shared`. Page creation, auth, data views, media uploads, and Incus deployment are not in this tree yet.

## Run

Node **26.13.1** (see `.nvmrc`) and pnpm **12.18.0**.

The live names are nginx. It forwards them to three production processes that systemd keeps running, so no terminal has to stay open.

| Name | URL | Service |
|---|---|---|
| Club | http://loupi.local | `loupi-club` on 127.0.0.1:3000 |
| Org | http://loupiorg.local | `loupi-org` on 127.0.0.1:3001 |
| Editor | http://loupibuilder.local | `loupi-admin` on 127.0.0.1:3100 |

Nginx config: `deploy/nginx/loupi.conf`. Service files: `deploy/systemd/`. Shared settings, including the publish token, live in `/etc/loupi/loupi.env`. The club member app (C++/Qt) lives in `apps/member-app` and is served at `http://app.loupiclub.local`; `/srv/www/loupiclub` is a link to it, so its service and nginx paths are unchanged. Build it with `make -j$(nproc)` in `apps/member-app/build` (it needs the rbk library at `/srv/www/diter/rbk`). The org app is a separate project at `http://app.loupiorg.local`.

`pnpm dev` is only for working on the code. It uses the same ports, so stop the three services first.

```bash
pnpm typecheck
pnpm lint
pnpm test
pnpm build
```

## Layout

```
packages/core        @loom/core     schemas, content store, publish contract
packages/blocks      @loom/blocks   layout and content blocks, used by the site and the editor
packages/editor      @loom/editor   drag-and-drop editor; the only package that imports Puck
apps/loupi-shared    @loupi/shared  sites.config and volume wiring
apps/loupi-backend                      admin app
apps/loupi-site                         public renderer (one build, LOOM_SITE selects the site)
content/loom-private                    drafts, history, views (private volume)
content/loom-content-<site>            published pages (site volume)
```

The first `pnpm dev` or `pnpm build` copies vendored Puck, applies `packages/editor/vendor/puck/patches`, and writes a browser bundle. Upstream in `vendor/puck/upstream` stays unmodified. The public site does not depend on `@loom/editor`.

Publishing sends `POST /api/revalidate` with `Authorization: Bearer <token>`. Outside production the token is `dev-revalidate-token` unless `LOOM_REVALIDATE_TOKEN` is set. Production must set that token and `LOOM_ORIGIN_LOUPICLUB` / `LOOM_ORIGIN_LOUPIORG`, or the publish still saves and reports that the site was not refreshed. Dev origins are `http://loupi.local` for Club and `http://loupiorg.local` for Org.

Published pages are `<path>.json`. The home page is `index.json`. Drafts and the last 20 published copies live under `content/loom-private`. A save that was opened against an older revision is refused and reported; the file is not overwritten.

Dependency installs require a release to be at least 3 days old (`minimumReleaseAge: 4320` minutes). Install scripts run only for packages listed under `allowBuilds` in `pnpm-workspace.yaml` (the pnpm 12 name of the `onlyBuiltDependencies` allowlist).

Pinned versions are the newest stable releases that pass that age gate: Next.js 16.4.5, React 19.3.1, Zod 4.6.7. TypeScript is 6.0.3 because that is the newest release the current `typescript-eslint` (8.72.2, also inside the age gate) can parse. TypeScript 7.0.2 is newer, and the eslint release that understands it is not three days old yet.
