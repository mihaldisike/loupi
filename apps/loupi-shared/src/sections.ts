import type { Project } from "./projects";

/**
 * The club's three sections, and the organisation's core products that every section relies on.
 * A product is filed by the first word of its summary ("Life. Hospitals and clinics."), matched
 * against a section's key or name, so a section can be renamed without touching every product.
 */
export type ClubSection = {
  key: string;
  name: string;
  text: string;
  /** Fill colour. */
  color: string;
  /** Outline colour. */
  line: string;
};

const orange = "#d75a33";
const green = "#2e9e5b";

/** In TLC order: Technology, Life, Camper. */
export const clubSections: readonly ClubSection[] = [
  { key: "technology", name: "Technology", text: "Apps built for specific needs, and apps that help with daily life.", color: "#17b3c4", line: orange },
  { key: "life", name: "Life", text: "Protecting life: hospitals, medicines, and insurance.", color: green, line: orange },
  { key: "camper", name: "Camper", text: "Homes, cars, the means of transport, and food.", color: "#2f6fd6", line: green },
];

export const coreSection: ClubSection = {
  key: "core",
  name: "Core",
  text: "The things everyone needs. Every section relies on them.",
  color: "#b8923a",
  line: "#b8923a",
};

/** Splits "Life. Hospitals and clinics." into its section word and the rest. */
export function splitSummary(summary: string): { kicker: string; text: string } {
  const match = /^([A-Za-z][A-Za-z ]{0,24})\.\s+(\S[\s\S]*)$/.exec(summary);
  const kicker = match?.[1];
  const text = match?.[2];
  if (!kicker || !text) return { kicker: "", text: summary };
  return { kicker, text };
}

function belongsTo(product: Project, section: ClubSection): boolean {
  const kicker = splitSummary(product.summary).kicker;
  return [section.key, section.name].some((name) => kicker.localeCompare(name, undefined, { sensitivity: "accent" }) === 0);
}

export type SectionGroup = { section: ClubSection; products: Project[] };

/** Products under each club section, the core products, and anything not filed yet. */
export function groupProducts(products: readonly Project[]): { sections: SectionGroup[]; core: SectionGroup; spare: Project[] } {
  const used = new Set<string>();
  const take = (section: ClubSection): SectionGroup => {
    const listed = products.filter((product) => belongsTo(product, section));
    for (const product of listed) used.add(product.id);
    return { section, products: listed };
  };
  const sections = clubSections.map(take);
  const core = take(coreSection);
  return { sections, core, spare: products.filter((product) => !used.has(product.id)) };
}
