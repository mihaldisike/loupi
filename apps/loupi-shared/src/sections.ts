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
  /** What a member picks on the section's page. The picks add up to the section's points goal. */
  choices?: readonly ChoiceGroup[];
};

/** One pick per group, e.g. the type of car. `icon` names a ProductIcon. */
export type ChoiceGroup = {
  key: string;
  name: string;
  text: string;
  options: readonly { key: string; name: string; points: number; icon: string }[];
};

/** A perk opened when the combined points in Core reach `points`. */
export type CorePerk = { points: number; title: string; text: string };

const orange = "#d75a33";
const green = "#2e9e5b";

/**
 * Points for the Camper picks. City car, saloon and off-road are set; the others are placeholders
 * to be confirmed.
 */
const camperChoices: readonly ChoiceGroup[] = [
  {
    key: "metafora",
    name: "Metaforá",
    text: "Choose the car you want.",
    options: [
      { key: "city", name: "City car", points: 10_000, icon: "car-city" },
      { key: "saloon", name: "Saloon", points: 25_000, icon: "car-saloon" },
      { key: "mpv", name: "MPV", points: 35_000, icon: "car-mpv" },
      { key: "convertible", name: "Convertible", points: 60_000, icon: "car-convertible" },
      { key: "coupe", name: "Coupé", points: 70_000, icon: "car-coupe" },
      { key: "offroad", name: "Off-road", points: 100_000, icon: "car-offroad" },
    ],
  },
  {
    key: "home",
    name: "Home",
    text: "Choose the home you want.",
    options: [
      { key: "studio", name: "Studio", points: 50_000, icon: "home-studio" },
      { key: "apartment", name: "Apartment", points: 120_000, icon: "home-apartment" },
      { key: "townhouse", name: "Townhouse", points: 200_000, icon: "home-townhouse" },
      { key: "villa", name: "Villa", points: 400_000, icon: "home-villa" },
    ],
  },
];

/** In TLC order: Technology, Life, Camper. */
export const clubSections: readonly ClubSection[] = [
  { key: "technology", name: "Technology", text: "Apps built for specific needs, and apps that help with daily life.", color: "#17b3c4", line: orange },
  { key: "life", name: "Life", text: "Protecting life: hospitals, medicines, and insurance.", color: green, line: orange },
  { key: "camper", name: "Camper", text: "Homes, cars, the means of transport, and food.", color: "#2f6fd6", line: green, choices: camperChoices },
];

/** Core combines the points of all three sections. Placeholder goals and perks, to be confirmed. */
export const corePerks: readonly CorePerk[] = [
  { points: 50_000, title: "Core member", text: "Energy and water at member prices." },
  { points: 150_000, title: "Core plus", text: "Banking with no fees." },
  { points: 300_000, title: "Core full", text: "Energy, water, and banking at little or no cost." },
];

export function findSection(key: string): ClubSection | undefined {
  return clubSections.find((section) => section.key === key);
}

export const coreSection: ClubSection = {
  key: "core",
  name: "Core",
  text: "The things everyone needs. Every section relies on them.",
  color: "#111111",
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
