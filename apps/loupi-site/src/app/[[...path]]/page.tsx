import { assertPagePath, LoomError, type SiteConfig } from "@loom/core";
import { LoupiMark, mapBlocks, RenderBlocks, slideLinks, usesBlock, type BlockRenderContext, type SlideLink } from "@loom/blocks";
import { applicationOrigin, createLoupiLoom, eliteSeatNote, readCatalog, readEliteSeats, readVariables, resolveRequestedSite, type Project } from "@loupi/shared";
import { cookies } from "next/headers";
import { notFound } from "next/navigation";
import { cache, type CSSProperties, type ReactNode } from "react";
import { SlideNav } from "../../slide-nav";

export const dynamic = "force-dynamic";

type PageProps = {
  params: Promise<{ path?: string[] }>;
  searchParams: Promise<{ site?: string | string[] }>;
};

type PageRequest = {
  site: SiteConfig;
  pagePath: string;
  siteQuery?: string;
};

function themeOf(site: SiteConfig): BlockRenderContext["theme"] {
  return {
    background: site.theme.colors.background,
    foreground: site.theme.colors.foreground,
    accent: site.theme.colors.accent,
    bodyFont: site.theme.fonts.body,
    headingFont: site.theme.fonts.heading,
  };
}

const readRequest = cache(async (props: PageProps): Promise<PageRequest> => {
  const [{ path }, query] = await Promise.all([props.params, props.searchParams]);
  const allowOverride = process.env.NODE_ENV !== "production";
  const querySite = typeof query.site === "string" ? query.site : undefined;
  const site = resolveRequestedSite(querySite, allowOverride);
  const pagePath = path?.join("/") ?? "";
  assertPagePath(pagePath);
  return { site, pagePath, siteQuery: allowOverride ? querySite : undefined };
});

const loadPage = cache(async (props: PageProps) => {
  const request = await readRequest(props);
  const loom = createLoupiLoom({ readOnly: true });
  const [record, pages] = await Promise.all([
    loom.readPublished(request.site.id, request.pagePath),
    loom.listPublished(request.site.id),
  ]);
  return { ...request, page: record?.document ?? null, pages };
});

function isProjectsPage(request: PageRequest): boolean {
  return request.site.id === "loupiorg" && request.pagePath === "projects";
}

export async function generateMetadata(props: PageProps) {
  try {
    const request = await readRequest(props);
    if (isProjectsPage(request)) return { title: "Projects", description: "Every project of Loupi Org." };
    const { site, page } = await loadPage(props);
    if (!page) return { title: "Not found" };
    if (site.id === "loupiorg") return { title: "Loupi Org", description: "The public site of Loupi Org." };
    return { title: page.title, description: page.description };
  } catch (error) {
    if (error instanceof LoomError) return { title: "Not found" };
    throw error;
  }
}

function pageHref(path: string, siteQuery?: string): string {
  const href = path === "" ? "/" : `/${path}`;
  return siteQuery ? `${href}?site=${encodeURIComponent(siteQuery)}` : href;
}

function menuLabel(path: string, title: string): string {
  if (path === "") return "Home";
  if (path === "join") return "Why join us";
  if (path === "pricing") return "Pricing";
  if (path === "projects") return "Projects";
  return title;
}

function SiteChrome({
  site,
  pagePath,
  pages,
  siteQuery,
  language,
  slides = [],
  children,
}: {
  site: SiteConfig;
  pagePath: string;
  pages: readonly { path: string; title: string }[];
  siteQuery?: string;
  language: string;
  slides?: readonly SlideLink[];
  children: ReactNode;
}) {
  const theme = themeOf(site);
  const style = {
    fontFamily: theme.bodyFont,
    "--loom-accent": theme.accent,
  } as CSSProperties;
  const menu = [...pages].sort((left, right) => {
    if (left.path === "") return -1;
    if (right.path === "") return 1;
    return left.title.localeCompare(right.title);
  });
  if (site.id === "loupiorg" && !menu.some((item) => item.path === "projects")) {
    menu.push({ path: "projects", title: "Projects" });
  }
  const appOrigin = applicationOrigin(site.id);
  const barAction = site.id === "loupiclub"
    ? { href: `${appOrigin}/register`, label: "Join the club" }
    : appOrigin ? { href: appOrigin, label: "Open the app" } : null;
  return (
    <article lang={language} style={style} className="loom-page min-h-dvh" data-site={site.id}>
      <header className="loom-bar sticky top-0 z-10">
        <div className="loom-bar-row">
          <a href={pageHref("", siteQuery)} className="loom-brand" aria-label="Home">
            <LoupiMark color={theme.accent} />
          </a>
          <nav className="loom-menu" aria-label="Menu" data-slides={slides.length > 0 ? "" : undefined}>
            {slides.length > 0
              ? slides.map((slide) => (
                  <a key={slide.id} href={`#${slide.id}`}>
                    {slide.label}
                  </a>
                ))
              : menu.map((item) => (
                  <a key={item.path} href={pageHref(item.path, siteQuery)} aria-current={item.path === pagePath ? "page" : undefined}>
                    {menuLabel(item.path, item.title)}
                  </a>
                ))}
          </nav>
          <div className="loom-bar-end">
            {barAction ? (
              <a className="loom-pill" href={barAction.href}>
                {barAction.label}
              </a>
            ) : null}
          </div>
        </div>
      </header>
      {slides.length > 0 ? (
        <main className="loom-slider">
          {children}
          <SlideNav slides={slides} />
        </main>
      ) : (
        <main className="mx-auto max-w-6xl px-6 pb-24">{children}</main>
      )}
    </article>
  );
}

