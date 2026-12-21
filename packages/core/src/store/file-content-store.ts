import { realpath, readdir, readFile, rm, rename, stat, mkdir } from "node:fs/promises";
import { watch, type FSWatcher } from "node:fs";
import path from "node:path";
import type { ZodType } from "zod";
import { LoomError, isErrno } from "../errors";
import { parseStored } from "../migrate";
import { absoluteInside, assertStorePath } from "../paths";
import { atomicWriteFile, revisionOf, serializeDocument } from "./atomic";
import { acquireFileLock, withKeyLock } from "./lock";
import type {
  ContentListEntry,
  ContentRecord,
  ContentStore,
  ReadOptions,
  SaveOptions,
  SaveResult,
  WatchListener,
} from "./types";

export type FileContentStoreOptions = {
  root: string;
  readOnly?: boolean;
  lockTimeoutMs?: number;
};

type CachedText = {
  mtimeMs: number;
  size: number;
  text: string;
  revision: string;
};

export class FileContentStore implements ContentStore {
  readonly root: string;
  private readonly readOnly: boolean;
  private readonly lockTimeoutMs: number;
  private resolvedRoot: string | undefined;
  private readonly files = new Map<string, CachedText>();
  private readonly reading = new Map<string, Promise<CachedText | null>>();

  constructor(options: FileContentStoreOptions) {
    this.root = path.resolve(options.root);
    this.readOnly = options.readOnly ?? false;
    this.lockTimeoutMs = options.lockTimeoutMs ?? 5_000;
  }

  async listPaths(prefix = ""): Promise<string[]> {
    const rootReal = await this.existingRoot();
    if (!rootReal) return [];
    const normalizedPrefix = normalizePrefix(prefix);
    const paths: string[] = [];
    await walkFiles(rootReal, async (_absolute, relative) => {
      if (!isListedJson(relative) || !matchesPrefix(relative, normalizedPrefix)) return;
      paths.push(relative);
    });
    paths.sort((a, b) => a.localeCompare(b));
    return paths;
  }

  async list(prefix = ""): Promise<ContentListEntry[]> {
    const rootReal = await this.existingRoot();
    if (!rootReal) return [];
    const names = await this.listPaths(prefix);
    const entries: ContentListEntry[] = [];
    for (const relative of names) {
      const read = await this.readCached(absoluteInside(rootReal, relative));
      if (read) entries.push({ path: relative, revision: read.revision });
    }
    return entries;
  }

  async get<T>(filePath: string, schema: ZodType<T>, options?: ReadOptions): Promise<ContentRecord<T> | null> {
    const relative = assertStorePath(filePath);
    const rootReal = await this.existingRoot();
    if (!rootReal) return null;
    const absolute = absoluteInside(rootReal, relative);
    await assertParentInside(rootReal, absolute);
    const read = await this.readCached(absolute);
    if (!read) return null;
    let json: unknown;
    try {
      json = JSON.parse(read.text) as unknown;
    } catch (error) {
      throw new LoomError("corrupt_file", `${relative} is not valid JSON.`, { cause: error });
    }
    const document = parseStored(json, schema, options?.migrations ?? [], options?.targetVersion);
    return { path: relative, revision: read.revision, document };
  }

  async save<T>(filePath: string, document: T, schema: ZodType<T>, options?: SaveOptions): Promise<SaveResult> {
    this.assertWritable();
    const relative = assertStorePath(filePath);
    const parsed = parseStored(document, schema);
    const payload = serializeDocument(parsed);
    const rootReal = await this.writableRoot();
    const absolute = absoluteInside(rootReal, relative);
    return withKeyLock(absolute, () => this.lockedSave(rootReal, absolute, payload, options));
  }

  async delete(filePath: string): Promise<void> {
    this.assertWritable();
    const relative = assertStorePath(filePath);
    const rootReal = await this.writableRoot();
    const absolute = absoluteInside(rootReal, relative);
    await withKeyLock(absolute, async () => {
      const release = await acquireFileLock(`${absolute}.lock`, this.lockTimeoutMs);
      try {
        await rm(absolute);
        this.forget(absolute);
      } catch (error) {
        if (isErrno(error, "ENOENT")) {
          throw new LoomError("not_found", `${relative} does not exist.`);
        }
        throw error;
      } finally {
        await release();
      }
    });
  }

