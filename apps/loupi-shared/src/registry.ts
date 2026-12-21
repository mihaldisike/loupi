import { existsSync, readFileSync } from "node:fs";
import path from "node:path";
import { LoomError, siteConfigSchema, type SiteConfig } from "@loom/core";
import { resolveContentRoot } from "./content-root";
import { sites as builtinSites } from "./sites";

export function sitesRegistryPath(): string {
  return path.join(resolveContentRoot(), "loom-private", "sites.json");
}

/** Built-in sites, plus any sites added from the editor. */
export function loadSites(): readonly SiteConfig[] {
  const file = sitesRegistryPath();
  if (!existsSync(file)) return builtinSites;
  let json: unknown;
  try {
    json = JSON.parse(readFileSync(file, "utf8"));
  } catch {
    throw new LoomError("invalid_document", "sites.json is not valid JSON.");
  }
  if (!json || typeof json !== "object" || !("sites" in json) || !Array.isArray(json.sites)) {
    throw new LoomError("invalid_document", "sites.json is invalid.");
  }
  const seen = new Set(builtinSites.map((site) => site.id));
  const extra: SiteConfig[] = [];
  for (const item of json.sites) {
    const site = siteConfigSchema.parse(item);
    if (seen.has(site.id)) throw new LoomError("invalid_document", `Duplicate site "${site.id}".`);
    seen.add(site.id);
    extra.push(site);
  }
  return [...builtinSites, ...extra];
}
