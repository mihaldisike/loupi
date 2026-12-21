import { loadSites, readVariables } from "@loupi/shared";
import { notFound, redirect } from "next/navigation";
import { readSessionUser } from "../../../auth/session";
import { canEditSite } from "../../../auth/types";
import { VariablesForm } from "../variables-form";

export const dynamic = "force-dynamic";

type VariablesProps = {
  params: Promise<{ site: string }>;
};

export default async function VariablesPage({ params }: VariablesProps) {
  const user = await readSessionUser();
  if (!user) redirect("/login");
  const { site: siteId } = await params;
  const site = loadSites().find((item) => item.id === siteId);
  if (!site || !canEditSite(user, site.id)) notFound();
  const variables = await readVariables(site.id);
  return (
    <main className="loom-access">
      <h1>Variables</h1>
      <p>Each value can differ by place. A page block uses the key, and the visitor sees the value for their country. Fetch reads JSON from a server variable named LOOM_DATA_URL.</p>
      <VariablesForm siteId={site.id} initial={variables} />
    </main>
  );
}