  async move(from: string, to: string): Promise<void> {
    this.assertWritable();
    const fromRelative = assertStorePath(from);
    const toRelative = assertStorePath(to);
    if (fromRelative === toRelative) return;
    const rootReal = await this.writableRoot();
    const fromAbsolute = absoluteInside(rootReal, fromRelative);
    const toAbsolute = absoluteInside(rootReal, toRelative);
    const [first, second] = [fromAbsolute, toAbsolute].sort((a, b) => a.localeCompare(b)) as [string, string];
    await withKeyLock(first, () =>
      withKeyLock(second, async () => {
        await assertExistingAncestorInside(rootReal, toAbsolute);
        await mkdir(path.dirname(toAbsolute), { recursive: true });
        await assertParentInside(rootReal, toAbsolute);
        const releaseFrom = await acquireFileLock(`${fromAbsolute}.lock`, this.lockTimeoutMs);
        const releaseTo = await acquireFileLock(`${toAbsolute}.lock`, this.lockTimeoutMs);
        try {
          await assertParentInside(rootReal, fromAbsolute);
          try {
            await stat(toAbsolute);
            throw new LoomError("already_exists", `${toRelative} already exists.`);
          } catch (error) {
            if (error instanceof LoomError) throw error;
            if (!isErrno(error, "ENOENT")) throw error;
          }
          await assertParentInside(rootReal, toAbsolute);
          try {
            await rename(fromAbsolute, toAbsolute);
          } catch (error) {
            if (isErrno(error, "ENOENT")) {
              throw new LoomError("not_found", `${fromRelative} does not exist.`);
            }
            throw error;
          }
          this.forget(fromAbsolute);
          this.forget(toAbsolute);
        } finally {
          await releaseTo();
          await releaseFrom();
        }
      }),
    );
  }

  watch(prefix = "", listener: WatchListener): () => void {
    const normalizedPrefix = normalizePrefix(prefix);
    const watchers: FSWatcher[] = [];
    const watched = new Set<string>();
    let closed = false;

    void this.existingRoot().then((rootReal) => {
      if (closed || !rootReal) return;

      const addDir = (directory: string) => {
        if (closed || watched.has(directory)) return;
        watched.add(directory);
        let watcher: FSWatcher;
        try {
          watcher = watch(directory, (_event, filename) => {
            if (closed || filename === null) return;
            const name = filename.toString();
            if (name.startsWith(".")) return;
            const absolute = path.join(directory, name);
            const relative = path.relative(rootReal, absolute).split(path.sep).join("/");
            void stat(absolute)
              .then((info) => {
                if (closed) return;
                if (info.isDirectory()) {
                  addDir(absolute);
                  return;
                }
                if (!relative.endsWith(".json") || !matchesPrefix(relative, normalizedPrefix)) return;
                this.forget(absolute);
                listener({ type: "change", path: relative });
              })
              .catch(() => {
                if (closed || !relative.endsWith(".json") || !matchesPrefix(relative, normalizedPrefix)) return;
                this.forget(absolute);
                listener({ type: "delete", path: relative });
              });
          });
        } catch {
          return;
        }
        watcher.on("error", () => undefined);
        watchers.push(watcher);
      };

      addDir(rootReal);
      void walkDirectories(rootReal, addDir);
    });

    return () => {
      closed = true;
      for (const watcher of watchers) watcher.close();
    };
  }

  private assertWritable(): void {
    if (this.readOnly) {
      throw new LoomError("read_only", "This content store is read-only.");
    }
  }

  private async existingRoot(): Promise<string | null> {
    if (this.resolvedRoot) return this.resolvedRoot;
    try {
      this.resolvedRoot = await realpath(this.root);
      return this.resolvedRoot;
    } catch (error) {
      if (isErrno(error, "ENOENT")) return null;
      throw error;
    }
  }

  private async writableRoot(): Promise<string> {
    await mkdir(this.root, { recursive: true });
    this.resolvedRoot = await realpath(this.root);
    return this.resolvedRoot;
  }

  private readCached(absolute: string): Promise<CachedText | null> {
    const running = this.reading.get(absolute);
    if (running) return running;
    const task = this.loadText(absolute).finally(() => {
      if (this.reading.get(absolute) === task) this.reading.delete(absolute);
    });
    this.reading.set(absolute, task);
    return task;
  }

  private async loadText(absolute: string): Promise<CachedText | null> {
    const before = await fileStat(absolute);
    if (!before) {
      this.forget(absolute);
      return null;
    }
    const cached = this.files.get(absolute);
    if (cached && cached.mtimeMs === before.mtimeMs && cached.size === before.size) return cached;
    const text = await readFile(absolute, "utf8");
    const after = await fileStat(absolute);
    const revision = revisionOf(text);
    if (!after || after.mtimeMs !== before.mtimeMs || after.size !== before.size) {
      return { mtimeMs: before.mtimeMs, size: before.size, text, revision };
    }
    this.remember(absolute, after, text, revision);
    return this.files.get(absolute) ?? { mtimeMs: after.mtimeMs, size: after.size, text, revision };
  }

  private remember(absolute: string, info: { mtimeMs: number; size: number }, text: string, revision: string): void {
    this.files.delete(absolute);
    if (this.files.size >= 64) {
      const oldest = this.files.keys().next().value;
      if (oldest !== undefined) this.files.delete(oldest);
    }
    this.files.set(absolute, { mtimeMs: info.mtimeMs, size: info.size, text, revision });
  }

  private forget(absolute: string): void {
    this.files.delete(absolute);
  }

