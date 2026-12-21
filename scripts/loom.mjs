import { randomBytes, scryptSync } from "node:crypto";
import { existsSync } from "node:fs";
import { chmod, mkdir, readFile, rename, writeFile } from "node:fs/promises";
import path from "node:path";

function findRepoRoot(start) {
  let dir = path.resolve(start);
  for (;;) {
    if (existsSync(path.join(dir, "pnpm-workspace.yaml"))) return dir;
    const parent = path.dirname(dir);
    if (parent === dir) return null;
    dir = parent;
  }
}

function contentRoot() {
  if (process.env.LOOM_CONTENT_ROOT) return path.resolve(process.env.LOOM_CONTENT_ROOT);
  const root = findRepoRoot(process.cwd()) ?? findRepoRoot(path.dirname(new URL(import.meta.url).pathname));
  if (!root) {
    console.error("Set LOOM_CONTENT_ROOT to the directory that contains loom-private.");
    process.exit(1);
  }
  return path.join(root, "content");
}

function hashPassword(password) {
  const salt = randomBytes(16).toString("base64url");
  const hash = scryptSync(password, salt, 32).toString("base64url");
  return `scrypt$${salt}$${hash}`;
}

function usage() {
  console.error("usage: pnpm loom user:add <email> <password> --role admin|editor [--site loupiclub] [--site loupiorg]");
  process.exit(1);
}

const [command, emailArg, password, ...rest] = process.argv.slice(2);
if (command !== "user:add" || !emailArg || !password) usage();

let role = "";
const sites = [];
for (let i = 0; i < rest.length; i += 1) {
  const flag = rest[i];
  const value = rest[i + 1];
  if (flag === "--role" && value) {
    role = value;
    i += 1;
  } else if (flag === "--site" && value) {
    sites.push(value);
    i += 1;
  } else {
    usage();
  }
}
if (role !== "admin" && role !== "editor") usage();
if (password.length < 8) {
  console.error("Password must be at least 8 characters.");
  process.exit(1);
}
const email = emailArg.trim().toLowerCase();
if (!/^[^\s@]+@[^\s@]+\.[^\s@]+$/.test(email)) {
  console.error("That email is not valid.");
  process.exit(1);
}
if (role === "editor" && sites.length === 0) {
  console.error("An editor needs at least one --site.");
  process.exit(1);
}

const file = path.join(contentRoot(), "loom-private", "users.json");
let users = [];
if (existsSync(file)) {
  const parsed = JSON.parse(await readFile(file, "utf8"));
  if (parsed.schemaVersion !== 1 || !Array.isArray(parsed.users)) {
    console.error("users.json is invalid.");
    process.exit(1);
  }
  users = parsed.users;
}
if (users.some((user) => user.email === email)) {
  console.error("That email is already used.");
  process.exit(1);
}
users.push({
  id: randomBytes(8).toString("hex"),
  email,
  passwordHash: hashPassword(password),
  role,
  sites: role === "admin" ? [] : sites,
});
await mkdir(path.dirname(file), { recursive: true });
const temporary = `${file}.${process.pid}.tmp`;
await writeFile(temporary, `${JSON.stringify({ schemaVersion: 1, users }, null, 2)}\n`);
await rename(temporary, file);
await chmod(file, 0o600);
console.log(`${email} added as ${role}.`);
