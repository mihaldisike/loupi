import { safeHref } from "./value";

const ALLOWED = new Set(["p", "br", "strong", "em", "a", "ul", "ol", "li", "h2", "h3", "blockquote"]);

function readHref(attrs: string): string | null {
  const match = /\bhref\s*=\s*(?:"([^"]*)"|'([^']*)'|([^\s"'>]+))/i.exec(attrs);
  return match?.[1] ?? match?.[2] ?? match?.[3] ?? null;
}

function escapeAttr(value: string): string {
  return value.replaceAll("&", "&amp;").replaceAll('"', "&quot;").replaceAll("<", "&lt;");
}

/** Keep an allowlist of tags. Anchors keep only a safe href. Every other attribute is dropped. */
export function sanitizeRichText(input: string): string {
  const stripped = input
    .replace(/<!--[\s\S]*?-->/g, "")
    .replace(/<script\b[^>]*>[\s\S]*?<\/script>/gi, "")
    .replace(/<style\b[^>]*>[\s\S]*?<\/style>/gi, "");
  return stripped.replace(/<\/?([a-zA-Z0-9]+)([^>]*)>/g, (match, rawTag: string, rawAttrs: string) => {
    const tag = rawTag.toLowerCase();
    if (!ALLOWED.has(tag)) return "";
    if (match.startsWith("</")) return `</${tag}>`;
    if (tag === "br") return "<br>";
    if (tag === "a") {
      const href = readHref(rawAttrs);
      const safe = href ? safeHref(href) : null;
      return safe ? `<a href="${escapeAttr(safe)}">` : "<a>";
    }
    return `<${tag}>`;
  });
}
