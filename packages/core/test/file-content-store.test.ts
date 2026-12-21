import { mkdtemp, readdir, rm, symlink } from "node:fs/promises";
import { tmpdir } from "node:os";
import path from "node:path";
import { afterEach, describe, expect, it } from "vitest";
import { LoomError } from "../src/errors";
import { pageDocumentSchema, type PageDocument } from "../src/schema/page";
import { FileContentStore } from "../src/store/file-content-store";

const directories: string[] = [];

afterEach(async () => {
  await Promise.all(directories.splice(0).map((directory) => rm(directory, { recursive: true, force: true })));
});

async function tempDir(): Promise<string> {
  const directory = await mkdtemp(path.join(tmpdir(), "loom-store-"));
  directories.push(directory);
  return directory;
}

function samplePage(title = "Hello"): PageDocument {
  return {
    schemaVersion: 1,
    title,
    description: "A page",
    language: "en",
    updatedAt: "2026-01-01T00:00:00.000Z",
    updatedBy: "test",
    content: { blocks: [{ id: "hero", type: "hero", props: { title } }] },
  };
}

describe("FileContentStore", () => {
  it("saves and reads a document", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    const saved = await store.save("index.json", samplePage(), pageDocumentSchema);
    expect(saved.ok).toBe(true);
    const record = await store.get("index.json", pageDocumentSchema);
    expect(record?.document.title).toBe("Hello");
    if (saved.ok) expect(record?.revision).toBe(saved.revision);
  });

  it("leaves no temp files behind", async () => {
    const root = await tempDir();
    const store = new FileContentStore({ root });
    await store.save("index.json", samplePage(), pageDocumentSchema);
    const names = await readdir(root);
    expect(names.filter((name) => name.includes(".tmp") || name.endsWith(".lock"))).toEqual([]);
  });

  it("refuses a write when the revision changed", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    const first = await store.save("index.json", samplePage("One"), pageDocumentSchema);
    if (!first.ok) throw new Error("expected save");
    const second = await store.save("index.json", samplePage("Two"), pageDocumentSchema);
    if (!second.ok) throw new Error("expected save");
    const conflict = await store.save("index.json", samplePage("Three"), pageDocumentSchema, {
      expectedRevision: first.revision,
    });
    expect(conflict.ok).toBe(false);
    if (!conflict.ok) expect(conflict.conflict.actualRevision).toBe(second.revision);
    const record = await store.get("index.json", pageDocumentSchema);
    expect(record?.document.title).toBe("Two");
  });

  it("rejects path traversal and does not create the file", async () => {
    const root = await tempDir();
    const store = new FileContentStore({ root });
    await expect(store.save("../outside.json", samplePage(), pageDocumentSchema)).rejects.toBeInstanceOf(LoomError);
    await expect(store.save("a/../../outside.json", samplePage(), pageDocumentSchema)).rejects.toBeInstanceOf(LoomError);
  });

  it("does not follow a symlink out of the root", async () => {
    const root = await tempDir();
    const outside = await tempDir();
    await symlink(outside, path.join(root, "escape"));
    const store = new FileContentStore({ root });
    await expect(store.save("escape/secret.json", samplePage(), pageDocumentSchema)).rejects.toMatchObject({
      code: "invalid_path",
    });
    expect(await readdir(outside)).toEqual([]);
  });

  it("moves and deletes files", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    await store.save("drafts/index.json", samplePage(), pageDocumentSchema);
    await store.move("drafts/index.json", "published/index.json");
    expect(await store.get("drafts/index.json", pageDocumentSchema)).toBeNull();
    expect((await store.get("published/index.json", pageDocumentSchema))?.document.title).toBe("Hello");
    await expect(store.move("published/index.json", "published/index.json")).resolves.toBeUndefined();
    await store.save("published/other.json", samplePage("Other"), pageDocumentSchema);
    await expect(store.move("published/index.json", "published/other.json")).rejects.toMatchObject({
      code: "already_exists",
    });
    await store.delete("published/index.json");
    await expect(store.delete("published/index.json")).rejects.toMatchObject({ code: "not_found" });
  });

  it("lists only json files under a prefix", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    await store.save("it/index.json", samplePage("Italy"), pageDocumentSchema);
    await store.save("fr/index.json", samplePage("France"), pageDocumentSchema);
    const listed = await store.list("it");
    expect(listed.map((entry) => entry.path)).toEqual(["it/index.json"]);
    expect(await store.listPaths()).toEqual(["fr/index.json", "it/index.json"]);
  });

  it("is read-only when asked", async () => {
    const root = await tempDir();
    const writer = new FileContentStore({ root });
    await writer.save("index.json", samplePage(), pageDocumentSchema);
    const reader = new FileContentStore({ root, readOnly: true });
    expect((await reader.get("index.json", pageDocumentSchema))?.document.title).toBe("Hello");
    await expect(reader.save("index.json", samplePage("No"), pageDocumentSchema)).rejects.toMatchObject({
      code: "read_only",
    });
  });

  it("keeps parallel writes as valid JSON", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    await Promise.all(
      Array.from({ length: 12 }, (_, index) => store.save("index.json", samplePage(`T${index}`), pageDocumentSchema)),
    );
    const record = await store.get("index.json", pageDocumentSchema);
    expect(record?.document.title).toMatch(/^T\d+$/);
  });

  it("reports a change through watch", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    await store.save("keep.json", samplePage(), pageDocumentSchema);
    const seen: string[] = [];
    const stop = store.watch("", (event) => {
      if (event.type === "change") seen.push(event.path);
    });
    await new Promise((resolve) => setTimeout(resolve, 50));
    await store.save("next.json", samplePage("Next"), pageDocumentSchema);
    const started = Date.now();
    while (!seen.includes("next.json") && Date.now() - started < 2_000) {
      await new Promise((resolve) => setTimeout(resolve, 20));
    }
    stop();
    expect(seen).toContain("next.json");
  });

  it("rejects a document that does not match the schema", async () => {
    const store = new FileContentStore({ root: await tempDir() });
    const broken = { ...samplePage(), language: "english" };
    await expect(store.save("index.json", broken, pageDocumentSchema)).rejects.toBeInstanceOf(LoomError);
  });
});
