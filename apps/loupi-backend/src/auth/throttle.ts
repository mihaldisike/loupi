const WINDOW_MS = 15 * 60 * 1000;
const PER_ACCOUNT = 8;
const PER_ADDRESS = 40;

type Bucket = { fails: number; resetAt: number };

const buckets = new Map<string, Bucket>();

function limited(key: string, cap: number, now: number): boolean {
  const bucket = buckets.get(key);
  if (!bucket || bucket.resetAt <= now) return false;
  return bucket.fails >= cap;
}

function note(key: string, now: number): void {
  const bucket = buckets.get(key);
  if (!bucket || bucket.resetAt <= now) {
    buckets.set(key, { fails: 1, resetAt: now + WINDOW_MS });
    return;
  }
  bucket.fails += 1;
}

/** Prefer the address nginx sets. A visitor-supplied forwarding header is not the client. */
export function clientAddress(headerList: { get(name: string): string | null }): string {
  const real = headerList.get("x-real-ip")?.trim() ?? "";
  if (real && !real.includes(",")) return real;
  const hops = (headerList.get("x-forwarded-for") ?? "")
    .split(",")
    .map((part) => part.trim())
    .filter((part) => part.length > 0);
  return hops.at(-1) ?? "local";
}

export function loginLimited(address: string, email: string, now = Date.now()): boolean {
  return limited(`ip:${address}`, PER_ADDRESS, now) || limited(`account:${address}:${email}`, PER_ACCOUNT, now);
}

export function noteLoginFailure(address: string, email: string, now = Date.now()): void {
  if (buckets.size > 10000) buckets.clear();
  note(`ip:${address}`, now);
  note(`account:${address}:${email}`, now);
}

export function clearLoginFailures(address: string, email: string): void {
  buckets.delete(`account:${address}:${email}`);
}
