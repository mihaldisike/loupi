import { matchOrgEditor } from "./org-login";
import { hashPassword, verifyPassword } from "./passwords";
import type { EditorUser } from "./types";
import { findUserByEmail } from "./users";

const paddingHash = hashPassword("loom-login-padding");

/**
 * Editor accounts in users.json win. Otherwise the org database is the shared
 * admin list: duty 1 is an admin, duties 2–6 are staff. Subscribers are refused.
 * A missing account still runs scrypt, same as a wrong password.
 */
export async function matchEditor(email: string, password: string): Promise<EditorUser | null> {
  const user = await findUserByEmail(email);
  const passwordOk = verifyPassword(password, user?.passwordHash ?? paddingHash);
  if (user) return passwordOk ? user : null;
  return matchOrgEditor(email, password);
}
