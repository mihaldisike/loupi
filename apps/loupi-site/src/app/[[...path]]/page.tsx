import { assertPagePath, LoomError, type SiteConfig } from "@loom/core";
import { LoupiMark, mapBlocks, ProductIcon, RenderBlocks, sectionBlockTypes, slideLinks, usesBlock, type BlockRenderContext, type SlideLink } from "@loom/blocks";
import {
  applicationOrigin,
  clubSections,
  corePerks,
  createLoupiLoom,
  findSection,
  eliteSeatNote,
  groupProducts,
  readCatalog,
  readEliteSeats,
  readVariables,
  resolveRequestedSite,
  splitSummary,
  type ClubSection,
  type Project,
  type SectionGroup,
} from "@loupi/shared";
import { cookies } from "next/headers";
import { notFound } from "next/navigation";
import { cache, type CSSProperties, type ReactNode } from "react";
import { GoalBuilder } from "../../goal-builder";
import { SlideNav } from "../../slide-nav";
import { MenuButton } from "../../menu-button";
import { ThemeToggle } from "../../theme-toggle";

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

/** Org pages built from data rather than content files: the Projects list and one page per section. */
function orgPage(request: PageRequest): { kind: "projects" } | { kind: "section"; section: ClubSection } | null {
  if (request.site.id !== "loupiorg") return null;
  if (request.pagePath === "projects") return { kind: "projects" };
  const section = findSection(request.pagePath);
  return section ? { kind: "section", section } : null;
}

