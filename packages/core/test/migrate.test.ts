import { describe, expect, it } from "vitest";
import { LoomError } from "../src/errors";
import { applyMigrations, type DocumentMigration } from "../src/migrate";
import { pageDocumentSchema, PAGE_SCHEMA_VERSION } from "../src/schema/page";
import { viewDocumentSchema } from "../src/schema/view";
import { pageMigrations } from "../src/migrations";
import { parseStored } from "../src/migrate";

const chain: readonly DocumentMigration[] = [
  { toVersion: 1, migrate: (document) => ({ ...document, a: 1 }) },
  { toVersion: 2, migrate: (document) => ({ ...document, b: 2 }) },
];

describe("applyMigrations", () => {
  it("runs each step until the target version", () => {
    expect(applyMigrations({ name: "old" }, chain, 2)).toEqual({
      name: "old",
      a: 1,
      b: 2,
      schemaVersion: 2,
    });
  });

  it("leaves a current document unchanged", () => {
    const document = { schemaVersion: 2, name: "current" };
    expect(applyMigrations(document, chain, 2)).toEqual(document);
  });

  it("refuses a document newer than this build", () => {
    expect(() => applyMigrations({ schemaVersion: 3 }, chain, 2)).toThrow(LoomError);
  });

  it("fails when the chain does not reach the target", () => {
    expect(() => applyMigrations({}, chain, 3)).toThrow(LoomError);
  });
});

describe("page schema", () => {
  it("stamps schemaVersion 1 onto an otherwise valid page", () => {
    const parsed = parseStored(
      {
        title: "Loupi",
        description: "",
        language: "en",
        updatedAt: "2026-01-01T00:00:00.000Z",
        updatedBy: "seed",
        content: { blocks: [] },
      },
      pageDocumentSchema,
      pageMigrations,
      PAGE_SCHEMA_VERSION,
    );
    expect(parsed.schemaVersion).toBe(1);
    expect(parsed.title).toBe("Loupi");
  });

  it("accepts a view definition", () => {
    const view = viewDocumentSchema.parse({
      schemaVersion: 1,
      id: "members-total",
      name: "Members total",
      sourceId: "club-stats",
      fields: [{ key: "members-total", label: "Members", path: "members_total", format: "number" }],
      refreshIntervalSeconds: 300,
      fallback: null,
      visibility: "public",
      minimumCount: 5,
      updatedAt: "2026-01-01T00:00:00.000Z",
      updatedBy: "seed",
    });
    expect(view.minimumCount).toBe(5);
  });
});