const catalogPictures: Record<string, string> = {
  apps: "/media/catalog/apps.jpg",
  banking: "/media/catalog/banking.jpg",
  internal: "/media/catalog/internal.jpg",
  energy: "/media/catalog/energy.jpg",
  food: "/media/catalog/food.jpg",
  life: "/media/catalog/life.jpg",
  housing: "/media/catalog/housing.jpg",
  insurance: "/media/catalog/insurance.jpg",
  cars: "/media/catalog/cars.jpg",
  airline: "/media/catalog/airline.jpg",
};

function catalogPicture(id: string): string {
  return catalogPictures[id] ?? "";
}

function splitSummary(summary: string): { kicker: string; text: string } {
  const match = /^([A-Za-z][A-Za-z ]{0,24})\.\s+(\S[\s\S]*)$/.exec(summary);
  const kicker = match?.[1];
  const text = match?.[2];
  if (!kicker || !text) return { kicker: "", text: summary };
  return { kicker, text };
}

const programmes = [
  {
    name: "Technology",
    text: "Oversight sits worldwide and decides the products. Subscriber apps, banking, the technology every team uses, and renewable energy.",
  },
  {
    name: "Human",
    text: "Food, hospitals, homes, and insurance. Subscribers pay little or nothing for insurance.",
  },
  {
    name: "Transport",
    text: "Cars, mechanics, airlines, and private jets. Subscribers pay less. Everyone else pays the market price.",
  },
] as const;

function sameName(left: string, right: string): boolean {
  return left.localeCompare(right, undefined, { sensitivity: "accent" }) === 0;
}

function Entry({ name, text, image, detail }: { name: string; text: string; image: string; detail?: ReactNode }) {
  return (
    <article className="loom-entry">
      {image ? (
        <figure className="loom-entry-photo">
          <img src={image} alt="" />
        </figure>
      ) : null}
      <div>
        <h3 className="loom-entry-name">{name}</h3>
        {text ? <p className="loom-entry-text">{text}</p> : null}
        {detail}
      </div>
    </article>
  );
}

function milestoneDetail(project: Project, showMilestones: boolean): ReactNode {
  if (!showMilestones) return null;
  const notes = project.milestones.filter((milestone) => milestone.note);
  if (notes.length === 0) return null;
  return (
    <ul className="loom-entry-notes">
      {notes.map((milestone) => (
        <li key={milestone.id}>
          {milestone.name} — {milestone.note}
        </li>
      ))}
    </ul>
  );
}

/** The organisation's projects, each with the products filed under it, plus any product not filed yet. */
function groupCatalog(products: readonly Project[]) {
  const used = new Set<string>();
  const groups = programmes.map((programme) => {
    const listed = products.filter((product) => sameName(splitSummary(product.summary).kicker, programme.name));
    for (const product of listed) used.add(product.id);
    return { programme, listed };
  });
  return { groups, spare: products.filter((product) => !used.has(product.id)) };
}

/** Direct partners for the partners block: each project with its products. */
function directPartners(products: readonly Project[]) {
  return groupCatalog(products).groups.map(({ programme, listed }) => ({
    name: programme.name,
    products: listed.map((product) => ({ name: product.name, image: catalogPicture(product.id) })),
  }));
}