export async function generateMetadata(props: PageProps) {
  try {
    const request = await readRequest(props);
    const built = orgPage(request);
    if (built?.kind === "projects") return { title: "Projects", description: "Every project of Loupi Org." };
    if (built?.kind === "section") return { title: built.section.name, description: built.section.text };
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
  if (site.id === "loupiorg") {
    for (const item of [{ path: "projects", title: "Projects" }, ...clubSections.map((section) => ({ path: section.key, title: section.name }))]) {
      if (!menu.some((existing) => existing.path === item.path)) menu.push(item);
    }
  }
  const appOrigin = applicationOrigin(site.id);
  const barAction = site.id === "loupiclub"
    ? { href: `${appOrigin}/register`, label: "Join the club" }
    : appOrigin ? { href: `${appOrigin}/login`, label: "Login" } : null;
  return (
    <article lang={language} style={style} className="loom-page min-h-dvh" data-site={site.id}>
      <header className="loom-bar sticky top-0 z-10" data-overlay={slides.length > 0 ? "" : undefined}>
        <div className="loom-bar-row">
          <a href={pageHref("", siteQuery)} className="loom-brand" aria-label="Home">
            <LoupiMark color={theme.accent} />
          </a>
          {slides.length > 0 ? null : (
            <nav className="loom-menu" aria-label="Menu">
              {menu.map((item) => (
                <a key={item.path} href={pageHref(item.path, siteQuery)} aria-current={item.path === pagePath ? "page" : undefined}>
                  {menuLabel(item.path, item.title)}
                </a>
              ))}
            </nav>
          )}
          <div className="loom-bar-end">
            <ThemeToggle />
            {barAction ? (
              <a className="loom-pill" href={barAction.href}>
                {barAction.label}
              </a>
            ) : null}
            {slides.length > 0 ? (
              <MenuButton>
                <nav className="loom-burger-menu" aria-label="Menu">
                  {slides.map((slide) => (
                    <a key={slide.id} href={`#${slide.id}`}>
                      {slide.label}
                    </a>
                  ))}
                </nav>
              </MenuButton>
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

function Entry({ id, name, text, detail }: { id: string; name: string; text: string; detail?: ReactNode }) {
  return (
    <article className="loom-entry">
      <span className="loom-entry-icon">
        <ProductIcon id={id} />
      </span>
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

/** Section data for the blocks that show the club sections, filled from the organisation's products. */
function sectionProps(products: readonly Project[]) {
  const { sections, core } = groupProducts(products);
  const payload = ({ section, products: listed }: SectionGroup) => ({
    name: section.name,
    text: section.text,
    color: section.color,
    line: section.line,
    products: listed.map((product) => ({ name: product.name, icon: product.id })),
  });
  return { sections: sections.map(payload), core: payload(core) };
}

function Catalog({ projects, showMilestones }: { projects: readonly Project[]; showMilestones: boolean }) {
  const { sections, core, spare } = groupProducts(projects);
  const bands = [...sections, core, ...(spare.length > 0 ? [{ section: { ...core.section, name: "Also on the list", text: "" }, products: spare }] : [])];
  return (
    <>
      <p className="loom-lead">Three projects, Technology, Life, and Camper, each running its own products with direct partners, on top of the core products everyone needs.</p>
      {bands.map(({ section, products }) => (
        <section key={section.name} className="loom-band" style={{ borderTopColor: section.color }}>
          <h2>{findSection(section.key) ? <a href={`/${section.key}`}>{section.name}</a> : section.name}</h2>
          {section.text ? <p className="loom-band-text">{section.text}</p> : null}
          <div className="loom-entries">
            {products.map((project) => (
              <Entry key={project.id} id={project.id} name={project.name} text={splitSummary(project.summary).text} detail={milestoneDetail(project, showMilestones)} />
            ))}
          </div>
        </section>
      ))}
    </>
  );
}

function SectionPage({ section, products }: { section: ClubSection; products: readonly Project[] }) {
  const listed = groupProducts(products).sections.find((group) => group.section.key === section.key)?.products ?? [];
  const club = applicationOrigin("loupiclub");
  const groups = (section.choices ?? []).map((group) => ({
    key: group.key,
    name: group.name,
    text: group.text,
    options: group.options.map((option) => ({ key: option.key, name: option.name, points: option.points, icon: <ProductIcon id={option.icon} /> })),
  }));
  return (
    <div className="loom-project-page">
      <h1>{section.name}</h1>
      <p className="loom-lead">{section.text}</p>
      {groups.length > 0 ? (
        <GoalBuilder
          sectionName={section.name}
          sectionStyle={{ "--section": section.color, "--section-line": section.line } as CSSProperties}
          groups={groups}
          perks={[...corePerks]}
          joinHref={club ? `${club}/register` : null}
        />
      ) : null}
      <section className="loom-band" style={{ borderTopColor: section.color }}>
        <h2>Products</h2>
        <div className="loom-entries">
          {listed.map((product) => (
            <Entry key={product.id} id={product.id} name={product.name} text={splitSummary(product.summary).text} />
          ))}
        </div>
      </section>
    </div>
  );
}

function PageFrame({
  site,
  pagePath,
  page,
  pages,
  siteQuery,
  orgProducts,
  placeValues,
  seatNote,
}: Awaited<ReturnType<typeof loadPage>> & {
  page: NonNullable<Awaited<ReturnType<typeof loadPage>>["page"]>;
  orgProducts: readonly Project[] | null;
  placeValues: Record<string, string>;
  seatNote: string | null;
}) {
  const theme = themeOf(site);
  const sectionData = orgProducts ? sectionProps(orgProducts) : null;
  const blocks = mapBlocks(page.content.blocks, (block) => {
    if (seatNote && block.type === "price-tabs") return { ...block, props: { ...block.props, seatNote } };
    if (sectionData && sectionBlockTypes.includes(block.type)) return { ...block, props: { ...block.props, ...sectionData } };
    return block;
  });
  const slides = slideLinks(blocks);
  return (
    <SiteChrome site={site} pagePath={pagePath} pages={pages} siteQuery={siteQuery} language={page.language} slides={slides}>
      <RenderBlocks
        className={slides.length > 0 ? "loom-slider-track" : undefined}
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
    </SiteChrome>
  );
}

export default async function PublicPage(props: PageProps) {
  try {
    const request = await readRequest(props);
    const built = orgPage(request);
    if (built) {
      const loom = createLoupiLoom({ readOnly: true });
      const [catalog, pages] = await Promise.all([readCatalog(request.site.id), loom.listPublished(request.site.id)]);
      return (
        <SiteChrome site={request.site} pagePath={request.pagePath} pages={pages} siteQuery={request.siteQuery} language={request.site.defaultLanguage}>
          {built.kind === "projects" ? (
            <div className="loom-project-page">
              <h1>Projects</h1>
              <Catalog projects={catalog.projects} showMilestones />
            </div>
          ) : (
            <SectionPage section={built.section} products={catalog.projects} />
          )}
        </SiteChrome>
      );
    }
    const loaded = await loadPage(props);
    if (!loaded.page) notFound();
    const blocks = loaded.page.content.blocks;
    const seatNote = usesBlock(blocks, "price-tabs") ? eliteSeatNote(await readEliteSeats()) : null;
    const [catalog, variables, cookieStore] = await Promise.all([
      sectionBlockTypes.some((type) => usesBlock(blocks, type)) ? readCatalog("loupiorg") : Promise.resolve(null),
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
    return <PageFrame {...loaded} page={loaded.page} orgProducts={catalog?.projects ?? null} placeValues={placeValues} seatNote={seatNote} />;
  } catch (error) {
    if (error instanceof LoomError) notFound();
    throw error;
  }
}
