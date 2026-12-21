import { describe, expect, it } from "vitest";
import { countryFromRegion, regionHref } from "../src/region";

describe("countryFromRegion", () => {
  it("uses the timezone as the region", () => {
    expect(countryFromRegion(["en-US"], "Europe/Rome")).toBe("it");
    expect(countryFromRegion(["en"], "Europe/Paris")).toBe("fr");
    expect(countryFromRegion(["de-DE"], "Europe/Berlin")).toBe("de");
  });

  it("uses a language region when the timezone is unknown", () => {
    expect(countryFromRegion(["fr-BE", "fr"], "Etc/Unknown")).toBe("be");
  });

  it("does not guess a country from a language with no region", () => {
    expect(countryFromRegion(["en"], "Etc/Unknown")).toBeNull();
  });

  it("builds one address for a match and one for the full list", () => {
    expect(regionHref("it")).toBe("/it");
    expect(regionHref("fr", "loupiorg")).toBe("/fr?site=loupiorg");
    expect(regionHref(null)).toBe("/?all=1");
    expect(regionHref(null, "loupiorg")).toBe("/?site=loupiorg&all=1");
  });
});
