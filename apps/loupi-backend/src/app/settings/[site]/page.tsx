import { loadSites } from "@loupi/shared";
import { notFound, redirect } from "next/navigation";
import { readSessionUser } from "../../../auth/session";
import { canEditSite } from "../../../auth/types";
import { readProjects } from "../../../projects";
import { ProjectsForm } from "../projects-form";

export const dynamic = "force-dynamic";

type SettingsProps = {
  params: Promise<{ site: string }>;
};

export default async function SiteSettingsPage({ params }: SettingsProps) {
  const user = await readSessionUser();
  if (!user) redirect("/login");
  const { site: siteId } = await params;
  const site = loadSites().find((item) => item.id === siteId);
  if (!site || !canEditSite(user, site.id)) notFound();
  const projects = await readProjects(site.id);
  return (
    <main className="loom-access">
      <h1>Settings</h1>
      <p>
        {site.hostnames[0] ?? site.id}. Projects and their milestones live here, and the public site lists them on /projects.
      </p>
      <ProjectsForm siteId={site.id} initial={projects} />
    </main>
  );
}
