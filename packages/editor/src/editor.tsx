"use client";

import { getPageTemplate, pageTemplates } from "@loom/blocks";
import { useMemo, useRef, useState, type ReactElement, type ReactNode } from "react";
import { Puck } from "../vendor/puck/bundle/index.js";
import "../vendor/puck/bundle/puck.css";
import { buildPuckConfig } from "./config";
import { loomToPuck, puckToLoom, type PuckData } from "./convert";
import type { EditorSaveResult, PageEditorProps } from "./types";

export function PageEditor({
  siteId,
  pagePath,
  title: initialTitle,
  description: initialDescription,
  language,
  updatedAt,
  blocks,
  draftRevision: initialDraftRevision,
  publishedRevision: initialPublishedRevision,
  editingDraft,
  pages,
  variables,
  theme,
  publicUrl,
  saveDraft,
  publish,
}: PageEditorProps) {
  const [title, setTitle] = useState(initialTitle);
  const [description, setDescription] = useState(initialDescription);
  const [message, setMessage] = useState(editingDraft ? "Editing the saved draft." : "Editing the published page.");
  const [draftRevision, setDraftRevision] = useState(initialDraftRevision);
  const [publishedRevision, setPublishedRevision] = useState(initialPublishedRevision);
  const [data, setData] = useState<PuckData>(() => loomToPuck(blocks));
  const [canvasKey, setCanvasKey] = useState(0);
  const [templatesOpen, setTemplatesOpen] = useState(false);
  const [templateId, setTemplateId] = useState("");
  const [preview, setPreview] = useState<"desktop" | "phone">("desktop");

  function applyTemplate(id: string) {
    const template = getPageTemplate(id);
    if (!template) return;
    const next = loomToPuck(template.blocks);
    latest.current = next;
    setData(next);
    setCanvasKey((key) => key + 1);
    setTemplateId(id);
    setTemplatesOpen(false);
    setMessage(`${template.name} applied. Change the text, then publish.`);
  }
  const latest = useRef(data);
  const titleRef = useRef(title);
  const descriptionRef = useRef(description);
  const pending = useRef(false);
  titleRef.current = title;
  descriptionRef.current = description;

  const config = useMemo(
    () => buildPuckConfig({ siteId, pagePath, pages, variables, theme, editing: true }),
    [siteId, pagePath, pages, variables, theme],
  );

  const persistRef = useRef<(kind: "draft" | "publish") => Promise<void>>(async () => {});
  persistRef.current = async (kind) => {
    if (pending.current) return;
    const nextTitle = titleRef.current.trim();
    if (nextTitle.length === 0) {
      setMessage("Add a title before saving.");
      return;
    }
    pending.current = true;
    setMessage(kind === "publish" ? "Publishing…" : "Saving draft…");
    try {
      const action = kind === "draft" ? saveDraft : publish;
      const revision = kind === "draft" ? draftRevision : publishedRevision;
      const result: EditorSaveResult = await action({
        siteId,
        pagePath,
        title: nextTitle,
        description: descriptionRef.current,
        language,
        updatedAt,
        blocks: puckToLoom(latest.current),
        ...(revision ? { expectedRevision: revision } : {}),
      });
      if (!result.ok) {
        setMessage(result.message);
        return;
      }
      if (kind === "draft") setDraftRevision(result.revision);
      else setPublishedRevision(result.revision);
      setMessage(result.notice ?? (kind === "publish" ? "Published. The website is updated." : "Draft saved."));
    } catch {
      setMessage("Could not save the page.");
    } finally {
      pending.current = false;
    }
  };

  const overrides = useMemo(
    () => ({
      headerActions: ({ children: _children }: { children?: ReactNode }): ReactElement => <span hidden />,
      preview: ({ children }: { children?: ReactNode }): ReactElement => (
        <div
          style={{
            minHeight: "100%",
            background: "var(--page)",
            color: "var(--ink)",
            fontFamily: theme.bodyFont,
            ["--loom-accent" as string]: theme.accent,
          }}
        >
          <div
            className="mx-auto px-6 py-8"
            style={{
              maxWidth: preview === "phone" ? 390 : "64rem",
              outline: preview === "phone" ? "1px solid var(--line)" : undefined,
              borderRadius: preview === "phone" ? 24 : undefined,
            }}
          >
            {children}
          </div>
        </div>
      ),
    }),
    [preview, theme],
  );

  const pathLabel = pagePath === "" ? "/" : `/${pagePath}`;

  return (
    <div className="flex h-full min-h-0 flex-col bg-white">
      <div className="loom-toolbar">
        <select
          className="loom-field min-w-44"
          aria-label="Template"
          value={templateId}
          onChange={(event) => applyTemplate(event.target.value)}
        >
          <option value="">Choose a template</option>
          {pageTemplates.map((template) => (
            <option key={template.id} value={template.id}>
              {template.name}
            </option>
          ))}
        </select>
        <div className="loom-toolbar-fields">
          <input
            className="loom-field w-44"
            aria-label="Title"
            value={title}
            onChange={(event) => setTitle(event.target.value)}
          />
          <input
            className="loom-field min-w-48 flex-1"
            aria-label="Description"
            value={description}
            onChange={(event) => setDescription(event.target.value)}
          />
        </div>
        <div className="loom-preview-switch" role="group" aria-label="Preview width">
          <button type="button" className="loom-ghost" aria-pressed={preview === "desktop"} onClick={() => setPreview("desktop")}>
            Desktop
          </button>
          <button type="button" className="loom-ghost" aria-pressed={preview === "phone"} onClick={() => setPreview("phone")}>
            Phone
          </button>
        </div>
        <button type="button" className="loom-ghost" onClick={() => setTemplatesOpen(true)}>
          Templates
        </button>
        <div className="loom-toolbar-actions">
          <p className="loom-status" role="status">
            {message}
          </p>
          {publicUrl ? (
            <a className="loom-view" href={publicUrl}>
              View
            </a>
          ) : null}
          <button type="button" className="loom-ghost" onClick={() => void persistRef.current("draft")}>
            Save draft
          </button>
          <button type="button" className="loom-primary" onClick={() => void persistRef.current("publish")}>
            Publish
          </button>
        </div>
      </div>
      <div className="relative min-h-0 flex-1">
        {templatesOpen ? (
          <div className="absolute inset-0 z-20 overflow-auto bg-[var(--page)] px-6 py-5 text-[var(--ink)]">
            <div className="mb-4 flex items-center justify-between gap-4">
              <h2 className="text-lg font-semibold tracking-[-0.03em]">Templates</h2>
              <button type="button" className="loom-ghost" onClick={() => setTemplatesOpen(false)}>
                Close
              </button>
            </div>
            <div className="grid gap-3 sm:grid-cols-2 xl:grid-cols-3">
              {pageTemplates.map((template) => (
                <button
                  key={template.id}
                  type="button"
                  className="rounded-2xl border border-[var(--line)] bg-[var(--card)] p-4 text-left"
                  onClick={() => applyTemplate(template.id)}
                >
                  <span className="block font-medium">{template.name}</span>
                  <span className="mt-1 block text-sm text-[var(--muted)]">{template.description}</span>
                </button>
              ))}
            </div>
          </div>
        ) : null}
        <div className="loom-editor h-full">
        <Puck
          key={canvasKey}
          config={config}
          data={data}
          height="100%"
          iframe={{ enabled: false }}
          headerTitle={title}
          headerPath={pathLabel}
          onChange={(next) => {
            latest.current = { root: { props: next.root?.props ?? {} }, content: next.content };
          }}
          onPublish={(next) => {
            latest.current = { root: { props: next.root?.props ?? {} }, content: next.content };
            void persistRef.current("publish");
          }}
          overrides={overrides}
        />
        </div>
      </div>
    </div>
  );
}
