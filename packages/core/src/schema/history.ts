import { z } from "zod";
import { isoDateTimeSchema, slugSchema } from "./common";
import { pageDocumentSchema } from "./page";

export const HISTORY_SCHEMA_VERSION = 1 as const;

export const historyEntrySchema = z.object({
  schemaVersion: z.literal(HISTORY_SCHEMA_VERSION),
  siteId: slugSchema,
  path: z.string(),
  publishedAt: isoDateTimeSchema,
  publishedBy: z.string().min(1),
  page: pageDocumentSchema,
});

export type HistoryEntry = z.infer<typeof historyEntrySchema>;
