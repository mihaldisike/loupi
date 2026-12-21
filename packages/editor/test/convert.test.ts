import { describe, expect, it } from "vitest";
import type { BlockNode } from "@loom/core";
import { loomToPuck, puckToLoom, type PuckItem } from "../src/convert";

const hero: BlockNode = {
  id: "hero-1",
  type: "hero",
  props: {
    title: "Loupi",
    subtitle: "Hello",
    image: "",
    buttons: [{ label: "Club", href: "/club" }],
  },
};

describe("puck adapter", () => {
  it("round-trips a block and keeps array fields out of slots", () => {
    const restored = puckToLoom(loomToPuck([hero]));
    expect(restored).toEqual([hero]);
  });

  it("round-trips a column slot and drops functions", () => {
    const columns: BlockNode = {
      id: "cols",
      type: "columns",
      props: { columns: 2 },
      slots: { column1: [hero], column2: [] },
    };
    const data = loomToPuck([columns]);
    const first = data.content[0];
    expect(first?.props.column1).toEqual([
      expect.objectContaining({ type: "hero", props: expect.objectContaining({ id: "hero-1", title: "Loupi" }) }),
    ]);
    const item: PuckItem = {
      type: "columns",
      props: {
        ...(first?.props ?? {}),
        render: () => null,
      },
    };
    const restored = puckToLoom({ content: [item] });
    expect(restored[0]?.slots?.column1?.[0]?.props.title).toBe("Loupi");
    expect(restored[0]?.props).not.toHaveProperty("render");
    expect(restored[0]?.props).not.toHaveProperty("column1");
  });
});
