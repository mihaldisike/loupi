export type EditorRole = "admin" | "editor";

export type EditorUser = {
  id: string;
  email: string;
  passwordHash: string;
  role: EditorRole;
  sites: string[];
};

export function canEditSite(user: Pick<EditorUser, "role" | "sites">, siteId: string): boolean {
  return user.role === "admin" || user.sites.includes(siteId);
}
