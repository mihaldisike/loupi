import {
  cardGrid,
  contact,
  cta,
  embed,
  faq,
  hero,
  image,
  imageGallery,
  richText,
  twoPathChooser,
} from "./blocks/content";
import { linkColumns, plans, priceTabs, quote, stats, storyList } from "./blocks/editorial";
import { columns, divider, spacer } from "./blocks/layout";
import { companies } from "./blocks/companies";
import { countryList } from "./blocks/lists";
import { fillMeters, partners, perkLadder, reasons, sectionCards, slide } from "./blocks/slides";
import { banner, featureRow, list, notice, section, steps, testimonials } from "./blocks/sections";
import { buttons, heading, table, variable } from "./blocks/structure";
import type { BlockDefinition } from "./types";

export const blocks: readonly BlockDefinition[] = [
  columns,
  section,
  spacer,
  divider,
  slide,
  hero,
  twoPathChooser,
  richText,
  image,
  imageGallery,
  cardGrid,
  cta,
  faq,
  contact,
  embed,
  storyList,
  companies,
  plans,
  priceTabs,
  quote,
  stats,
  linkColumns,
  countryList,
  heading,
  buttons,
  table,
  variable,
  featureRow,
  steps,
  banner,
  list,
  testimonials,
  notice,
  reasons,
  fillMeters,
  perkLadder,
  partners,
  sectionCards,
];

const byType = new Map<string, BlockDefinition>();
for (const block of blocks) {
  if (byType.has(block.type)) throw new Error(`Duplicate block type "${block.type}".`);
  byType.set(block.type, block);
}

export function getBlock(type: string): BlockDefinition | undefined {
  return byType.get(type);
}

export function blockTypes(): string[] {
  return blocks.map((block) => block.type);
}
