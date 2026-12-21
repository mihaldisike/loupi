import { assertPagePath, LoomError } from "@loom/core";
import { createLoupiLoom, loadSites, readVariables, siteOrigin } from "@loupi/shared";
import { notFound, redirect } from "next/navigation";
import { readSessionUser } from "../../../../auth/session";
import { canEditSite } from "../../../../auth/types";
import { publishPageAction, saveDraftAction } from "../../actions";
import { EditorShell } from "../../editor-shell";

export const dynamic = "force-dynamic";

type EditProps = {
  params: Promise<{ site: string; path?: string[] }>;
};

export default async function EditPage({ params }: EditProps) {
  const user = await readSessionUser();
  if (!user) redirect("/login");
  const { site: siteId, path } = await params;
  const site = loadSites().find((item) => item.id === siteId);
  if (!site || !canEditSite(user, site.id)) notFound();
  const pagePath = path?.join("/") ?? "";
  try {
    assertPagePath(pagePath);
  } catch (error) {
    if (error instanceof LoomError) notFound();
    throw error;
  }

  const loom = createLoupiLoom();
  const [published, draft, pages, variables] = await Promise.all([
    loom.readPublished(site.id, pagePath),
    loom.readDraft(site.id, pagePath),
    loom.listPublished(site.id),
    readVariables(site.id),
  ]);
  const source = draft?.document ?? published?.document;
  if (!source) notFound();
  const origin = siteOrigin(site.id);
  const publicPath = pagePath === "" ? "/" : `/${pagePath}`;

  return (
    <EditorShell
      siteId={site.id}
      pagePath={pagePath}
      title={source.title}
      description={source.description}
      language={source.language}
      updatedAt={source.updatedAt}
      blocks={source.content.blocks}
      draftRevision={draft?.revision ?? null}
      publishedRevision={published?.revision ?? null}
      editingDraft={draft !== null}
      pages={pages.map((page) => ({ path: page.path, title: page.title }))}
      variables={variables.map((item) => ({ key: item.key, label: item.label, values: item.values }))}
      theme={{
        background: site.theme.colors.background,
        foreground: site.theme.colors.foreground,
        accent: site.theme.colors.accent,
        bodyFont: site.theme.fonts.body,
        headingFont: site.theme.fonts.heading,
      }}
      publicUrl={origin ? `${origin}${publicPath}` : null}
      saveDraft={saveDraftAction}
      publish={publishPageAction}
    />
  );
}
