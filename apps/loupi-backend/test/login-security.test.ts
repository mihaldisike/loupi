import { mkdtemp, readFile, rm } from "node:fs/promises";
import { tmpdir } from "node:os";
import path from "node:path";
import { execFile } from "node:child_process";
import { promisify } from "node:util";
import { afterEach, describe, expect, it } from "vitest";
import { matchEditor } from "../src/auth/credentials";
import { orgPasswordHash, orgPasswordMatches } from "../src/auth/org-login";
import { verifyPassword } from "../src/auth/passwords";
import { issueSession, revokeSession, sessionUserId } from "../src/auth/session";
import { clearLoginFailures, clientAddress, loginLimited, noteLoginFailure } from "../src/auth/throttle";

const execFileAsync = promisify(execFile);
const repoRoot = path.resolve(import.meta.dirname, "../../..");

describe("login security", () => {
  const previousContent = process.env.LOOM_CONTENT_ROOT;
  const previousSecret = process.env.LOOM_SESSION_SECRET;
  const previousOrg = process.env.LOOM_ORG_CONFIG;
  let directory = "";

  afterEach(async () => {
    if (previousContent === undefined) delete process.env.LOOM_CONTENT_ROOT;
    else process.env.LOOM_CONTENT_ROOT = previousContent;
    if (previousSecret === undefined) delete process.env.LOOM_SESSION_SECRET;
    else process.env.LOOM_SESSION_SECRET = previousSecret;
    if (previousOrg === undefined) delete process.env.LOOM_ORG_CONFIG;
    else process.env.LOOM_ORG_CONFIG = previousOrg;
    if (directory) await rm(directory, { recursive: true, force: true });
    directory = "";
  });

  async function isolate() {
    directory = await mkdtemp(path.join(tmpdir(), "loom-login-"));
    process.env.LOOM_CONTENT_ROOT = directory;
    process.env.LOOM_SESSION_SECRET = "test-secret";
    process.env.LOOM_ORG_CONFIG = path.join(directory, "missing-org-config.json");
  }

  it("checks a missing account with the same password work as a real one", async () => {
    await isolate();
    const started = Date.now();
    expect(await matchEditor("nobody@loupi.org", "not-a-real-password")).toBeNull();
    expect(Date.now() - started).toBeGreaterThan(20);
    expect(await readFile(path.join(directory, "loom-private", "users.json"), "utf8").then(() => true, () => false)).toBe(false);
  });

  it("adds an editor only from the command line", async () => {
    await isolate();
    await execFileAsync("node", [path.join(repoRoot, "scripts/loom.mjs"), "user:add", "Ada@Loupi.org", "correct-horse", "--role", "admin"], {
      env: { ...process.env, LOOM_CONTENT_ROOT: directory },
    });
    const user = await matchEditor("ada@loupi.org", "correct-horse");
    expect(user?.role).toBe("admin");
    expect(user?.sites).toEqual([]);
    expect(await matchEditor("ada@loupi.org", "wrong-horse")).toBeNull();
    const stored = JSON.parse(await readFile(path.join(directory, "loom-private", "users.json"), "utf8")) as {
      users: { passwordHash: string }[];
    };
    expect(stored.users[0]?.passwordHash.includes("correct-horse")).toBe(false);
    expect(verifyPassword("correct-horse", stored.users[0]?.passwordHash ?? "")).toBe(true);
  });

  it("uses the address from the proxy, not a spoofed forwarding header", () => {
    const headers = new Headers({
      "x-forwarded-for": "203.0.113.9, 198.51.100.8",
      "x-real-ip": "198.51.100.8",
    });
    expect(clientAddress(headers)).toBe("198.51.100.8");
    expect(clientAddress(new Headers({ "x-forwarded-for": "203.0.113.9, 198.51.100.8" }))).toBe("198.51.100.8");
  });

  it("stops guessing after eight failures", () => {
    const now = 1_700_000_000_000;
    for (let attempt = 0; attempt < 8; attempt += 1) noteLoginFailure("203.0.113.5", "ada@loupi.org", now);
    expect(loginLimited("203.0.113.5", "ada@loupi.org", now + 1000)).toBe(true);
    expect(loginLimited("203.0.113.9", "ada@loupi.org", now + 1000)).toBe(false);
    clearLoginFailures("203.0.113.5", "ada@loupi.org");
    expect(loginLimited("203.0.113.5", "ada@loupi.org", now + 1000)).toBe(false);
  });

  it("forgets a session when the person signs out", async () => {
    await isolate();
    const token = await issueSession("user-1");
    expect(await sessionUserId(token)).toBe("user-1");
    await revokeSession(token);
    expect(await sessionUserId(token)).toBeNull();
  });

  it("uses the same hash construction as the org app", () => {
    const stored = orgPasswordHash("ada@loupi.org", "correct-horse", "salt-value-17char", "pepper");
    expect(stored.startsWith("salt-value-17char")).toBe(true);
    expect(orgPasswordMatches("ada@loupi.org", "correct-horse", stored, "pepper")).toBe(true);
    expect(orgPasswordMatches("ada@loupi.org", "wrong-horse", stored, "pepper")).toBe(false);
    expect(orgPasswordMatches("missing@loupi.org", "wrong-horse", "x".repeat(60), "pepper")).toBe(false);
  });
});
