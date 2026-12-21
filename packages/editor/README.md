# @loom/editor

Drag-and-drop editing for a Loom page. Puck is imported only from this package.

`vendor/puck/upstream` is the unmodified v0.24.0 tag. Patches live in `vendor/puck/patches` and are applied by `scripts/apply-puck.mjs` onto a copy outside this repo. The script writes `vendor/puck/bundle`, which is gitignored apart from its type declaration. `pnpm dev` and `pnpm build` run the script first.

The public site must not depend on this package. Save and publish are callbacks supplied by the app that hosts the editor.
