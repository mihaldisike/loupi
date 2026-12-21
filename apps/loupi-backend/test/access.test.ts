import { describe, expect, it } from "vitest";
import { hashPassword, verifyPassword } from "../src/auth/passwords";
import { canEditSite } from "../src/auth/types";

describe("editor access", () => {
  it("checks a password without storing it in the clear", () => {
    const stored = hashPassword("correct-horse");
    expect(stored.includes("correct-horse")).toBe(false);
    expect(verifyPassword("correct-horse", stored)).toBe(true);
    expect(verifyPassword("wrong-horse", stored)).toBe(false);
  });

  it("lets an admin edit every site and an editor only the chosen ones", () => {
    expect(canEditSite({ role: "admin", sites: [] }, "loupiclub")).toBe(true);
    expect(canEditSite({ role: "editor", sites: ["loupiclub"] }, "loupiclub")).toBe(true);
    expect(canEditSite({ role: "editor", sites: ["loupiclub"] }, "loupiorg")).toBe(false);
  });
});