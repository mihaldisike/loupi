import { randomBytes } from "node:crypto";
import { mkdir, readFile, rename, writeFile } from "node:fs/promises";
import path from "node:path";
import { LoomError, siteConfigSchema, type SiteConfig } from "@loom/core";
import { loadSites, resolveContentRoot, sitesRegistryPath } from "@loupi/shared";
import { z } from "zod";
import { hashPassword } from "./passwords";
import type { EditorRole, EditorUser } from "./types";

const userSchema = z.object({
  id: z.string().min(1),
  email: z.string().email(),
  passwordHash: z.string().min(1),
  role: z.enum(["admin", "editor"]),
  sites: z.array(z.string().min(1)),
});

const usersFileSchema = z.object({
  schemaVersion: z.literal(1),
  users: z.array(userSchema),
});

const hostnameSchema = z
  .string()
  .trim()
  .toLowerCase()
  .regex(/^[a-z0-9](?:[a-z0-9-]*[a-z0-9])?(?:\.[a-z0-9](?:[a-z0-9-]*[a-z0-9])?)+$/);

function privateRoot(): string {
  return path.join(resolveContentRoot(), "loom-private");
}

function usersPath(): string {
  return path.join(privateRoot(), "users.json");
}

async function writeJson(file: string, value: unknown): Promise<void> {
  await mkdir(path.dirname(file), { recursive: true });
  const temporary = `${file}.${process.pid}.tmp`;
  await writeFile(temporary, `${JSON.stringify(value, null, 2)}\n`);
  await rename(temporary, file);
}

export async function listUsers(): Promise<EditorUser[]> {
  try {
    const json: unknown = JSON.parse(await readFile(usersPath(), "utf8"));
    const parsed = usersFileSchema.safeParse(json);
    if (!parsed.success) throw new LoomError("invalid_document", "users.json is invalid.");
    return parsed.data.users;
  } catch (error) {
    if (error instanceof LoomError) throw error;
    const code = typeof error === "object" && error && "code" in error ? error.code : undefined;
    if (code === "ENOENT") return [];
    throw error;
  }
}

export async function findUserByEmail(email: string): Promise<EditorUser | null> {
  const users = await listUsers();
  return users.find((user) => user.email === email) ?? null;
}

export async function findUserById(id: string): Promise<EditorUser | null> {
  const users = await listUsers();
  return users.find((user) => user.id === id) ?? null;
}

async function saveUsers(users: EditorUser[]): Promise<void> {
  await writeJson(usersPath(), { schemaVersion: 1, users });
}

export async function createUser(input: {
  email: string;
  password: string;
  role: EditorRole;
  sites: string[];
}): Promise<EditorUser> {
  const users = await listUsers();
  if (users.some((user) => user.email === input.email)) {
    throw new LoomError("conflict", "That email is already used.");
  }
  const user: EditorUser = {
    id: randomBytes(8).toString("hex"),
    email: input.email,
    passwordHash: hashPassword(input.password),
    role: input.role,
    sites: input.role === "admin" ? [] : input.sites,
  };
  users.push(user);
  await saveUsers(users);
  return user;
}

export async function updateUser(input: {
  id: string;
  role: EditorRole;
  sites: string[];
  password?: string;
}): Promise<void> {
  const users = await listUsers();
  const index = users.findIndex((user) => user.id === input.id);
  const current = users[index];
  if (!current) throw new LoomError("not_found", "That person is not in the editor.");
  const admins = users.filter((user) => user.role === "admin");
  if (current.role === "admin" && input.role !== "admin" && admins.length === 1) {
    throw new LoomError("conflict", "The last admin has to stay an admin.");
  }
  const next: EditorUser = {
    ...current,
    role: input.role,
    sites: input.role === "admin" ? [] : input.sites,
  };
  if (input.password) next.passwordHash = hashPassword(input.password);
  users[index] = next;
  await saveUsers(users);
}

const font = "var(--font-sans, ui-sans-serif), system-ui, sans-serif";

export async function addSite(id: string, hostname: string): Promise<SiteConfig> {
  const host = hostnameSchema.parse(hostname);
  const site = siteConfigSchema.parse({
    id,
    hostnames: [host],
    defaultLanguage: "en",
    theme: {
      colors: { background: "#ffffff", foreground: "#0d0d0d", accent: "#111111" },
      logo: "",
      fonts: { body: font, heading: font },
    },
  });
  const existing = loadSites();
  if (existing.some((item) => item.id === site.id)) {
    throw new LoomError("conflict", "That site id is already used.");
  }
  if (existing.some((item) => item.hostnames.includes(host))) {
    throw new LoomError("conflict", "That hostname is already used.");
  }
  const file = sitesRegistryPath();
  let extra: SiteConfig[] = [];
  try {
    const json: unknown = JSON.parse(await readFile(file, "utf8"));
    const parsed = z.object({ schemaVersion: z.literal(1), sites: z.array(siteConfigSchema) }).parse(json);
    extra = parsed.sites;
  } catch (error) {
    const code = typeof error === "object" && error && "code" in error ? error.code : undefined;
    if (code !== "ENOENT") throw error;
  }
  extra.push(site);
  await writeJson(file, { schemaVersion: 1, sites: extra });
  return site;
}
