import type { BlockNode } from "@loom/core";
import type { PageSummary } from "./types";

const pageListBlocks = new Set(["country-list"]);

/** A country page is a published top-level path, such as `it`. */
export function isCountryPath(pagePath: string): boolean {
  return pagePath !== "" && !pagePath.includes("/");
}

export function countryPages(pages: readonly PageSummary[]): PageSummary[] {
  const countries: PageSummary[] = [];
  for (const page of pages) {
    if (isCountryPath(page.path)) countries.push(page);
  }
  countries.sort((left, right) => left.path.localeCompare(right.path));
  return countries;
}

export function treeUsesPageList(blocks: readonly BlockNode[]): boolean {
  for (const block of blocks) {
    if (pageListBlocks.has(block.type)) return true;
    if (!block.slots) continue;
    for (const children of Object.values(block.slots)) {
      if (treeUsesPageList(children)) return true;
    }
  }
  return false;
}