function Catalog({
  projects,
  showMilestones,
  mode,
}: {
  projects: readonly Project[];
  showMilestones: boolean;
  mode: "club" | "org";
}) {
  const { groups: programmeBlocks, spare: spareProjects } = groupCatalog(projects);
  return (
    <>
      {mode === "club" ? (
        <>
          <p className="loom-lead">An active subscription opens the rest of the organisation.</p>
          <h2 className="loom-access-heading">The organisation</h2>
        </>
      ) : (
        <p className="loom-lead">Three projects, each running its own products with direct partners. Names are working titles until the Greek names are chosen.</p>
      )}
      {programmeBlocks.map(({ programme, listed }) => (
        <section key={programme.name} className="loom-band">
          <h2>{programme.name}</h2>
          <p className="loom-band-text">{programme.text}</p>
          <div className="loom-entries">
            {listed.map((project) => {
              const summary = splitSummary(project.summary);
              return <Entry key={project.id} name={project.name} text={summary.text} image={catalogPicture(project.id)} detail={milestoneDetail(project, showMilestones)} />;
            })}
          </div>
        </section>
      ))}
      {spareProjects.length > 0 ? (
        <section className="loom-band">
          <h2>Also on the list</h2>
          <div className="loom-entries">
            {spareProjects.map((project) => {
              const summary = splitSummary(project.summary);
              return <Entry key={project.id} name={project.name} text={summary.text || project.summary} image={catalogPicture(project.id)} detail={milestoneDetail(project, showMilestones)} />;
            })}
          </div>
        </section>
      ) : null}
    </>
  );
}

function PageFrame({
  site,
  pagePath,
  page,
  pages,
  siteQuery,
  orgProducts,
  showCatalog,
  placeValues,
  seatNote,
}: Awaited<ReturnType<typeof loadPage>> & {
  page: NonNullable<Awaited<ReturnType<typeof loadPage>>["page"]>;
  orgProducts: readonly Project[] | null;
  showCatalog: boolean;
  placeValues: Record<string, string>;
  seatNote: string | null;
}) {
  const theme = themeOf(site);
  const direct = orgProducts ? directPartners(orgProducts) : null;
  const blocks = mapBlocks(page.content.blocks, (block) => {
    if (seatNote && block.type === "price-tabs") return { ...block, props: { ...block.props, seatNote } };
    if (direct && block.type === "partners") return { ...block, props: { ...block.props, direct } };
    return block;
  });
  return (
    <SiteChrome site={site} pagePath={pagePath} pages={pages} siteQuery={siteQuery} language={page.language} slides={slideLinks(blocks)}>
      <RenderBlocks
        blocks={blocks}
        context={{
          siteId: site.id,
          pagePath,
          pages: pages.map((item) => ({ path: item.path, title: item.title })),
          theme,
          editing: false,
          placeValues,
        }}
      />
      {showCatalog && orgProducts ? <Catalog projects={orgProducts} showMilestones={false} mode="club" /> : null}
    </SiteChrome>
  );
}

export default async function PublicPage(props: PageProps) {
  try {
    const request = await readRequest(props);
    if (isProjectsPage(request)) {
      const loom = createLoupiLoom({ readOnly: true });
      const [catalog, pages] = await Promise.all([readCatalog(request.site.id), loom.listPublished(request.site.id)]);
      return (
        <SiteChrome site={request.site} pagePath="projects" pages={pages} siteQuery={request.siteQuery} language={request.site.defaultLanguage}>
          <div className="loom-project-page">
            <h1>Projects</h1>
            <Catalog projects={catalog.projects} showMilestones mode="org" />
          </div>
        </SiteChrome>
      );
    }
    const loaded = await loadPage(props);
    if (!loaded.page) notFound();
    const blocks = loaded.page.content.blocks;
    const seatNote = usesBlock(blocks, "price-tabs") ? eliteSeatNote(await readEliteSeats()) : null;
    const showCatalog = loaded.site.id === "loupiclub" && loaded.pagePath === "join";
    const [catalog, variables, cookieStore] = await Promise.all([
      showCatalog || usesBlock(blocks, "partners") ? readCatalog("loupiorg") : Promise.resolve(null),
      readVariables(loaded.site.id),
      cookies(),
    ]);
    const place = cookieStore.get("loupi_place")?.value ?? "";
    const placeValues: Record<string, string> = {};
    if (/^[a-z]{2}$/.test(place)) {
      for (const item of variables) {
        const match = item.values.find((value) => value.code === place && value.text.length > 0);
        if (match) placeValues[item.key] = match.text;
      }
    }
    return <PageFrame {...loaded} page={loaded.page} orgProducts={catalog?.projects ?? null} showCatalog={showCatalog} placeValues={placeValues} seatNote={seatNote} />;
  } catch (error) {
    if (error instanceof LoomError) notFound();
    throw error;
  }
}
