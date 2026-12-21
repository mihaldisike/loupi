import path from "node:path";
import { LoomError } from "./errors";
import { slugSchema } from "./schema/common";

const STORE_SEGMENT = /^(?:\.history|[A-Za-z0-9_][A-Za-z0-9._-]*)$/;

export function assertSlug(value: string, label = "slug"): string {
  const parsed = slugSchema.safeParse(value);
  if (!parsed.success) {
    throw new LoomError("invalid_slug", `${label} must be lowercase a-z, 0-9, and single hyphens.`);
  }
  return parsed.data;
}

/** Page paths are empty (the home page) or slash-separated slugs. */
export function assertPagePath(pagePath: string): string {
  if (pagePath === "") return "";
  if (pagePath.startsWith("/") || pagePath.endsWith("/") || pagePath.includes("//")) {
    throw new LoomError("invalid_slug", "Page path must be slash-separated slugs.");
  }
  for (const segment of pagePath.split("/")) {
    assertSlug(segment, "path segment");
  }
  return pagePath;
}

/**
 * Relative store path. Rejects traversal, absolute paths, and empty segments.
 * Allows the private `.history` directory and `_` system folders such as `_data`.
 */
export function assertStorePath(filePath: string): string {
  if (filePath.length === 0 || filePath.includes("\0")) {
    throw new LoomError("invalid_path", "Path is empty or contains a null byte.");
  }
  if (filePath.startsWith("/") || filePath.startsWith("\\") || filePath.includes("\\")) {
    throw new LoomError("invalid_path", "Path must be relative to the content root.");
  }
  const segments = filePath.split("/");
  if (segments.some((segment) => segment.length === 0)) {
    throw new LoomError("invalid_path", "Path contains an empty segment.");
  }
  for (const segment of segments) {
    if (segment === "." || segment === ".." || !STORE_SEGMENT.test(segment)) {
      throw new LoomError("invalid_path", `Path segment "${segment}" is not allowed.`);
    }
  }
  return segments.join("/");
}

export function pagePathToFile(pagePath: string): string {
  const safe = assertPagePath(pagePath);
  return safe === "" ? "index.json" : `${safe}.json`;
}

export function fileToPagePath(filePath: string): string | null {
  let safe: string;
  try {
    safe = assertStorePath(filePath);
  } catch {
    return null;
  }
  if (!safe.endsWith(".json")) return null;
  if (safe.split("/").some((segment) => segment.startsWith("_") || segment.startsWith("."))) {
    return null;
  }
  if (safe === "index.json") return "";
  const pagePath = safe.slice(0, -".json".length);
  try {
    return assertPagePath(pagePath);
  } catch {
    return null;
  }
}

export function draftFilePath(siteId: string, pagePath: string): string {
  return `${assertSlug(siteId, "site id")}/drafts/${pagePathToFile(pagePath)}`;
}

export function historyDirectory(siteId: string, pagePath: string): string {
  const encoded = pagePath === "" ? "_index" : assertPagePath(pagePath);
  return `.history/${assertSlug(siteId, "site id")}/${encoded}`;
}

export function absoluteInside(rootReal: string, relativePath: string): string {
  const absolute = path.resolve(rootReal, relativePath);
  const back = path.relative(rootReal, absolute);
  if (back.startsWith("..") || path.isAbsolute(back)) {
    throw new LoomError("invalid_path", "Path escapes the content root.");
  }
  return absolute;
}
