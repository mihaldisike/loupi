"use client";

import type { PageEditorProps } from "@loom/editor";
import dynamic from "next/dynamic";

const Editor = dynamic(() => import("@loom/editor").then((mod) => mod.PageEditor), {
  ssr: false,
  loading: () => <p className="p-6 text-sm">Loading the editor…</p>,
});

export function EditorShell(props: PageEditorProps) {
  return <Editor {...props} />;
}
