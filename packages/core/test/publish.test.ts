import { mkdtemp, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import path from "node:path";
import { afterEach, describe, expect, it } from "vitest";
import { createLoom, type SiteConfig } from "../src/create-loom";
import { PUBLISHED_HISTORY_LIMIT } from "../src/constants";
import { historyDirectory } from "../src/paths";
import { historyEntrySchema } from "../src/schema/history";
import type { PageDocument } from "../src/schema/page";
import { FileContentStore } from "../src/store/file-content-store";

const directories: string[] = [];

afterEach(async () => {
  await Promise.all(directories.splice(0).map((directory) => rm(directory, { recursive: true, force: true })));
});

const site: SiteConfig = {
  id: "loupi",
  hostnames: ["loupi.local"],
  defaultLanguage: "en",
  theme: {
    colors: { background: "#fff", foreground: "#111", accent: "#0f6e56" },
    logo: "",
    fonts: { body: "system-ui", heading: "Georgia" },
  },
};

function samplePage(title: string): PageDocument {
  return {
    schemaVersion: 1,
    title,
    description: "",
    language: "en",
    updatedAt: "2026-01-01T00:00:00.000Z",
    updatedBy: "seed",
    content: { blocks: [] },
  };
}

async function loom() {
  const root = await mkdtemp(path.join(tmpdir(), "loom-publish-"));
  directories.push(root);
  const privateStore = new FileContentStore({ root: path.join(root, "private") });
  const siteStore = new FileContentStore({ root: path.join(root, "loupi") });
  return createLoom({
    sites: [site],
    store: { private: privateStore, sites: { loupi: siteStore } },
  });
}

describe("publishing", () => {
  it("writes a draft without publishing it", async () => {
    const app = await loom();
    const saved = await app.saveDraft({
      siteId: "loupi",
      pagePath: "",
      page: samplePage("Draft"),
      updatedBy: "ada",
    });
    expect(saved.ok).toBe(true);
    expect(await app.listPublished("loupi")).toEqual([]);
    expect((await app.readDraft("loupi", ""))?.document.title).toBe("Draft");
  });

  it("publishes the home page and keeps only the last 20 versions", async () => {
    const app = await loom();
    let revision: string | undefined;
    for (let index = 1; index <= PUBLISHED_HISTORY_LIMIT + 2; index += 1) {
      const result = await app.publish({
        siteId: "loupi",
        pagePath: "",
        page: samplePage(`Version ${index}`),
        publishedBy: "ada",
        ...(revision === undefined ? {} : { expectedRevision: revision }),
      });
      expect(result.ok).toBe(true);
      if (result.ok) {
        revision = result.revision;
        expect(result.revalidate).toEqual({ siteId: "loupi", paths: ["/"] });
      }
    }
    const published = await app.readPublished("loupi", "");
    expect(published?.document.title).toBe(`Version ${PUBLISHED_HISTORY_LIMIT + 2}`);
    const history = await app.config.store.private.list(historyDirectory("loupi", ""));
    expect(history).toHaveLength(PUBLISHED_HISTORY_LIMIT);
    const titles: string[] = [];
    for (const entry of history) {
      const record = await app.config.store.private.get(entry.path, historyEntrySchema);
      if (record) titles.push(record.document.page.title);
    }
    expect(titles).not.toContain("Version 1");
    expect(titles).toContain("Version 2");
    expect(titles).toContain(`Version ${PUBLISHED_HISTORY_LIMIT + 1}`);
  });

  it("does not overwrite a page that changed since it was opened", async () => {
    const app = await loom();
    const first = await app.publish({
      siteId: "loupi",
      pagePath: "about",
      page: samplePage("About"),
      publishedBy: "ada",
    });
    if (!first.ok) throw new Error("expected publish");
    const second = await app.publish({
      siteId: "loupi",
      pagePath: "about",
      page: samplePage("About 2"),
      publishedBy: "ada",
      expectedRevision: first.revision,
    });
    expect(second.ok).toBe(true);
    const stale = await app.publish({
      siteId: "loupi",
      pagePath: "about",
      page: samplePage("About 3"),
      publishedBy: "ada",
      expectedRevision: first.revision,
    });
    expect(stale.ok).toBe(false);
    expect((await app.readPublished("loupi", "about"))?.document.title).toBe("About 2");
  });
});
