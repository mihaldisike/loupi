import { readFile } from "node:fs/promises";
import path from "node:path";
import { describe, expect, it } from "vitest";
import { pageDocumentSchema, siteConfigSchema } from "@loom/core";
import { createLoupiLoom } from "../src/loom";
import { revalidateToken, siteOrigin } from "../src/origins";
import { resolveContentRoot } from "../src/content-root";
import { applicationHosts, sites } from "../src/sites";

describe("Loupi sites", () => {
  it("matches the site schema", () => {
    expect(sites.map((site) => siteConfigSchema.parse(site).id)).toEqual(["loupiclub", "loupiorg"]);
    expect(sites.map((site) => site.hostnames[0])).toEqual(["loupi.local", "loupiorg.local"]);
    expect(applicationHosts).toEqual({ loupiclub: "app.loupiclub.local", loupiorg: "app.loupiorg.local" });
  });

  it("seeds a published home page for each site", async () => {
    const root = resolveContentRoot();
    for (const site of sites) {
      const file = path.join(root, `loom-content-${site.id}`, "index.json");
      const document = pageDocumentSchema.parse(JSON.parse(await readFile(file, "utf8")));
      expect(document.title.length).toBeGreaterThan(0);
    }
    const loom = createLoupiLoom({ readOnly: true });
    const club = await loom.listPublished("loupiclub");
    const org = await loom.listPublished("loupiorg");
    expect(club.map((page) => page.path).sort()).toEqual(["", "join", "pricing"]);
    expect(org.map((page) => page.path).sort()).toEqual([""]);
  });

  it("keeps the dev revalidate defaults out of production", () => {
    const previousNodeEnv = process.env.NODE_ENV;
    const previousOrigin = process.env.LOOM_ORIGIN_LOUPICLUB;
    const previousToken = process.env.LOOM_REVALIDATE_TOKEN;
    delete process.env.LOOM_ORIGIN_LOUPICLUB;
    delete process.env.LOOM_REVALIDATE_TOKEN;
    try {
      process.env.NODE_ENV = "development";
      expect(siteOrigin("loupiclub")).toBe("http://loupi.local");
      expect(revalidateToken()).toBe("dev-revalidate-token");
      process.env.NODE_ENV = "production";
      expect(siteOrigin("loupiclub")).toBeNull();
      expect(revalidateToken()).toBeNull();
      process.env.LOOM_REVALIDATE_TOKEN = "secret";
      expect(revalidateToken()).toBe("secret");
    } finally {
      if (previousNodeEnv === undefined) delete process.env.NODE_ENV;
      else process.env.NODE_ENV = previousNodeEnv;
      if (previousOrigin === undefined) delete process.env.LOOM_ORIGIN_LOUPICLUB;
      else process.env.LOOM_ORIGIN_LOUPICLUB = previousOrigin;
      if (previousToken === undefined) delete process.env.LOOM_REVALIDATE_TOKEN;
      else process.env.LOOM_REVALIDATE_TOKEN = previousToken;
    }
  });
});
