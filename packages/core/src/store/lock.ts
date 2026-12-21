import { open, rm, stat } from "node:fs/promises";
import { LoomError, isErrno } from "../errors";

const tails = new Map<string, Promise<unknown>>();

export function withKeyLock<T>(key: string, fn: () => Promise<T>): Promise<T> {
  const previous = tails.get(key) ?? Promise.resolve();
  const run = previous.then(fn, fn);
  const settled = run.then(
    () => undefined,
    () => undefined,
  );
  tails.set(key, settled);
  void settled.finally(() => {
    if (tails.get(key) === settled) tails.delete(key);
  });
  return run;
}

const STALE_LOCK_MS = 30_000;

export async function acquireFileLock(lockPath: string, timeoutMs: number): Promise<() => Promise<void>> {
  const started = Date.now();
  for (;;) {
    try {
      const handle = await open(lockPath, "wx");
      await handle.writeFile(String(process.pid));
      return async () => {
        await handle.close();
        await rm(lockPath, { force: true });
      };
    } catch (error) {
      if (!isErrno(error, "EEXIST")) throw error;
      const info = await stat(lockPath).catch(() => null);
      if (info && Date.now() - info.mtimeMs > STALE_LOCK_MS) {
        await rm(lockPath, { force: true });
        continue;
      }
      if (Date.now() - started > timeoutMs) {
        throw new LoomError("lock_timeout", `Timed out waiting for ${lockPath}.`);
      }
      await new Promise((resolve) => setTimeout(resolve, 20));
    }
  }
}
