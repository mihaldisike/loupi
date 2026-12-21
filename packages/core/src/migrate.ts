import { z } from "zod";
import { LoomError, isRecord } from "./errors";

export type DocumentMigration = {
  /** Schema version this function produces. */
  toVersion: number;
  migrate: (document: Record<string, unknown>) => Record<string, unknown>;
};

export function readSchemaVersion(document: unknown): number {
  if (!isRecord(document) || !("schemaVersion" in document)) return 0;
  const version = document.schemaVersion;
  if (typeof version !== "number" || !Number.isInteger(version) || version < 0) {
    throw new LoomError("invalid_document", "schemaVersion must be a non-negative integer.");
  }
  return version;
}

export function applyMigrations(
  input: unknown,
  migrations: readonly DocumentMigration[],
  targetVersion: number,
): unknown {
  if (!isRecord(input)) {
    throw new LoomError("invalid_document", "A stored document must be a JSON object.");
  }
  let version = readSchemaVersion(input);
  if (version > targetVersion) {
    throw new LoomError(
      "unsupported_schema",
      `Document schema ${version} is newer than this build (${targetVersion}).`,
    );
  }
  let current: Record<string, unknown> = input;
  const ordered = [...migrations].sort((a, b) => a.toVersion - b.toVersion);
  for (const migration of ordered) {
    if (migration.toVersion <= version) continue;
    if (migration.toVersion > targetVersion) break;
    current = migration.migrate(current);
    version = migration.toVersion;
    current = { ...current, schemaVersion: version };
  }
  if (version !== targetVersion) {
    throw new LoomError(
      "migration_failed",
      `Migrations ended at schema ${version}, expected ${targetVersion}.`,
    );
  }
  return current;
}

export function parseStored<T>(
  input: unknown,
  schema: z.ZodType<T>,
  migrations: readonly DocumentMigration[] = [],
  targetVersion?: number,
): T {
  const migrated =
    migrations.length > 0 && targetVersion !== undefined
      ? applyMigrations(input, migrations, targetVersion)
      : input;
  const parsed = schema.safeParse(migrated);
  if (!parsed.success) {
    throw new LoomError("invalid_document", parsed.error.message);
  }
  return parsed.data;
}

/** Baseline: documents with no schemaVersion become version 1 without other changes. */
export const stampVersionOne: DocumentMigration = {
  toVersion: 1,
  migrate(document) {
    return document;
  },
};
