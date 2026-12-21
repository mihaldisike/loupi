"use server";

import {
  blockNodeSchema,
  LoomError,
  pageDocumentSchema,
  REVALIDATE_PATH,
  REVALIDATE_TOKEN_HEADER,
  type PageDocument,
  type RevalidateRequest,
} from "@loom/core";
import { createLoupiLoom, revalidateToken, siteOrigin } from "@loupi/shared";
import { revalidatePath } from "next/cache";
import { redirect } from "next/navigation";
import { z } from "zod";
import { editorForSite } from "../../auth/guard";

const inputSchema = z.object({
  siteId: z.string().min(1),
  pagePath: z.string(),
  expectedRevision: z.string().min(1).optional(),
  title: z.string(),
  description: z.string(),
  language: z.string(),
  updatedAt: z.string(),
  blocks: z.array(blockNodeSchema),
});

function invalid(message: string) {
  return { ok: false as const, message };
}

function readPage(input: z.infer<typeof inputSchema>): { ok: true; page: PageDocument } | { ok: false; message: string } {
  const parsed = pageDocumentSchema.safeParse({
    schemaVersion: 1,
    title: input.title,
    description: input.description,
    language: input.language,
    updatedAt: input.updatedAt,
    updatedBy: "editor",
    content: { blocks: input.blocks },
  });
  if (!parsed.success) return invalid(parsed.error.issues[0]?.message ?? "Invalid page.");
  return { ok: true, page: parsed.data };
}

async function refreshSite(request: RevalidateRequest): Promise<string | undefined> {
  const origin = siteOrigin(request.siteId);
  if (!origin) return "Published, but no site origin is configured to refresh.";
  const token = revalidateToken();
  if (!token) return "Published. The live page will refresh on its own.";
  try {
    const response = await fetch(`${origin}${REVALIDATE_PATH}`, {
      method: "POST",
      headers: {
        "content-type": "application/json",
        [REVALIDATE_TOKEN_HEADER]: `Bearer ${token}`,
      },
      body: JSON.stringify(request),
      cache: "no-store",
    });
    if (!response.ok) return "Published. The live page will refresh on its own.";
    return undefined;
  } catch {
    return "Published. The live page will refresh on its own.";
  }
}

async function authorized(input: z.infer<typeof inputSchema>) {
  const gate = await editorForSite(input.siteId);
  if (!gate.ok) return gate;
  const page = readPage(input);
  if (!page.ok) return page;
  return { ok: true as const, page: { ...page.page, updatedBy: gate.user.email }, user: gate.user };
}

export async function saveDraftAction(input: unknown) {
  const parsed = inputSchema.safeParse(input);
  if (!parsed.success) return invalid(parsed.error.issues[0]?.message ?? "Invalid page.");
  const page = await authorized(parsed.data);
  if (!page.ok) return page;
  try {
    const result = await createLoupiLoom().saveDraft({
      siteId: parsed.data.siteId,
      pagePath: parsed.data.pagePath,
      page: page.page,
      updatedBy: page.user.email,
      ...(parsed.data.expectedRevision ? { expectedRevision: parsed.data.expectedRevision } : {}),
    });
    if (!result.ok) return invalid("This page changed since you opened it. Reload and try again.");
    return { ok: true as const, revision: result.revision };
  } catch (error) {
    if (error instanceof LoomError) return invalid(error.message);
    throw error;
  }
}

const createSchema = z.object({
  siteId: z.string().min(1),
  title: z.string().trim().min(1).max(120),
  pagePath: z.string().trim().min(1).max(80),
});

function normalizePath(value: string): string {
  return value
    .trim()
    .toLowerCase()
    .replace(/^\/+|\/+$/g, "")
    .replace(/\s+/g, "-");
}

export async function createPageAction(formData: FormData) {
  const siteId = String(formData.get("siteId") ?? "");
  const back = `/edit/${encodeURIComponent(siteId)}/new`;
  const parsed = createSchema.safeParse({
    siteId,
    title: String(formData.get("title") ?? ""),
    pagePath: normalizePath(String(formData.get("pagePath") ?? "")),
  });
  if (!parsed.success) redirect(`${back}?error=${encodeURIComponent(parsed.error.issues[0]?.message ?? "Invalid page.")}`);
  if (parsed.data.pagePath === "new") {
    redirect(`${back}?error=${encodeURIComponent("Choose a different path.")}`);
  }
  const gate = await editorForSite(parsed.data.siteId);
  if (!gate.ok) redirect(`${back}?error=${encodeURIComponent(gate.message)}`);
  const loom = createLoupiLoom();
  try {
    const existing = await loom.readPublished(parsed.data.siteId, parsed.data.pagePath);
    if (existing) redirect(`${back}?error=${encodeURIComponent("That path is already a page.")}`);
    const site = loom.site(parsed.data.siteId);
    const result = await loom.publish({
      siteId: parsed.data.siteId,
      pagePath: parsed.data.pagePath,
      publishedBy: gate.user.email,
      page: {
        schemaVersion: 1,
        title: parsed.data.title,
        description: "",
        language: site.defaultLanguage,
        updatedAt: new Date().toISOString(),
        updatedBy: gate.user.email,
        content: {
          blocks: [
            {
              id: "hero",
              type: "hero",
              props: {
                eyebrow: "",
                title: parsed.data.title,
                subtitle: "",
                image: "",
                buttons: [],
              },
            },
          ],
        },
      },
    });
    if (!result.ok) redirect(`${back}?error=${encodeURIComponent("That page could not be created.")}`);
    const notice = await refreshSite(result.revalidate);
    revalidatePath("/", "layout");
    const query = notice ? `?notice=${encodeURIComponent(notice)}` : "";
    redirect(`/edit/${parsed.data.siteId}/${parsed.data.pagePath}${query}`);
  } catch (error) {
    if (typeof error === "object" && error !== null && "digest" in error && String(error.digest).startsWith("NEXT_REDIRECT")) throw error;
    if (error instanceof LoomError) redirect(`${back}?error=${encodeURIComponent(error.message)}`);
    throw error;
  }
}

export async function publishPageAction(input: unknown) {
  const parsed = inputSchema.safeParse(input);
  if (!parsed.success) return invalid(parsed.error.issues[0]?.message ?? "Invalid page.");
  const page = await authorized(parsed.data);
  if (!page.ok) return page;
  try {
    const result = await createLoupiLoom().publish({
      siteId: parsed.data.siteId,
      pagePath: parsed.data.pagePath,
      page: page.page,
      publishedBy: page.user.email,
      ...(parsed.data.expectedRevision ? { expectedRevision: parsed.data.expectedRevision } : {}),
    });
    if (!result.ok) return invalid("This page changed since you opened it. Reload and try again.");
    const notice = await refreshSite(result.revalidate);
    return notice ? { ok: true as const, revision: result.revision, notice } : { ok: true as const, revision: result.revision };
  } catch (error) {
    if (error instanceof LoomError) return invalid(error.message);
    throw error;
  }
}
