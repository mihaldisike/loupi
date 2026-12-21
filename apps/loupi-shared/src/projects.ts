import { mkdir, readFile, rename, writeFile } from "node:fs/promises";
import path from "node:path";
import { LoomError, slugSchema } from "@loom/core";
import { z } from "zod";
import { resolveContentRoot } from "./content-root";

const idSchema = z.string().regex(/^[A-Za-z0-9_-]{1,80}$/);

export const milestoneSchema = z.object({
  id: idSchema,
  name: z.string().trim().min(1).max(120),
  note: z.string().trim().max(400),
});

export const projectSchema = z.object({
  id: idSchema,
  name: z.string().trim().min(1).max(120),
  summary: z.string().trim().max(400),
  milestones: z.array(milestoneSchema).max(40),
});

export const projectsDocumentSchema = z.object({
  projects: z.array(projectSchema).max(40),
});

export const catalogDocumentSchema = z.object({
  projects: z.array(projectSchema).max(40),
});

export type Milestone = z.infer<typeof milestoneSchema>;
export type Project = z.infer<typeof projectSchema>;
export type Catalog = z.infer<typeof catalogDocumentSchema>;

function projectsFile(siteId: string): string {
  const id = slugSchema.parse(siteId);
  return path.join(resolveContentRoot(), "loom-private", "projects", `${id}.json`);
}

export async function readProjects(siteId: string): Promise<Project[]> {
  const file = projectsFile(siteId);
  let raw: string;
  try {
    raw = await readFile(file, "utf8");
  } catch (error) {
    if (error instanceof Error && "code" in error && error.code === "ENOENT") return [];
    throw error;
  }
  let json: unknown;
  try {
    json = JSON.parse(raw);
  } catch {
    throw new LoomError("invalid_document", "Projects file is not valid JSON.");
  }
  const parsed = projectsDocumentSchema.safeParse(json);
  if (!parsed.success) throw new LoomError("invalid_document", "Projects file is invalid.");
  return parsed.data.projects;
}

export async function readCatalog(siteId: string): Promise<Catalog> {
  const file = projectsFile(siteId);
  let raw: string;
  try {
    raw = await readFile(file, "utf8");
  } catch (error) {
    if (error instanceof Error && "code" in error && error.code === "ENOENT") return { projects: [] };
    throw error;
  }
  let json: unknown;
  try {
    json = JSON.parse(raw);
  } catch {
    throw new LoomError("invalid_document", "Projects file is not valid JSON.");
  }
  const parsed = catalogDocumentSchema.safeParse(json);
  if (!parsed.success) throw new LoomError("invalid_document", "Projects file is invalid.");
  return parsed.data;
}

export async function writeProjects(siteId: string, projects: Project[]): Promise<void> {
  const document = projectsDocumentSchema.parse({ projects });
  const file = projectsFile(siteId);
  await mkdir(path.dirname(file), { recursive: true });
  const temporary = `${file}.${process.pid}.tmp`;
  await writeFile(temporary, `${JSON.stringify({ projects: document.projects }, null, 2)}\n`, "utf8");
  await rename(temporary, file);
}
