import { z } from "zod";
import { isoDateTimeSchema, jsonValueSchema, slugSchema } from "./common";

export const VIEW_SCHEMA_VERSION = 1 as const;

export const fieldFormatSchema = z.enum(["number", "currency", "percent", "date", "text"]);

export const viewFieldSchema = z.object({
  key: slugSchema,
  label: z.string().min(1),
  path: z.string().min(1),
  format: fieldFormatSchema,
  limit: z.number().int().positive().optional(),
  sort: z
    .object({
      path: z.string().min(1),
      direction: z.enum(["asc", "desc"]),
    })
    .optional(),
  groupBy: z.string().min(1).optional(),
});

/**
 * Stored view definition. Array filters are added with the data-view wizard;
 * the shape below is the part section 9 already fixes (fields, refresh,
 * fallback, visibility, minimum count).
 */
export const viewDocumentSchema = z.object({
  schemaVersion: z.literal(VIEW_SCHEMA_VERSION),
  id: slugSchema,
  name: z.string().min(1),
  sourceId: slugSchema,
  fields: z.array(viewFieldSchema),
  refreshIntervalSeconds: z.number().int().positive(),
  fallback: jsonValueSchema.nullable(),
  visibility: z.enum(["public", "private"]),
  minimumCount: z.number().int().nonnegative().nullable(),
  updatedAt: isoDateTimeSchema,
  updatedBy: z.string().min(1),
});

export type ViewDocument = z.infer<typeof viewDocumentSchema>;
export type ViewField = z.infer<typeof viewFieldSchema>;
