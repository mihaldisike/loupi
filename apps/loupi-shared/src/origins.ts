import { loadSites } from "./registry";

const DEV_ORIGINS: Record<string, string> = {
  loupiclub: "http://loupi.local",
  loupiorg: "http://loupiorg.local",
};

const ORIGIN_ENV: Record<string, string> = {
  loupiclub: "LOOM_ORIGIN_LOUPICLUB",
  loupiorg: "LOOM_ORIGIN_LOUPIORG",
};

function configured(name: string | undefined): string | null {
  if (!name) return null;
  const value = process.env[name]?.trim();
  return value ? value.replace(/\/$/, "") : null;
}

/** Where the admin posts after publish. Production requires an explicit origin for the built-in sites. */
export function siteOrigin(siteId: string): string | null {
  const fromEnv = configured(ORIGIN_ENV[siteId]);
  if (fromEnv) return fromEnv;
  const dev = DEV_ORIGINS[siteId];
  if (dev && process.env.NODE_ENV !== "production") return dev;
  const host = loadSites().find((site) => site.id === siteId)?.hostnames[0];
  if (!host || DEV_ORIGINS[siteId]) return null;
  return `http://${host}`;
}

/**
 * Bearer token for POST /api/revalidate.
 * Outside production, a fixed dev token is used when LOOM_REVALIDATE_TOKEN is unset.
 */
export function revalidateToken(): string | null {
  const configuredToken = process.env.LOOM_REVALIDATE_TOKEN?.trim();
  if (configuredToken) return configuredToken;
  if (process.env.NODE_ENV === "production") return null;
  return "dev-revalidate-token";
}
