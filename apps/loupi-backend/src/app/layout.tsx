import { faviconIcons } from "@loom/blocks";
import { createLoupiLoom, loadSites } from "@loupi/shared";
import { Alegreya } from "next/font/google";
import type { ReactNode } from "react";
import { readSessionUser } from "../auth/session";
import { canEditSite } from "../auth/types";
import { AdminShell, type AdminNavGroup } from "./admin-shell";
import "./globals.css";

const alegreya = Alegreya({ subsets: ["latin", "latin-ext"], display: "swap", variable: "--font-sans" });

export const dynamic = "force-dynamic";

export const metadata = {
  title: "Loom",
  description: "Edit and publish Loupi pages",
  icons: faviconIcons,
};

function editHref(siteId: string, path: string): string {
  return path === "" ? `/edit/${siteId}` : `/edit/${siteId}/${path}`;
}

function siteName(siteId: string): string {
  if (siteId === "loupiclub") return "Club";
  if (siteId === "loupiorg") return "Org";
  return siteId;
}

export default async function RootLayout({ children }: { children: ReactNode }) {
  const user = await readSessionUser();
  if (!user) {
    return (
      <html lang="en" className={`${alegreya.variable} ${alegreya.className}`}>
        <body>{children}</body>
      </html>
    );
  }
  const loom = createLoupiLoom();
  const visible = loadSites().filter((site) => canEditSite(user, site.id));
  const groups: AdminNavGroup[] = await Promise.all(
    visible.map(async (site) => {
      const pages = await loom.listPublished(site.id);
      return {
        siteId: site.id,
        name: siteName(site.id),
        hostname: site.hostnames[0] ?? site.id,
        pages: [...pages]
          .sort((left, right) => left.path.localeCompare(right.path))
          .map((page) => ({
            href: editHref(site.id, page.path),
            title: page.title,
            label: page.path === "" ? "/" : `/${page.path}`,
          })),
      };
    }),
  );

  return (
    <html lang="en" className={`${alegreya.variable} ${alegreya.className}`}>
      <body>
        <AdminShell groups={groups} email={user.email} showAccess={user.role === "admin"}>
          {children}
        </AdminShell>
      </body>
    </html>
  );
}
