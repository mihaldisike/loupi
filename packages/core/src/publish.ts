import { pageDocumentSchema, PAGE_SCHEMA_VERSION, type PageDocument } from "./schema/page";
import { historyEntrySchema } from "./schema/history";
import { pageMigrations } from "./migrations";
import { LoomError } from "./errors";
import { assertPagePath, draftFilePath, historyDirectory, pagePathToFile } from "./paths";
import type { LoomConfig } from "./create-loom";
import type { RevisionConflict, SaveResult } from "./store/types";
import { PUBLISHED_HISTORY_LIMIT } from "./constants";

export type SaveDraftInput = {
  siteId: string;
  pagePath: string;
  page: PageDocument;
  updatedBy: string;
  expectedRevision?: string;
};

export type PublishInput = {
  siteId: string;
  pagePath: string;
  page: PageDocument;
  publishedBy: string;
  expectedRevision?: string;
};

export type RevalidateRequest = {
  siteId: string;
  paths: string[];
};

export type PublishResult =
  | { ok: true; revision: string; revalidate: RevalidateRequest }
  | { ok: false; conflict: RevisionConflict };

const readOptions = { migrations: pageMigrations, targetVersion: PAGE_SCHEMA_VERSION };

export async function saveDraft(config: LoomConfig, input: SaveDraftInput): Promise<SaveResult> {
  const siteId = knownSiteId(config, input.siteId);
  const page = stampPage(input.page, input.updatedBy);
  return config.store.private.save(draftFilePath(siteId, input.pagePath), page, pageDocumentSchema, {
    expectedRevision: input.expectedRevision,
  });
}

export async function readDraft(config: LoomConfig, siteId: string, pagePath: string) {
  return config.store.private.get(draftFilePath(knownSiteId(config, siteId), pagePath), pageDocumentSchema, readOptions);
}

export async function publishPage(config: LoomConfig, input: PublishInput): Promise<PublishResult> {
  const siteId = knownSiteId(config, input.siteId);
  const pagePath = assertPagePath(input.pagePath);
  const store = config.store.sites[siteId];
  if (!store) throw new LoomError("unknown_site", `No content store for site "${siteId}".`);
  const file = pagePathToFile(pagePath);
  const current = await store.get(file, pageDocumentSchema, readOptions);
  const publishedAt = new Date().toISOString();
  const nextPage = stampPage(input.page, input.publishedBy, publishedAt);
  const saved = await store.save(file, nextPage, pageDocumentSchema, {
    expectedRevision: input.expectedRevision,
  });
  if (!saved.ok) return saved;
  if (current) {
    const entry = historyEntrySchema.parse({
      schemaVersion: 1,
      siteId,
      path: pagePath,
      publishedAt,
      publishedBy: input.publishedBy,
      page: current.document,
    });
    const stamp = publishedAt.replaceAll(":", "-");
    await config.store.private.save(
      `${historyDirectory(siteId, pagePath)}/${stamp}.json`,
      entry,
      historyEntrySchema,
    );
    await pruneHistory(config, siteId, pagePath);
  }
  return {
    ok: true,
    revision: saved.revision,
    revalidate: {
      siteId,
      paths: [pagePath === "" ? "/" : `/${pagePath}`],
    },
  };
}

function stampPage(page: PageDocument, updatedBy: string, updatedAt = new Date().toISOString()): PageDocument {
  return pageDocumentSchema.parse({
    ...page,
    schemaVersion: PAGE_SCHEMA_VERSION,
    updatedAt,
    updatedBy,
  });
}

function knownSiteId(config: LoomConfig, siteId: string): string {
  const site = config.sites.find((item) => item.id === siteId);
  if (!site) throw new LoomError("unknown_site", `Unknown site "${siteId}".`);
  return site.id;
}

async function pruneHistory(config: LoomConfig, siteId: string, pagePath: string): Promise<void> {
  const directory = historyDirectory(siteId, pagePath);
  const listed = await config.store.private.list(directory);
  if (listed.length <= PUBLISHED_HISTORY_LIMIT) return;
  const loaded = [];
  for (const entry of listed) {
    const record = await config.store.private.get(entry.path, historyEntrySchema);
    if (record) loaded.push(record);
  }
  loaded.sort((a, b) => (a.document.publishedAt < b.document.publishedAt ? 1 : -1));
  for (const extra of loaded.slice(PUBLISHED_HISTORY_LIMIT)) {
    await config.store.private.delete(extra.path);
  }
}
