import { describe, expect, it } from "vitest";
import { embedSource } from "../src/embed";

describe("embedSource", () => {
  it("rewrites YouTube watches and short links to the nocookie embed", () => {
    expect(embedSource("https://www.youtube.com/watch?v=dQw4w9WgXcQ")?.src).toBe(
      "https://www.youtube-nocookie.com/embed/dQw4w9WgXcQ",
    );
    expect(embedSource("https://youtu.be/dQw4w9WgXcQ")?.kind).toBe("video");
  });

  it("allows Google Maps and rejects other hosts and http", () => {
    expect(embedSource("https://www.google.com/maps/embed?pb=abc")?.kind).toBe("map");
    expect(embedSource("https://maps.google.com/maps?q=Milan")).not.toBeNull();
    expect(embedSource("https://example.com/maps")).toBeNull();
    expect(embedSource("http://www.youtube.com/watch?v=dQw4w9WgXcQ")).toBeNull();
    expect(embedSource("javascript:alert(1)")).toBeNull();
  });
});
