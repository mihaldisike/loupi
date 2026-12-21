import { createLoom, FileContentStore, LoomError, volumeLayout, type Loom } from "@loom/core";
import { resolveContentRoot } from "./content-root";
import { loadSites } from "./registry";

let readOnlyLoom: Loom | undefined;

export function createLoupiLoom(options?: { readOnly?: boolean }): Loom {
  const readOnly = options?.readOnly ?? false;
  if (readOnly && readOnlyLoom) return readOnlyLoom;
  const loom = buildLoupiLoom(readOnly);
  if (readOnly) readOnlyLoom = loom;
  return loom;
}

function buildLoupiLoom(readOnly: boolean): Loom {
  const sites = loadSites();
  const layout = volumeLayout(
    resolveContentRoot(),
    sites.map((site) => site.id),
  );
  const siteStores: Record<string, FileContentStore> = {};
  for (const site of sites) {
    const root = layout.siteRoots[site.id];
    if (!root) {
      throw new LoomError("invalid_config", `Missing content volume for ${site.id}.`);
    }
    siteStores[site.id] = new FileContentStore({ root, readOnly });
  }
  return createLoom({
    sites,
    store: {
      private: new FileContentStore({ root: layout.privateRoot, readOnly }),
      sites: siteStores,
    },
  });
}
