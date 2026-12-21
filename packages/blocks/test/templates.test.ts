import { describe, expect, it } from "vitest";
import { pageDocumentSchema } from "@loom/core";
import { blockTypes } from "../src/registry";
import { pageTemplates } from "../src/templates";

describe("page templates", () => {
  it("covers the OpenAI and Claude base layouts with blocks this package can render", () => {
    const known = new Set(blockTypes());
    expect(pageTemplates.map((template) => template.id)).toEqual([
      "news-index",
      "product",
      "pricing",
      "article",
      "split",
      "directory",
      "feature",
      "showcase",
      "announce",
      "chat",
      "answer",
      "thread",
      "canvas",
      "models",
      "agents",
      "workspace",
      "docs",
      "research",
      "changelog",
      "enterprise",
      "compare",
      "steps",
      "gallery",
      "policy",
      "contact-page",
      "blank",
    ]);
    for (const template of pageTemplates) {
      const document = pageDocumentSchema.parse({
        schemaVersion: 1,
        title: template.name,
        description: template.description,
        language: "en",
        updatedAt: "2026-11-12T12:00:00.000Z",
        updatedBy: "template",
        content: { blocks: template.blocks },
      });
      for (const block of document.content.blocks) expect(known.has(block.type)).toBe(true);
    }
  });
});