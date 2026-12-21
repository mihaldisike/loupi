import { z } from "zod";
import { isoDateTimeSchema, jsonValueSchema, slugSchema } from "./common";

export const SNAPSHOT_SCHEMA_VERSION = 1 as const;

export const snapshotDocumentSchema = z.object({
  schemaVersion: z.literal(SNAPSHOT_SCHEMA_VERSION),
  viewId: slugSchema,
  generatedAt: isoDateTimeSchema,
  ok: z.boolean(),
  value: jsonValueSchema.nullable(),
  previous: jsonValueSchema.nullable(),
});

export type SnapshotDocument = z.infer<typeof snapshotDocumentSchema>;
