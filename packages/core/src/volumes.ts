import path from "node:path";
import { assertSlug } from "./paths";

export type VolumeLayout = {
  privateRoot: string;
  siteRoots: Record<string, string>;
};

/** Development and production both use one private volume and one content volume per site. */
export function volumeLayout(contentRoot: string, siteIds: readonly string[]): VolumeLayout {
  const siteRoots: Record<string, string> = {};
  for (const siteId of siteIds) {
    siteRoots[siteId] = path.join(contentRoot, `loom-content-${assertSlug(siteId, "site id")}`);
  }
  return {
    privateRoot: path.join(contentRoot, "loom-private"),
    siteRoots,
  };
}
