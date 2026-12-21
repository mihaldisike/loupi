import { loadSites } from "@loupi/shared";
import { notFound, redirect } from "next/navigation";
import { readSessionUser } from "../../../../auth/session";
import { canEditSite } from "../../../../auth/types";
import { createPageAction } from "../../actions";

export const dynamic = "force-dynamic";

type NewPageProps = {
  params: Promise<{ site: string }>;
  searchParams: Promise<{ error?: string }>;
};

export default async function NewPage({ params, searchParams }: NewPageProps) {
  const user = await readSessionUser();
  if (!user) redirect("/login");
  const { site: siteId } = await params;
  const site = loadSites().find((item) => item.id === siteId);
  if (!site || !canEditSite(user, site.id)) notFound();
  const { error } = await searchParams;
  return (
    <main className="loom-access">
      <h1>New page</h1>
      <p>This publishes a starter on {site.hostnames[0] ?? site.id}. Open it afterwards to change the layout.</p>
      {error ? <p className="loom-form-error">{error}</p> : null}
      <form action={createPageAction} className="loom-panel">
        <input type="hidden" name="siteId" value={site.id} />
        <label>
          Title
          <input className="loom-field" name="title" required maxLength={120} placeholder="About" />
        </label>
        <label>
          Path
          <input className="loom-field" name="pagePath" required maxLength={80} placeholder="about" autoCapitalize="none" spellCheck={false} />
        </label>
        <p>Use lowercase words, like about or join. The live address becomes /about.</p>
        <button className="loom-primary" type="submit">
          Create page
        </button>
      </form>
    </main>
  );
}
