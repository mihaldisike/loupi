"use client";

import Link from "next/link";
import { usePathname, useRouter } from "next/navigation";
import type { ReactNode } from "react";
import { signOutAction } from "./login/actions";

export type AdminNavPage = {
  href: string;
  title: string;
  label: string;
};

export type AdminNavGroup = {
  siteId: string;
  name: string;
  hostname: string;
  pages: AdminNavPage[];
};

function NavLink({ page, pathname }: { page: AdminNavPage; pathname: string }) {
  const current = pathname === page.href;
  return (
    <Link href={page.href} aria-current={current ? "page" : undefined} className="loom-nav-link">
      <span className="truncate">{page.title}</span>
      <span className="loom-nav-path">{page.label}</span>
    </Link>
  );
}

function siteFromPath(pathname: string, groups: AdminNavGroup[]): string {
  const match = /^\/(?:edit|settings|variables)\/([^/]+)/.exec(pathname);
  const siteId = match?.[1];
  if (siteId && groups.some((group) => group.siteId === siteId)) return siteId;
  return groups[0]?.siteId ?? "";
}

export function AdminShell({
  groups,
  children,
  email,
  showAccess,
}: {
  groups: AdminNavGroup[];
  children: ReactNode;
  email: string;
  showAccess: boolean;
}) {
  const pathname = usePathname();
  const router = useRouter();
  const active = siteFromPath(pathname, groups);
  const group = groups.find((item) => item.siteId === active) ?? groups[0];
  const pages = group?.pages ?? [];

  function chooseSite(next: string) {
    if (pathname.startsWith("/settings/")) router.push(`/settings/${next}`);
    else if (pathname.startsWith("/variables/")) router.push(`/variables/${next}`);
    else if (pathname.endsWith("/new")) router.push(`/edit/${next}/new`);
    else router.push(next === "" ? "/" : `/edit/${next}`);
  }

  return (
    <div className="loom-app">
      <aside className="loom-side">
        <div className="loom-brand">
          <span>Loom</span>
          <span className="loom-brand-sub">Admin</span>
        </div>
        <nav className="loom-nav" aria-label="Pages">
          {groups.length > 0 ? (
            <label className="loom-site-pick">
              Site
              <select className="loom-field" aria-label="Site" value={group?.siteId ?? ""} onChange={(event) => chooseSite(event.target.value)}>
                {groups.map((item) => (
                  <option key={item.siteId} value={item.siteId}>
                    {item.name}
                  </option>
                ))}
              </select>
            </label>
          ) : null}
          {group ? (
            <div className="loom-nav-group">
              <Link href={`/edit/${group.siteId}/new`} aria-current={pathname === `/edit/${group.siteId}/new` ? "page" : undefined} className="loom-nav-link">
                New page
              </Link>
              <Link href={`/settings/${group.siteId}`} aria-current={pathname === `/settings/${group.siteId}` ? "page" : undefined} className="loom-nav-link">
                Settings
              </Link>
              <Link href={`/variables/${group.siteId}`} aria-current={pathname === `/variables/${group.siteId}` ? "page" : undefined} className="loom-nav-link">
                Variables
              </Link>
              {pages.length === 0 ? <p className="loom-nav-empty">No pages</p> : null}
              {pages.map((page) => (
                <NavLink key={page.href} page={page} pathname={pathname} />
              ))}
            </div>
          ) : null}
        </nav>
        <div className="loom-side-foot">
          {showAccess ? (
            <Link href="/access" aria-current={pathname === "/access" ? "page" : undefined} className="loom-nav-link">
              Access
            </Link>
          ) : null}
          <p className="loom-nav-empty">{email}</p>
          <form action={signOutAction}>
            <button className="loom-ghost" type="submit">
              Sign out
            </button>
          </form>
        </div>
      </aside>
      <div className="loom-main">
        <div className="loom-mobile-nav" aria-label="Pages">
          {groups.length > 1 ? (
            <select className="loom-field" aria-label="Site" value={group?.siteId ?? ""} onChange={(event) => chooseSite(event.target.value)}>
              {groups.map((item) => (
                <option key={item.siteId} value={item.siteId}>
                  {item.name}
                </option>
              ))}
            </select>
          ) : null}
          {group ? (
            <>
              <Link href={`/edit/${group.siteId}/new`} className="loom-chip">
                New page
              </Link>
              <Link href={`/settings/${group.siteId}`} className="loom-chip">
                Settings
              </Link>
              <Link href={`/variables/${group.siteId}`} className="loom-chip">
                Variables
              </Link>
            </>
          ) : null}
          {pages.map((page) => (
            <Link key={page.href} href={page.href} aria-current={pathname === page.href ? "page" : undefined} className="loom-chip">
              {page.title}
            </Link>
          ))}
        </div>
        <div className="loom-stage">{children}</div>
      </div>
    </div>
  );
}
