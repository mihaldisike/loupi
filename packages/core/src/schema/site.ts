import { z } from "zod";
import { languageSchema, slugSchema } from "./common";

export const siteConfigSchema = z.object({
  id: slugSchema,
  hostnames: z.array(z.string().min(1)).min(1),
  defaultLanguage: languageSchema,
  theme: z.object({
    colors: z.object({
      background: z.string().min(1),
      foreground: z.string().min(1),
      accent: z.string().min(1),
    }),
    logo: z.string(),
    fonts: z.object({
      body: z.string().min(1),
      heading: z.string().min(1),
    }),
  }),
});

export type SiteConfig = z.infer<typeof siteConfigSchema>;
