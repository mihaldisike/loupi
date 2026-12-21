import { z } from "zod";

/** Lowercase slug: letters, digits, and single hyphens between them. */
export const slugSchema = z.string().regex(/^[a-z0-9]+(?:-[a-z0-9]+)*$/);

export const languageSchema = z.string().regex(/^[a-z]{2}(-[A-Z]{2})?$/);

export const isoDateTimeSchema = z.iso.datetime();

export type JsonValue =
  | null
  | string
  | number
  | boolean
  | JsonValue[]
  | { [key: string]: JsonValue };

export const jsonValueSchema: z.ZodType<JsonValue> = z.lazy(() =>
  z.union([
    z.null(),
    z.string(),
    z.number().finite(),
    z.boolean(),
    z.array(jsonValueSchema),
    z.record(z.string(), jsonValueSchema),
  ]),
);
