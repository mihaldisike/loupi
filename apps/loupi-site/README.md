# @loupi/site

One public renderer build. `LOOM_SITE` chooses `loupiclub` or `loupiorg`. The process only reads the site volume.

Development runs it twice: port **3000** for Club, port **3001** for Org. `?site=` can override the site while `NODE_ENV` is not `production`.

The home page is the seeded `index.json`. Block components from `@loom/blocks` are not in this phase; the renderer shows the JSON page's text fields directly.
