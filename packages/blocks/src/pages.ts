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

/** True when any block in the tree, slots included, matches. */
export function someBlock(blocks: readonly BlockNode[], match: (block: BlockNode) => boolean): boolean {
  for (const block of blocks) {
    if (match(block)) return true;
    if (!block.slots) continue;
    for (const children of Object.values(block.slots)) {
      if (someBlock(children, match)) return true;
    }
  }
  return false;
}

/** Rebuilds the tree, slots included, passing every block through `change`. */
export function mapBlocks(blocks: readonly BlockNode[], change: (block: BlockNode) => BlockNode): BlockNode[] {
  return blocks.map((block) => {
    const changed = change(block);
    if (!changed.slots) return changed;
    const slots: Record<string, BlockNode[]> = {};
    for (const [name, children] of Object.entries(changed.slots)) slots[name] = mapBlocks(children, change);
    return { ...changed, slots };
  });
}

export function usesBlock(blocks: readonly BlockNode[], type: string): boolean {
  return someBlock(blocks, (block) => block.type === type);
}

export function treeUsesPageList(blocks: readonly BlockNode[]): boolean {
  return someBlock(blocks, (block) => pageListBlocks.has(block.type));
}
