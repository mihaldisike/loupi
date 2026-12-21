import type { JsonValue } from "@loom/core";

export function asString(value: JsonValue | undefined): string {
  return typeof value === "string" ? value : "";
}

export function asNumber(value: JsonValue | undefined, fallback: number): number {
  if (typeof value === "number" && Number.isFinite(value)) return value;
  if (typeof value === "string" && value.trim() !== "") {
    const parsed = Number(value);
    if (Number.isFinite(parsed)) return parsed;
  }
  return fallback;
}

export function asRecords(value: JsonValue | undefined): Record<string, JsonValue>[] {
  if (!Array.isArray(value)) return [];
  const records: Record<string, JsonValue>[] = [];
  for (const item of value) {
    if (typeof item === "object" && item !== null && !Array.isArray(item)) records.push(item);
  }
  return records;
}

export function recordString(record: Record<string, JsonValue>, key: string): string {
  const value = record[key];
  return typeof value === "string" ? value : "";
}

/** http(s), mailto, a same-site path, or an in-page hash. */
export function safeHref(value: string): string | null {
  const href = value.trim();
  if (href.length === 0 || /[\u0000-\u001F\u007F]/.test(href)) return null;
  if (href.startsWith("/") && !href.startsWith("//")) return href;
  if (href.startsWith("#")) return href;
  try {
    const url = new URL(href);
    if (url.protocol === "http:" || url.protocol === "https:" || url.protocol === "mailto:") return href;
  } catch {
    return null;
  }
  return null;
}

const COLOR = /^#(?:[0-9a-fA-F]{3}|[0-9a-fA-F]{6}|[0-9a-fA-F]{8})$/;

/** A hex color, or null. Anything else is dropped so it cannot become CSS. */
export function safeColor(value: string): string | null {
  const color = value.trim();
  return COLOR.test(color) ? color : null;
}

export function safeImageSrc(value: string): string | null {
  const src = value.trim();
  if (src.length === 0 || /[\u0000-\u001F\u007F]/.test(src)) return null;
  if (src.startsWith("/") && !src.startsWith("//")) return src;
  try {
    const url = new URL(src);
    if (url.protocol === "http:" || url.protocol === "https:") return src;
  } catch {
    return null;
  }
  return null;
}

export function mailHref(value: string): string | null {
  const email = value.trim();
  if (email.startsWith("mailto:")) return safeHref(email);
  if (email.includes("@")) return safeHref(`mailto:${email}`);
  return null;
}
