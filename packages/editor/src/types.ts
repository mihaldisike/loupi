import type { BlockNode } from "@loom/core";
import type { BlockRenderContext } from "@loom/blocks";

export type EditorSaveInput = {
  siteId: string;
  pagePath: string;
  expectedRevision?: string;
  title: string;
  description: string;
  language: string;
  updatedAt: string;
  blocks: BlockNode[];
};

export type EditorSaveResult =
  | { ok: true; revision: string; notice?: string }
  | { ok: false; message: string };

export type PageEditorProps = {
  siteId: string;
  pagePath: string;
  title: string;
  description: string;
  language: string;
  updatedAt: string;
  blocks: BlockNode[];
  draftRevision: string | null;
  publishedRevision: string | null;
  editingDraft: boolean;
  pages: BlockRenderContext["pages"];
  variables: NonNullable<BlockRenderContext["variables"]>;
  theme: BlockRenderContext["theme"];
  publicUrl: string | null;
  saveDraft: (input: EditorSaveInput) => Promise<EditorSaveResult>;
  publish: (input: EditorSaveInput) => Promise<EditorSaveResult>;
};
