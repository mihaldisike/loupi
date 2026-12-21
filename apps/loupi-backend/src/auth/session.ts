import { createHmac, randomBytes, timingSafeEqual } from "node:crypto";
import { chmod, mkdir, readFile, rename, rm, writeFile } from "node:fs/promises";
import path from "node:path";
import { resolveContentRoot } from "@loupi/shared";
import { cookies, headers } from "next/headers";
import { editorById } from "./org-login";
import { findUserById } from "./users";
import type { EditorUser } from "./types";

const COOKIE = "loupi_session";
const WEEK_SECONDS = 60 * 60 * 24 * 7;

type Ticket = { sub: string; exp: number; jti: string };

function sessionsPath(): string {
  return path.join(resolveContentRoot(), "loom-private", "sessions.json");
}

async function withSessionLock<T>(fn: () => Promise<T>): Promise<T> {
  const lock = `${sessionsPath()}.lock`;
  await mkdir(path.dirname(lock), { recursive: true });
  for (let attempt = 0; attempt < 50; attempt += 1) {
    try {
      await mkdir(lock);
      try {
        return await fn();
      } finally {
        await rm(lock, { recursive: true, force: true });
      }
    } catch (error) {
      const code = typeof error === "object" && error && "code" in error ? error.code : undefined;
      if (code !== "EEXIST") throw error;
      await new Promise((resolve) => setTimeout(resolve, 10));
    }
  }
  throw new Error("The session list is busy.");
}

async function readSessions(): Promise<Record<string, number>> {
  try {
    const json: unknown = JSON.parse(await readFile(sessionsPath(), "utf8"));
    if (!json || typeof json !== "object") return {};
    const sessions = (json as { schemaVersion?: unknown; sessions?: unknown }).sessions;
    if ((json as { schemaVersion?: unknown }).schemaVersion !== 1 || !sessions || typeof sessions !== "object") return {};
    return sessions as Record<string, number>;
  } catch {
    return {};
  }
}

async function writeSessions(sessions: Record<string, number>): Promise<void> {
  const now = Date.now();
  for (const [id, exp] of Object.entries(sessions)) {
    if (typeof exp !== "number" || exp <= now) delete sessions[id];
  }
  const file = sessionsPath();
  await mkdir(path.dirname(file), { recursive: true });
  const temporary = `${file}.${process.pid}.tmp`;
  await writeFile(temporary, `${JSON.stringify({ schemaVersion: 1, sessions }, null, 2)}\n`);
  await rename(temporary, file);
  await chmod(file, 0o600);
}

function readTicket(token: string, secret: string): Ticket | null {
  const separator = token.lastIndexOf(".");
  if (separator <= 0) return null;
  const body = token.slice(0, separator);
  const signature = token.slice(separator + 1);
  const expected = sign(body, secret);
  const left = Buffer.from(signature);
  const right = Buffer.from(expected);
  if (left.length !== right.length || !timingSafeEqual(left, right)) return null;
  let payload: unknown;
  try {
    payload = JSON.parse(Buffer.from(body, "base64url").toString("utf8"));
  } catch {
    return null;
  }
  if (!payload || typeof payload !== "object") return null;
  const record = payload as { sub?: unknown; exp?: unknown; jti?: unknown };
  if (typeof record.sub !== "string" || typeof record.exp !== "number" || typeof record.jti !== "string") return null;
  if (record.exp < Date.now()) return null;
  return { sub: record.sub, exp: record.exp, jti: record.jti };
}

export async function issueSession(userId: string): Promise<string> {
  const ticket: Ticket = {
    sub: userId,
    exp: Date.now() + WEEK_SECONDS * 1000,
    jti: randomBytes(16).toString("base64url"),
  };
  const secret = await sessionSecret();
  await withSessionLock(async () => {
    const sessions = await readSessions();
    sessions[ticket.jti] = ticket.exp;
    await writeSessions(sessions);
  });
  const body = Buffer.from(JSON.stringify(ticket)).toString("base64url");
  return `${body}.${sign(body, secret)}`;
}

export async function revokeSession(token: string): Promise<void> {
  const ticket = readTicket(token, await sessionSecret());
  if (!ticket) return;
  await withSessionLock(async () => {
    const sessions = await readSessions();
    delete sessions[ticket.jti];
    await writeSessions(sessions);
  });
}

export async function sessionUserId(token: string): Promise<string | null> {
  const ticket = readTicket(token, await sessionSecret());
  if (!ticket) return null;
  const sessions = await readSessions();
  const exp = sessions[ticket.jti];
  if (typeof exp !== "number" || exp <= Date.now()) return null;
  return ticket.sub;
}

async function sessionSecret(): Promise<string> {
  const fromEnv = process.env.LOOM_SESSION_SECRET?.trim();
  if (fromEnv) return fromEnv;
  const file = path.join(resolveContentRoot(), "loom-private", ".session-secret");
  try {
    const existing = (await readFile(file, "utf8")).trim();
    if (existing) return existing;
  } catch {
    // Create it below.
  }
  const secret = randomBytes(32).toString("base64url");
  await mkdir(path.dirname(file), { recursive: true });
  await writeFile(file, `${secret}\n`, { flag: "wx", mode: 0o600 });
  await chmod(file, 0o600);
  return secret;
}

function sign(body: string, secret: string): string {
  return createHmac("sha256", secret).update(body).digest("base64url");
}

export async function readSessionUser(): Promise<EditorUser | null> {
  const token = (await cookies()).get(COOKIE)?.value;
  if (!token) return null;
  const userId = await sessionUserId(token);
  if (!userId) return null;
  return editorById(userId, await findUserById(userId));
}

export async function startSession(userId: string): Promise<void> {
  const token = await issueSession(userId);
  const proto = (await headers()).get("x-forwarded-proto")?.split(",")[0]?.trim().toLowerCase();
  (await cookies()).set(COOKIE, token, {
    httpOnly: true,
    sameSite: "lax",
    secure: proto === "https",
    path: "/",
    maxAge: WEEK_SECONDS,
  });
}

export async function clearSession(): Promise<void> {
  const token = (await cookies()).get(COOKIE)?.value;
  if (token) await revokeSession(token);
  (await cookies()).delete(COOKIE);
}
