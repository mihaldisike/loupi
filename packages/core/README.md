# @loom/core

Page, site, and view contracts, schema migrations, and the file content store. This package has no React and no Next.js.

## Public API

`createLoom({ sites, store })` checks the site list and returns read, draft, and publish helpers. Later phases add blocks, data sources, auth, and templates on this same object.

`FileContentStore` implements `ContentStore`: `list`, `get`, `save`, `delete`, `move`, and `watch`. Writes are a temp file plus rename, taken under a per-file lock. A save that passes `expectedRevision` is refused when the file changed, and the result reports the conflict. Paths that escape the root, including through a symlink, are rejected.

## Files

| Location | Contents |
|---|---|
| `loom-content-<site>/<path>.json` | Published page. The home page is `index.json`. |
| `loom-private/<site>/drafts/<path>.json` | Draft of that page. |
| `loom-private/.history/<site>/<_index or path>/<timestamp>.json` | Previous published copies. The newest 20 are kept. |
| `loom-private/<site>/_views/<viewId>.json` | View definition (engine in a later phase). |
| `loom-content-<site>/_data/<viewId>.json` | View snapshot (engine in a later phase). |

Page JSON is Loom's own document: `schemaVersion`, title, description, language, `updatedAt`, `updatedBy`, and `content.blocks`. A block is `{ id, type, props, slots? }`. Slugs are lowercase `a-z`, `0-9`, and single hyphens.

Every stored document has `schemaVersion`. `applyMigrations` runs the chain up to the version this build understands and refuses anything newer.

`publish` writes the page into the site store, archives the previous copy, and returns the revalidate body (`siteId` and paths). The HTTP call to `POST /api/revalidate` with an `authorization` bearer token is not made here.

## Volume layout

`volumeLayout(contentRoot, siteIds)` maps a content directory to `loom-private` and `loom-content-<siteId>`, which is the same shape the Incus volumes will use.
