"use server";

import { LoomError } from "@loom/core";
import { fetchVariableValues, variablesDocumentSchema, writeVariables } from "@loupi/shared";
import { editorForSite } from "../../auth/guard";

export async function saveVariablesAction(siteId: string, input: unknown) {
  const gate = await editorForSite(siteId);
  if (!gate.ok) return gate;
  const parsed = variablesDocumentSchema.safeParse(input);
  if (!parsed.success) return { ok: false as const, message: parsed.error.issues[0]?.message ?? "Invalid variables." };
  try {
    await writeVariables(siteId, parsed.data.variables);
    return { ok: true as const };
  } catch (error) {
    if (error instanceof LoomError) return { ok: false as const, message: error.message };
    throw error;
  }
}

export async function fetchVariableAction(siteId: string, sourceEnv: string, sourcePath: string) {
  const gate = await editorForSite(siteId);
  if (!gate.ok) return gate;
  try {
    const values = await fetchVariableValues(sourceEnv, sourcePath);
    return { ok: true as const, values };
  } catch (error) {
    if (error instanceof LoomError) return { ok: false as const, message: "Could not read that source." };
    if (typeof error === "object" && error !== null && "digest" in error) throw error;
    return { ok: false as const, message: "Could not read that source." };
  }
}
