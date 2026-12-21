# Puck patches

Upstream is the unmodified `v0.24.0` tag in `upstream/`. `scripts/apply-puck.mjs` copies it, applies these patches in order, builds `@puckeditor/core`, and writes a browser bundle that depends only on React.

| Patch | What it changes |
|---|---|
| `0001-disable-external-and-richtext-fields.patch` | The external-data field and the built-in rich text field render a disabled notice. Page content stays in Loom's JSON. Rich text is a Loom block with its own allowlist. |

The patch does not delete the TipTap packages. Other Puck modules still import them, and the admin bundle may still contain that code. Loom blocks do not use those field types.
