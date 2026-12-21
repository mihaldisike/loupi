import type { ZodType } from "zod";
import type { DocumentMigration } from "../migrate";

export type ContentListEntry = {
  path: string;
  revision: string;
};

export type ContentRecord<T> = {
  path: string;
  revision: string;
  document: T;
};

export type ReadOptions = {
  migrations?: readonly DocumentMigration[];
  targetVersion?: number;
};

export type SaveOptions = {
  /** When set, the write is refused if the file's current revision differs. */
  expectedRevision?: string;
};

export type RevisionConflict = {
  expectedRevision: string;
  actualRevision: string | null;
};

export type SaveResult = { ok: true; revision: string } | { ok: false; conflict: RevisionConflict };

export type WatchEvent = {
  type: "change" | "delete";
  path: string;
};

export type WatchListener = (event: WatchEvent) => void;

export interface ContentStore {
  /** JSON paths under the store. Does not read file bodies. */
  listPaths(prefix?: string): Promise<string[]>;
  list(prefix?: string): Promise<ContentListEntry[]>;
  get<T>(filePath: string, schema: ZodType<T>, options?: ReadOptions): Promise<ContentRecord<T> | null>;
  save<T>(filePath: string, document: T, schema: ZodType<T>, options?: SaveOptions): Promise<SaveResult>;
  delete(filePath: string): Promise<void>;
  move(from: string, to: string): Promise<void>;
  watch(prefix: string, listener: WatchListener): () => void;
}
