import { LoomError, type SiteConfig } from "@loom/core";
import { sites } from "./sites";

/** Public renderers use LOOM_SITE. In development, ?site= may select another configured site. */
export function resolveRequestedSite(querySite: string | undefined, allowOverride: boolean): SiteConfig {
  const override = allowOverride && querySite ? querySite : undefined;
  const requested = override ?? process.env.LOOM_SITE;
  if (!requested) {
    throw new LoomError("unknown_site", "LOOM_SITE is not set.");
  }
  const site = sites.find((item) => item.id === requested);
  if (!site) throw new LoomError("unknown_site", `Unknown site "${requested}".`);
  return site;
}
