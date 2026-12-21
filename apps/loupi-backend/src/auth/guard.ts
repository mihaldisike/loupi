import { LoomError } from "@loom/core";
import { readSessionUser } from "./session";
import { canEditSite, type EditorUser } from "./types";

export async function editorForSite(siteId: string): Promise<{ ok: true; user: EditorUser } | { ok: false; message: string }> {
  const user = await readSessionUser();
  if (!user) return { ok: false, message: "Sign in again." };
  if (!canEditSite(user, siteId)) return { ok: false, message: "You cannot edit this site." };
  return { ok: true, user };
}

export function actionError(error: unknown): { ok: false; message: string } {
  if (error instanceof LoomError) return { ok: false, message: error.message };
  throw error;
}
