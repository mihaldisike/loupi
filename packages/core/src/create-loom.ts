import { LoomError } from "./errors";
import { pageMigrations } from "./migrations";
import { fileToPagePath, pagePathToFile } from "./paths";
import {
  publishPage,
  readDraft,
  saveDraft,
  type PublishInput,
  type PublishResult,
  type SaveDraftInput,
} from "./publish";
import { PAGE_SCHEMA_VERSION, pageDocumentSchema, type PageDocument } from "./schema/page";
import { siteConfigSchema, type SiteConfig } from "./schema/site";

export type { SiteConfig };
import type { ContentRecord, ContentStore, SaveResult } from "./store/types";

export type LoomConfig = {
  sites: readonly SiteConfig[];
  store: {
    private: ContentStore;
    sites: Readonly<Record<string, ContentStore>>;
  };
};

export type PublishedPageSummary = {
  path: string;
  title: string;
  language: string;
  updatedAt: string;
};

export type Loom = {
  config: LoomConfig;
  site(siteId: string): SiteConfig;
  readPublished(siteId: string, pagePath: string): Promise<ContentRecord<PageDocument> | null>;
  listPagePaths(siteId: string): Promise<string[]>;
  listPublished(siteId: string): Promise<PublishedPageSummary[]>;
  readDraft(siteId: string, pagePath: string): Promise<ContentRecord<PageDocument> | null>;
  saveDraft(input: SaveDraftInput): Promise<SaveResult>;
  publish(input: PublishInput): Promise<PublishResult>;
};

const readOptions = { migrations: pageMigrations, targetVersion: PAGE_SCHEMA_VERSION };

export function createLoom(config: LoomConfig): Loom {
  const sites = config.sites.map((site) => siteConfigSchema.parse(site));
  if (sites.length === 0) {
    throw new LoomError("invalid_config", "At least one site is required.");
  }
  const ids = new Set<string>();
  const hostnames = new Set<string>();
  for (const site of sites) {
    if (ids.has(site.id)) throw new LoomError("invalid_config", `Duplicate site id "${site.id}".`);
    ids.add(site.id);
    for (const hostname of site.hostnames) {
      const key = hostname.toLowerCase();
      if (hostnames.has(key)) throw new LoomError("invalid_config", `Duplicate hostname "${hostname}".`);
      hostnames.add(key);
    }
    if (!config.store.sites[site.id]) {
      throw new LoomError("invalid_config", `Missing content store for site "${site.id}".`);
    }
  }
  const checked: LoomConfig = { sites, store: config.store };

  return {
    config: checked,
    site(siteId) {
      const site = checked.sites.find((item) => item.id === siteId);
      if (!site) throw new LoomError("unknown_site", `Unknown site "${siteId}".`);
      return site;
    },
    readPublished(siteId, pagePath) {
      return siteStore(checked, siteId).get(pagePathToFile(pagePath), pageDocumentSchema, readOptions);
    },
    async listPagePaths(siteId) {
      const names = await siteStore(checked, siteId).listPaths();
      const paths: string[] = [];
      for (const name of names) {
        const pagePath = fileToPagePath(name);
        if (pagePath !== null) paths.push(pagePath);
      }
      return paths;
    },
    async listPublished(siteId) {
      const store = siteStore(checked, siteId);
      const names = await store.listPaths();
      const pages: PublishedPageSummary[] = [];
      for (const name of names) {
        const pagePath = fileToPagePath(name);
        if (pagePath === null) continue;
        const record = await store.get(name, pageDocumentSchema, readOptions);
        if (!record) continue;
        pages.push({
          path: pagePath,
          title: record.document.title,
          language: record.document.language,
          updatedAt: record.document.updatedAt,
        });
      }
      return pages;
    },
    readDraft(siteId, pagePath) {
      return readDraft(checked, siteId, pagePath);
    },
    saveDraft(input) {
      return saveDraft(checked, input);
    },
    publish(input) {
      return publishPage(checked, input);
    },
  };
}

function siteStore(config: LoomConfig, siteId: string): ContentStore {
  const site = config.sites.find((item) => item.id === siteId);
  const store = site ? config.store.sites[site.id] : undefined;
  if (!site || !store) throw new LoomError("unknown_site", `Unknown site "${siteId}".`);
  return store;
}
