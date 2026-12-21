import { readdir, readFile } from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { describe, expect, it } from "vitest";
import { pageDocumentSchema, type BlockNode } from "@loom/core";
import { blockTypes } from "../src/registry";

const contentRoot = path.resolve(path.dirname(fileURLToPath(import.meta.url)), "../../../content");

async function jsonFiles(directory: string): Promise<string[]> {
  const entries = await readdir(directory, { withFileTypes: true });
  const files: string[] = [];
  for (const entry of entries) {
    const full = path.join(directory, entry.name);
    if (entry.isDirectory()) files.push(...(await jsonFiles(full)));
    else if (entry.name.endsWith(".json")) files.push(full);
  }
  return files;
}

function walk(blocks: BlockNode[], visit: (block: BlockNode) => void) {
  for (const block of blocks) {
    visit(block);
    for (const children of Object.values(block.slots ?? {})) walk(children, visit);
  }
}

describe("published pages", () => {
  it("only uses blocks this package can render", async () => {
    const sites = (await readdir(contentRoot)).filter((name) => name.startsWith("loom-content-"));
    const known = new Set(blockTypes());
    const seen = new Set<string>();
    expect(sites.length).toBeGreaterThan(0);
    for (const site of sites) {
      for (const file of await jsonFiles(path.join(contentRoot, site))) {
        const document = pageDocumentSchema.parse(JSON.parse(await readFile(file, "utf8")));
        walk(document.content.blocks, (block) => {
          seen.add(block.type);
          expect(known.has(block.type), `${file} uses ${block.type}`).toBe(true);
        });
      }
    }
    expect(seen.has("hero")).toBe(true);
    expect(seen.has("story-list")).toBe(true);
    expect(seen.has("link-columns")).toBe(true);
    expect(seen.has("project-list")).toBe(false);
  });
});
