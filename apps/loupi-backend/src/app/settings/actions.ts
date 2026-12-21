"use server";

import { LoomError } from "@loom/core";
import { projectsDocumentSchema, writeProjects } from "../../projects";
import { editorForSite } from "../../auth/guard";

export async function saveProjectsAction(siteId: string, input: unknown) {
  const gate = await editorForSite(siteId);
  if (!gate.ok) return gate;
  const parsed = projectsDocumentSchema.safeParse(input);
  if (!parsed.success) return { ok: false as const, message: parsed.error.issues[0]?.message ?? "Invalid projects." };
  try {
    await writeProjects(siteId, parsed.data.projects);
    return { ok: true as const };
  } catch (error) {
    if (error instanceof LoomError) return { ok: false as const, message: error.message };
    throw error;
  }
}
