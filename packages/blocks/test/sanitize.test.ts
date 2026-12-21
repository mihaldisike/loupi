import { describe, expect, it } from "vitest";
import { sanitizeRichText } from "../src/sanitize";

describe("sanitizeRichText", () => {
  it("keeps the allowlist and a safe link", () => {
    const html = sanitizeRichText('<h2>Hello</h2><p>Go <a href="/club">home</a> or <a href="https://example.com">out</a>.</p>');
    expect(html).toBe('<h2>Hello</h2><p>Go <a href="/club">home</a> or <a href="https://example.com">out</a>.</p>');
  });

  it("strips scripts, styles, and event handlers", () => {
    const html = sanitizeRichText('<script>alert(1)</script><style>body{}</style><p onclick="alert(1)">Hi</p><a href="javascript:alert(1)">x</a>');
    expect(html).not.toContain("script");
    expect(html).not.toContain("onclick");
    expect(html).not.toContain("javascript");
    expect(html).toContain("<p>Hi</p>");
    expect(html).toContain("<a>x</a>");
  });

  it("drops tags outside the allowlist and keeps their text", () => {
    expect(sanitizeRichText("<div><strong>Yes</strong><img src=x></div>")).toBe("<strong>Yes</strong>");
  });
});
