import { execFile } from "node:child_process";
import { createHash, timingSafeEqual } from "node:crypto";
import { readFile } from "node:fs/promises";
import { promisify } from "node:util";
import { loadSites } from "@loupi/shared";
import type { EditorUser } from "./types";

const execFileAsync = promisify(execFile);
const ORG_PREFIX = "org:";

type OrgConfig = {
  pp: string;
  dbConf: {
    host: string;
    port: number;
    user: string;
    pass: string;
    defaultDB: string;
  };
};

function configPath(): string {
  return process.env.LOOM_ORG_CONFIG?.trim() || "/srv/www/loupiorg/config.json";
}

async function readOrgConfig(): Promise<OrgConfig | null> {
  try {
    const json: unknown = JSON.parse(await readFile(/*turbopackIgnore: true*/ configPath(), "utf8"));
    if (!json || typeof json !== "object") return null;
    const record = json as { pp?: unknown; dbConf?: unknown };
    const db = record.dbConf;
    if (!db || typeof db !== "object") return null;
    const conf = db as { host?: unknown; port?: unknown; user?: unknown; pass?: unknown; defaultDB?: unknown };
    if (typeof record.pp !== "string" || typeof conf.host !== "string" || typeof conf.user !== "string") return null;
    if (typeof conf.pass !== "string" || typeof conf.defaultDB !== "string" || typeof conf.port !== "number") return null;
    return {
      pp: record.pp,
      dbConf: { host: conf.host, port: conf.port, user: conf.user, pass: conf.pass, defaultDB: conf.defaultDB },
    };
  } catch {
    return null;
  }
}

/** Same construction as the C++ apps: 17-character salt plus url-safe SHA-256. */
export function orgPasswordHash(email: string, password: string, salt: string, pepper: string): string {
  const digest = createHash("sha256").update(`${salt}${email}${password}${pepper}`).digest("base64url");
  return `${salt}${digest}`;
}

export function orgPasswordMatches(email: string, password: string, stored: string, pepper: string): boolean {
  const actual = Buffer.from(orgPasswordHash(email, password, stored.slice(0, 17), pepper));
  const expected = Buffer.from(stored);
  if (actual.length !== expected.length) return false;
  return timingSafeEqual(actual, expected);
}

function sqlQuote(value: string): string {
  return `'${value.replaceAll("'", "''")}'`;
}

async function orgRow(email: string, conf: OrgConfig): Promise<{ duty: number; hashed: string } | null> {
  const sql = `SELECT duty, hashed FROM user WHERE email = ${sqlQuote(email)} LIMIT 1`;
  try {
    const { stdout } = await execFileAsync(
      "/usr/bin/mariadb",
      ["-h", conf.dbConf.host, "-P", String(conf.dbConf.port), "-u", conf.dbConf.user, "-N", "-B", "-e", sql, conf.dbConf.defaultDB],
      { env: { ...process.env, MYSQL_PWD: conf.dbConf.pass }, timeout: 4000 },
    );
    const line = stdout.trim();
    const tab = line.indexOf("\t");
    if (tab <= 0) return null;
    const duty = Number(line.slice(0, tab));
    const hashed = line.slice(tab + 1);
    if (!Number.isInteger(duty) || !hashed) return null;
    return { duty, hashed };
  } catch {
    return null;
  }
}

function staffRole(duty: number): EditorUser["role"] | null {
  if (duty === 1) return "admin";
  if (duty >= 2 && duty <= 6) return "editor";
  return null;
}

function editorFromOrg(email: string, duty: number): EditorUser | null {
  const role = staffRole(duty);
  if (!role) return null;
  const sites = role === "admin" ? [] : loadSites().map((site) => site.id);
  return { id: `${ORG_PREFIX}${email}`, email, passwordHash: "org", role, sites };
}

export async function matchOrgEditor(email: string, password: string): Promise<EditorUser | null> {
  const conf = await readOrgConfig();
  const padding = "x".repeat(60);
  if (!conf) {
    orgPasswordMatches(email, password, padding, "padding");
    return null;
  }
  const row = await orgRow(email, conf);
  const ok = orgPasswordMatches(email, password, row?.hashed ?? padding, conf.pp);
  if (!row || !ok) return null;
  return editorFromOrg(email, row.duty);
}

export async function editorById(id: string, local: EditorUser | null): Promise<EditorUser | null> {
  if (local) return local;
  if (!id.startsWith(ORG_PREFIX)) return null;
  const conf = await readOrgConfig();
  if (!conf) return null;
  const email = id.slice(ORG_PREFIX.length);
  const row = await orgRow(email, conf);
  if (!row) return null;
  return editorFromOrg(email, row.duty);
}
