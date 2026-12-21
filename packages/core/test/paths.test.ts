import { describe, expect, it } from "vitest";
import { LoomError } from "../src/errors";
import { assertPagePath, assertStorePath, fileToPagePath, pagePathToFile } from "../src/paths";

describe("page paths", () => {
  it("maps the home page to index.json", () => {
    expect(pagePathToFile("")).toBe("index.json");
    expect(fileToPagePath("index.json")).toBe("");
  });

  it("maps nested slugs to a json file", () => {
    expect(pagePathToFile("it/projects/rent-milano")).toBe("it/projects/rent-milano.json");
    expect(fileToPagePath("it/projects/rent-milano.json")).toBe("it/projects/rent-milano");
  });

  it("rejects slugs outside a-z, 0-9, and single hyphens", () => {
    for (const value of ["IT", "rent_milano", "-rent", "rent-", "rent--milano", "a/../b", "has space"]) {
      expect(() => assertPagePath(value)).toThrow(LoomError);
    }
  });

  it("ignores system files when mapping back to a page path", () => {
    expect(fileToPagePath("_data/club.json")).toBeNull();
    expect(fileToPagePath(".history/loupi/_index/2026.json")).toBeNull();
  });
});

describe("store paths", () => {
  it("rejects traversal and absolute paths", () => {
    for (const value of ["../secret.json", "a/../../secret.json", "/etc/passwd", "foo/../x.json", "a\0b", "", "a//b"]) {
      expect(() => assertStorePath(value)).toThrow(LoomError);
    }
  });

  it("allows history and data folders", () => {
    expect(assertStorePath(".history/loupi/_index/2026-01-01T00-00-00.000Z.json")).toBe(
      ".history/loupi/_index/2026-01-01T00-00-00.000Z.json",
    );
    expect(assertStorePath("_data/members-total.json")).toBe("_data/members-total.json");
  });
});
