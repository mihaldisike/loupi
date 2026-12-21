import { z } from "zod";
import { isoDateTimeSchema, jsonValueSchema, languageSchema, type JsonValue } from "./common";

export const PAGE_SCHEMA_VERSION = 1 as const;

export const blockIdSchema = z.string().regex(/^[A-Za-z0-9_-]{1,80}$/);
export const blockTypeSchema = z.string().regex(/^[a-z0-9-]+$/);

export type BlockNode = {
  id: string;
  type: string;
  props: Record<string, JsonValue>;
  slots?: Record<string, BlockNode[]>;
};

export const blockNodeSchema: z.ZodType<BlockNode> = z.lazy(() =>
  z.object({
    id: blockIdSchema,
    type: blockTypeSchema,
    props: z.record(z.string(), jsonValueSchema),
    slots: z.record(z.string(), z.array(blockNodeSchema)).optional(),
  }),
);

export const pageDocumentSchema = z.object({
  schemaVersion: z.literal(PAGE_SCHEMA_VERSION),
  title: z.string().min(1),
  description: z.string(),
  language: languageSchema,
  updatedAt: isoDateTimeSchema,
  updatedBy: z.string().min(1),
  content: z.object({
    blocks: z.array(blockNodeSchema),
  }),
});

export type PageDocument = z.infer<typeof pageDocumentSchema>;
