"use server";

import { mkdir, writeFile } from "node:fs/promises";
import path from "node:path";
import { pageDocumentSchema, slugSchema } from "@loom/core";
import { loadSites, resolveContentRoot } from "@loupi/shared";
import { redirect } from "next/navigation";
import { z } from "zod";
import { readSessionUser } from "../../auth/session";
import { addSite, createUser, listUsers, updateUser } from "../../auth/users";

function fail(message: string): never {
  redirect(`/access?error=${encodeURIComponent(message)}`);
}

function rethrowRedirect(error: unknown): void {
  if (typeof error === "object" && error !== null && "digest" in error && String(error.digest).startsWith("NEXT_REDIRECT")) {
    throw error;
  }
}

async function requireAdmin() {
  const user = await readSessionUser();
  if (!user) redirect("/login");
  if (user.role !== "admin") redirect("/");
  return user;
}

function sitesFromForm(formData: FormData, role: "admin" | "editor"): string[] {
  if (role === "admin") return [];
  const known = new Set(loadSites().map((site) => site.id));
  const selected = formData.getAll("sites").filter((value): value is string => typeof value === "string");
  if (selected.length === 0) fail("Choose at least one site this person can edit.");
  if (selected.some((siteId) => !known.has(siteId))) fail("Choose a site that exists.");
  return selected;
}

export async function addSiteAction(formData: FormData) {
  await requireAdmin();
  const id = slugSchema.safeParse(String(formData.get("id") ?? "").trim().toLowerCase());
  if (!id.success) fail("Use a short site id, like letters and hyphens.");
  try {
    const site = await addSite(id.data, String(formData.get("hostname") ?? ""));
    const root = path.join(resolveContentRoot(), `loom-content-${site.id}`);
    await mkdir(root, { recursive: true });
    const home = path.join(root, "index.json");
    const document = pageDocumentSchema.parse({
      schemaVersion: 1,
      title: "Home",
      description: "",
      language: site.defaultLanguage,
      updatedAt: new Date().toISOString(),
      updatedBy: "editor",
      content: {
        blocks: [
          {
            id: "home-hero",
            type: "hero",
            props: { eyebrow: "", title: "Home", subtitle: "", image: "", buttons: [] },
          },
        ],
      },
    });
    try {
      await writeFile(home, `${JSON.stringify(document, null, 2)}\n`, { flag: "wx" });
    } catch (error) {
      const code = typeof error === "object" && error && "code" in error ? error.code : undefined;
      if (code !== "EEXIST") throw error;
    }
  } catch (error) {
    rethrowRedirect(error);
    fail("Could not add the site.");
  }
  redirect("/access?notice=Site+added");
}

const personSchema = z.object({
  email: z.string().trim().email().toLowerCase(),
  password: z.string().min(8),
  role: z.enum(["admin", "editor"]),
});

export async function addUserAction(formData: FormData) {
  await requireAdmin();
  const parsed = personSchema.safeParse({
    email: formData.get("email"),
    password: formData.get("password"),
    role: formData.get("role"),
  });
  if (!parsed.success) fail("Use an email, a role, and a password of at least 8 characters.");
  try {
    await createUser({
      email: parsed.data.email,
      password: parsed.data.password,
      role: parsed.data.role,
      sites: sitesFromForm(formData, parsed.data.role),
    });
  } catch (error) {
    rethrowRedirect(error);
    fail("Could not add that person.");
  }
  redirect("/access?notice=Person+added");
}

export async function updateUserAction(formData: FormData) {
  await requireAdmin();
  const id = String(formData.get("id") ?? "");
  const role = z.enum(["admin", "editor"]).safeParse(formData.get("role"));
  if (!role.success) fail("Choose a role.");
  const password = String(formData.get("password") ?? "");
  if (password && password.length < 8) fail("A new password needs at least 8 characters.");
  const users = await listUsers();
  if (!users.some((user) => user.id === id)) fail("That person is not in the editor.");
  try {
    await updateUser({
      id,
      role: role.data,
      sites: sitesFromForm(formData, role.data),
      ...(password ? { password } : {}),
    });
  } catch (error) {
    rethrowRedirect(error);
    fail("Could not save that person.");
  }
  redirect("/access?notice=Saved");
}
