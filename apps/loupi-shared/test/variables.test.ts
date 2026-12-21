import { describe, expect, it } from "vitest";
import { valuesFromPayload } from "../src/variables";

describe("valuesFromPayload", () => {
  it("reads a map of country codes", () => {
    expect(valuesFromPayload({ it: "Rome", FR: "Paris" }, "")).toEqual([
      { code: "it", text: "Rome" },
      { code: "fr", text: "Paris" },
    ]);
  });

  it("reads an array and a dotted path", () => {
    const payload = { stats: { members_by_country: [{ country: "IT", count: 12 }, { country: "de", value: "4" }] } };
    expect(valuesFromPayload(payload, "stats.members_by_country")).toEqual([
      { code: "it", text: "12" },
      { code: "de", text: "4" },
    ]);
  });

  it("ignores values that are not a jurisdiction", () => {
    expect(valuesFromPayload({ updated_at: "2026-01-01", total: 3 }, "")).toEqual([]);
  });

  it("does not walk object internals", () => {
    expect(valuesFromPayload({ it: "Rome" }, "__proto__.it")).toEqual([]);
    expect(valuesFromPayload({ it: "Rome" }, "constructor")).toEqual([]);
  });
});
