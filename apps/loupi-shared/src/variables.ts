import { mkdir, readFile, rename, writeFile } from "node:fs/promises";
import path from "node:path";
import { LoomError, slugSchema } from "@loom/core";
import { z } from "zod";
import { resolveContentRoot } from "./content-root";

const idSchema = z.string().regex(/^[A-Za-z0-9_-]{1,80}$/);
const keySchema = z.string().regex(/^[a-z][a-z0-9-]{0,40}$/);
const codeSchema = z.string().regex(/^[a-z]{2}$/);
const envSchema = z.string().regex(/^LOOM_DATA_[A-Z0-9_]{1,32}$/);
const pathPartSchema = /^[A-Za-z0-9_-]{1,40}$/;

export const variableValueSchema = z.object({
  code: codeSchema,
  text: z.string().max(2000),
});

export const variableSchema = z.object({
  id: idSchema,
  key: keySchema,
  label: z.string().trim().min(1).max(80),
  sourceEnv: z.union([envSchema, z.literal("")]),
  sourcePath: z.string().max(120),
  values: z.array(variableValueSchema).max(60),
});

export const variablesDocumentSchema = z.object({
  variables: z.array(variableSchema).max(80),
});

export type VariableValue = z.infer<typeof variableValueSchema>;
export type Variable = z.infer<typeof variableSchema>;

function variablesFile(siteId: string): string {
  const id = slugSchema.parse(siteId);
  return path.join(resolveContentRoot(), "loom-private", "variables", `${id}.json`);
}

export async function readVariables(siteId: string): Promise<Variable[]> {
  const file = variablesFile(siteId);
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
    throw new LoomError("invalid_document", "Variables file is not valid JSON.");
  }
  const parsed = variablesDocumentSchema.safeParse(json);
  if (!parsed.success) throw new LoomError("invalid_document", "Variables file is invalid.");
  return parsed.data.variables;
}

export async function writeVariables(siteId: string, variables: Variable[]): Promise<void> {
  const keys = new Set<string>();
  for (const item of variables) {
    if (keys.has(item.key)) throw new LoomError("invalid_document", `Two variables use the key "${item.key}".`);
    keys.add(item.key);
  }
  const document = variablesDocumentSchema.parse({ variables });
  const file = variablesFile(siteId);
  await mkdir(path.dirname(file), { recursive: true });
  const temporary = `${file}.${process.pid}.tmp`;
  await writeFile(temporary, `${JSON.stringify(document, null, 2)}\n`, "utf8");
  await rename(temporary, file);
}

function textOf(value: unknown): string | null {
  if (typeof value === "string" || typeof value === "number" || typeof value === "boolean") return String(value);
  return null;
}

function codeOf(value: unknown): string | null {
  if (typeof value !== "string") return null;
  const code = value.trim().toLowerCase();
  return /^[a-z]{2}$/.test(code) ? code : null;
}

/** Turn a JSON payload into jurisdiction values. Objects map codes to text. Arrays use country/code plus value/text. */
export function valuesFromPayload(payload: unknown, pointer: string): VariableValue[] {
  let current = payload;
  for (const part of pointer.split(".").map((item) => item.trim()).filter((item) => item.length > 0)) {
    if (!pathPartSchema.test(part)) return [];
    if (!current || typeof current !== "object" || Array.isArray(current)) return [];
    if (!Object.prototype.hasOwnProperty.call(current, part)) return [];
    current = (current as Record<string, unknown>)[part];
  }
  const values: VariableValue[] = [];
  if (Array.isArray(current)) {
    for (const item of current) {
      if (!item || typeof item !== "object") continue;
      const record = item as Record<string, unknown>;
      const code = codeOf(record.country ?? record.code ?? record.jurisdiction);
      const text = textOf(record.value ?? record.text ?? record.count);
      if (!code || text === null) continue;
      values.push({ code, text });
    }
    return values;
  }
  if (current && typeof current === "object") {
    for (const [key, item] of Object.entries(current)) {
      const code = codeOf(key);
      const text = textOf(item);
      if (!code || text === null) continue;
      values.push({ code, text });
    }
  }
  return values;
}

export async function fetchVariableValues(envName: string, pointer: string): Promise<VariableValue[]> {
  const name = envSchema.safeParse(envName);
  if (!name.success) throw new LoomError("invalid_document", "Could not read that source.");
  const raw = process.env[name.data]?.trim();
  if (!raw) throw new LoomError("invalid_document", "Could not read that source.");
  let url: URL;
  try {
    url = new URL(raw);
  } catch {
    throw new LoomError("invalid_document", "Could not read that source.");
  }
  if (url.protocol !== "http:" && url.protocol !== "https:") {
    throw new LoomError("invalid_document", "The source URL must be http or https.");
  }
  if (url.username || url.password) throw new LoomError("invalid_document", "The source URL must not include a password.");
  if (isMetadataHost(url.hostname)) throw new LoomError("invalid_document", "That source address is not allowed.");
  const response = await fetch(url, {
    redirect: "error",
    signal: AbortSignal.timeout(5000),
    headers: { accept: "application/json" },
  });
  if (!response.ok) throw new LoomError("invalid_document", `The source returned ${response.status}.`);
  const body = await readBounded(response, 1_000_000);
  let json: unknown;
  try {
    json = JSON.parse(body);
  } catch {
    throw new LoomError("invalid_document", "The source did not return JSON.");
  }
  const values = valuesFromPayload(json, pointer);
  if (values.length === 0) throw new LoomError("invalid_document", "No jurisdiction values were found in that JSON.");
  return values;
}

function isMetadataHost(hostname: string): boolean {
  const host = hostname.toLowerCase().replace(/^\[|\]$/g, "");
  return host === "169.254.169.254" || host === "metadata.google.internal" || host.endsWith(".metadata.google.internal");
}

async function readBounded(response: Response, max: number): Promise<string> {
  const declared = Number(response.headers.get("content-length"));
  if (Number.isFinite(declared) && declared > max) throw new LoomError("invalid_document", "The source response is too large.");
  if (!response.body) return "";
  const reader = response.body.getReader();
  const chunks: Uint8Array[] = [];
  let size = 0;
  for (;;) {
    const step = await reader.read();
    if (step.done) break;
    size += step.value.byteLength;
    if (size > max) {
      await reader.cancel();
      throw new LoomError("invalid_document", "The source response is too large.");
    }
    chunks.push(step.value);
  }
  return Buffer.concat(chunks).toString("utf8");
}
