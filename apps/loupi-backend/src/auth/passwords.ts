import { randomBytes, scryptSync, timingSafeEqual } from "node:crypto";

const KEY_LENGTH = 32;

export function hashPassword(password: string): string {
  const salt = randomBytes(16).toString("base64url");
  const hash = scryptSync(password, salt, KEY_LENGTH).toString("base64url");
  return `scrypt$${salt}$${hash}`;
}

export function verifyPassword(password: string, stored: string): boolean {
  const [method, salt, hash] = stored.split("$");
  const valid = method === "scrypt" && typeof salt === "string" && salt.length > 0 && typeof hash === "string" && hash.length > 0;
  const actual = valid ? Buffer.from(hash, "base64url") : Buffer.alloc(KEY_LENGTH);
  const expected = scryptSync(password, valid ? salt : "loom-padding-salt", KEY_LENGTH);
  if (actual.length !== expected.length) return false;
  return valid && timingSafeEqual(actual, expected);
}