  private async lockedSave(
    rootReal: string,
    absolute: string,
    payload: string,
    options?: SaveOptions,
  ): Promise<SaveResult> {
    await assertExistingAncestorInside(rootReal, absolute);
    await mkdir(path.dirname(absolute), { recursive: true });
    await assertParentInside(rootReal, absolute);
    const release = await acquireFileLock(`${absolute}.lock`, this.lockTimeoutMs);
    try {
      await assertParentInside(rootReal, absolute);
      if (options?.expectedRevision !== undefined) {
        const actual = (await this.readCached(absolute))?.revision ?? null;
        if (actual !== options.expectedRevision) {
          return {
            ok: false,
            conflict: { expectedRevision: options.expectedRevision, actualRevision: actual },
          };
        }
      }
      await atomicWriteFile(absolute, payload);
      const revision = revisionOf(payload);
      const written = await fileStat(absolute);
      if (written) this.remember(absolute, written, payload, revision);
      else this.forget(absolute);
      return { ok: true, revision };
    } finally {
      await release();
    }
  }
}

function isListedJson(relative: string): boolean {
  return relative.endsWith(".json") && !path.posix.basename(relative).startsWith(".");
}

async function fileStat(absolute: string): Promise<{ mtimeMs: number; size: number } | null> {
  try {
    const info = await stat(absolute);
    return { mtimeMs: info.mtimeMs, size: info.size };
  } catch (error) {
    if (isErrno(error, "ENOENT")) return null;
    throw error;
  }
}

async function assertExistingAncestorInside(rootReal: string, absoluteFile: string): Promise<void> {
  let current = path.dirname(absoluteFile);
  const rootPrefix = rootReal.endsWith(path.sep) ? rootReal : `${rootReal}${path.sep}`;
  for (;;) {
    if (current !== rootReal && !current.startsWith(rootPrefix)) {
      throw new LoomError("invalid_path", "Path escapes the content root.");
    }
    try {
      const real = await realpath(current);
      if (!staysInside(rootReal, real)) {
        throw new LoomError("invalid_path", "Path escapes the content root.");
      }
      return;
    } catch (error) {
      if (error instanceof LoomError) throw error;
      if (!isErrno(error, "ENOENT")) throw error;
    }
    const parent = path.dirname(current);
    if (parent === current) {
      throw new LoomError("invalid_path", "Path escapes the content root.");
    }
    current = parent;
  }
}

async function assertParentInside(rootReal: string, absoluteFile: string): Promise<void> {
  const parent = path.dirname(absoluteFile);
  try {
    const realParent = await realpath(parent);
    absoluteInside(rootReal, path.relative(rootReal, realParent));
  } catch (error) {
    if (error instanceof LoomError) throw error;
    if (isErrno(error, "ENOENT")) return;
    throw error;
  }
}

function staysInside(rootReal: string, candidate: string): boolean {
  try {
    const relative = path.relative(rootReal, candidate);
    absoluteInside(rootReal, relative === "" ? "." : relative);
    return true;
  } catch (error) {
    if (error instanceof LoomError) return false;
    throw error;
  }
}

function normalizePrefix(prefix: string): string {
  if (prefix === "") return "";
  const stripped = prefix.endsWith("/") ? prefix.slice(0, -1) : prefix;
  return assertStorePath(stripped);
}

function matchesPrefix(relative: string, prefix: string): boolean {
  return prefix === "" || relative === prefix || relative.startsWith(`${prefix}/`);
}

async function walkFiles(
  rootReal: string,
  visit: (absolute: string, relative: string) => Promise<void>,
): Promise<void> {
  await walk(rootReal, rootReal, visit);
}

async function walk(
  rootReal: string,
  directory: string,
  visit: (absolute: string, relative: string) => Promise<void>,
): Promise<void> {
  const realDirectory = await realpath(directory);
  if (!staysInside(rootReal, realDirectory)) return;
  const entries = await readdir(realDirectory, { withFileTypes: true });
  for (const entry of entries) {
    if (entry.name.startsWith(".") && entry.name !== ".history") continue;
    const absolute = path.join(realDirectory, entry.name);
    const relative = path.relative(rootReal, absolute).split(path.sep).join("/");
    if (entry.isDirectory()) {
      await walk(rootReal, absolute, visit);
    } else if (entry.isFile()) {
      await visit(absolute, relative);
    }
  }
}

async function walkDirectories(rootReal: string, visit: (directory: string) => void): Promise<void> {
  const entries = await readdir(rootReal, { withFileTypes: true });
  for (const entry of entries) {
    if (!entry.isDirectory()) continue;
    if (entry.name.startsWith(".") && entry.name !== ".history") continue;
    const absolute = path.join(rootReal, entry.name);
    const real = await realpath(absolute);
    try {
      absoluteInside(rootReal, path.relative(rootReal, real) || ".");
    } catch (error) {
      if (error instanceof LoomError) continue;
      throw error;
    }
    visit(real);
    await walkDirectories(real, visit);
  }
}
