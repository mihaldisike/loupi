import { describe, expect, it } from "vitest";
import { countryPages, isCountryPath, treeUsesPageList } from "../src/pages";

describe("page list", () => {
  it("treats only a top-level path as a country", () => {
    expect(isCountryPath("it")).toBe(true);
    expect(isCountryPath("")).toBe(false);
    expect(isCountryPath("it/milan")).toBe(false);
    expect(countryPages([
      { path: "", title: "Home" },
      { path: "it/milan", title: "Milan" },
      { path: "fr", title: "France" },
      { path: "it", title: "Italy" },
    ])).toEqual([
      { path: "fr", title: "France" },
      { path: "it", title: "Italy" },
    ]);
  });

  it("reads the page list only when a block asks for it", () => {
    expect(treeUsesPageList([{ id: "a", type: "hero", props: {} }])).toBe(false);
    expect(treeUsesPageList([{ id: "a", type: "country-list", props: {} }])).toBe(true);
    expect(
      treeUsesPageList([{ id: "a", type: "columns", props: {}, slots: { column1: [{ id: "b", type: "country-list", props: {} }] } }]),
    ).toBe(true);
  });
});
