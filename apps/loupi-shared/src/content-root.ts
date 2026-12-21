import { existsSync } from "node:fs";
import path from "node:path";
import { LoomError } from "@loom/core";

function findRepoRoot(start: string): string | null {
  let dir = path.resolve(start);
  for (;;) {
    if (existsSync(path.join(dir, "pnpm-workspace.yaml"))) return dir;
    const parent = path.dirname(dir);
    if (parent === dir) return null;
    dir = parent;
  }
}

/** Folder that mirrors the Incus volumes. Override with LOOM_CONTENT_ROOT. */
export function resolveContentRoot(): string {
  if (process.env.LOOM_CONTENT_ROOT) return path.resolve(process.env.LOOM_CONTENT_ROOT);
  const fromCwd = findRepoRoot(process.cwd());
  if (fromCwd) return path.join(fromCwd, "content");
  const fromHere = findRepoRoot(import.meta.dirname);
  if (fromHere) return path.join(fromHere, "content");
  throw new LoomError(
    "content_root",
    "Set LOOM_CONTENT_ROOT to the directory that contains loom-private and loom-content-<site>.",
  );
}
