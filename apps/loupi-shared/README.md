# @loupi/shared

Loupi configuration for Loom. Nothing in `@loom/*` imports this package.

- `sites` — Club at `loupi.local` (`loupiclub`) and Org at `loupiorg.local`. The admin hostname is `loupibuilder.local`. The C++ applications are `app.loupiclub.local` and `app.loupiorg.local`.
- `createLoupiLoom({ readOnly })` — opens the local `content/` volumes. Set `LOOM_CONTENT_ROOT` when the process is not running inside this repository.
- `resolveRequestedSite` — the public renderer uses `LOOM_SITE`. In development, `?site=` may select the other site.
