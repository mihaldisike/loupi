import { loadSites } from "@loupi/shared";
import { redirect } from "next/navigation";
import { readSessionUser } from "../../auth/session";
import { listUsers } from "../../auth/users";
import type { EditorUser } from "../../auth/types";
import { addSiteAction, addUserAction, updateUserAction } from "./actions";

export const dynamic = "force-dynamic";

function SiteChecks({ user, siteIds }: { user?: EditorUser; siteIds: { id: string; hostname: string }[] }) {
  if (user?.role === "admin") return <p className="loom-form-note">Admins edit every site.</p>;
  return (
    <fieldset className="loom-checks">
      <legend>Can edit</legend>
      {siteIds.map((site) => (
        <label key={site.id} className="loom-check">
          <input type="checkbox" name="sites" value={site.id} defaultChecked={user?.sites.includes(site.id) ?? false} />
          {site.id}
        </label>
      ))}
    </fieldset>
  );
}

export default async function AccessPage({ searchParams }: { searchParams: Promise<{ error?: string; notice?: string }> }) {
  const user = await readSessionUser();
  if (!user) redirect("/login");
  if (user.role !== "admin") redirect("/");
  const sites = loadSites().map((site) => ({ id: site.id, hostname: site.hostnames[0] ?? site.id }));
  const users = await listUsers();
  const { error, notice } = await searchParams;
  return (
    <main className="loom-access">
      <h1>Access</h1>
      {error ? <p className="loom-form-error">{error}</p> : null}
      {notice ? <p className="loom-form-note">{notice}</p> : null}

      <div className="loom-tabs">
        <input className="loom-tab-input" type="radio" name="access-tab" id="access-sites" defaultChecked />
        <input className="loom-tab-input" type="radio" name="access-tab" id="access-people" />
        <div className="loom-tablist" role="tablist">
          <label htmlFor="access-sites">Sites</label>
          <label htmlFor="access-people">People</label>
        </div>

        <section className="loom-tab-panel loom-tab-sites">
          <ul className="loom-site-rows">
            {sites.map((site) => (
              <li key={site.id}>
                <strong>{site.id}</strong>
                <span>{site.hostname}</span>
              </li>
            ))}
          </ul>
          <form action={addSiteAction} className="loom-side-form">
            <h2>Add a site</h2>
            <label>
              Site id
              <input className="loom-field" name="id" required placeholder="atelier" />
            </label>
            <label>
              Hostname
              <input className="loom-field" name="hostname" required placeholder="atelier.local" />
            </label>
            <button className="loom-primary" type="submit">
              Add site
            </button>
          </form>
        </section>

        <section className="loom-tab-panel loom-tab-people">
          <div className="loom-people">
            {users.map((person) => (
              <form key={person.id} action={updateUserAction} className="loom-person">
                <input type="hidden" name="id" value={person.id} />
                <p>{person.email}</p>
                <label>
                  Role
                  <select className="loom-field" name="role" defaultValue={person.role}>
                    <option value="admin">Admin</option>
                    <option value="editor">Editor</option>
                  </select>
                </label>
                <label>
                  New password
                  <input className="loom-field" name="password" type="password" autoComplete="new-password" placeholder="Leave blank to keep" />
                </label>
                <SiteChecks user={person} siteIds={sites} />
                <button className="loom-primary" type="submit">
                  Save
                </button>
              </form>
            ))}
          </div>
          <form action={addUserAction} className="loom-side-form">
            <h2>Add a person</h2>
            <label>
              Email
              <input className="loom-field" name="email" type="email" required autoComplete="off" />
            </label>
            <label>
              Password
              <input className="loom-field" name="password" type="password" minLength={8} required autoComplete="new-password" />
            </label>
            <label>
              Role
              <select className="loom-field" name="role" defaultValue="editor">
                <option value="editor">Editor</option>
                <option value="admin">Admin</option>
              </select>
            </label>
            <SiteChecks siteIds={sites} />
            <button className="loom-primary" type="submit">
              Add person
            </button>
          </form>
        </section>
      </div>
    </main>
  );
}
