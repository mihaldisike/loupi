import type { BlockNode, JsonValue } from "@loom/core";
import { getBlock } from "@loom/blocks";

export type PuckItem = {
  type: string;
  props: Record<string, unknown>;
};

export type PuckData = {
  root: { props: Record<string, unknown> };
  content: PuckItem[];
};

const BLOCK_TYPE = /^[a-z0-9-]+$/;
const BLOCK_ID = /^[A-Za-z0-9_-]{1,80}$/;

export function jsonValue(value: unknown): JsonValue | undefined {
  if (value === null) return null;
  if (typeof value === "string" || typeof value === "boolean") return value;
  if (typeof value === "number") return Number.isFinite(value) ? value : undefined;
  if (Array.isArray(value)) {
    const items: JsonValue[] = [];
    for (const item of value) {
      const next = jsonValue(item);
      if (next !== undefined) items.push(next);
    }
    return items;
  }
  if (typeof value === "object") {
    const out: Record<string, JsonValue> = {};
    for (const [key, item] of Object.entries(value)) {
      const next = jsonValue(item);
      if (next !== undefined) out[key] = next;
    }
    return out;
  }
  return undefined;
}

export function jsonProps(value: unknown): Record<string, JsonValue> {
  const json = jsonValue(value);
  if (typeof json === "object" && json !== null && !Array.isArray(json)) return json;
  return {};
}

function slotNames(type: string, block?: BlockNode): string[] {
  const known = Object.keys(getBlock(type)?.slots ?? {});
  if (known.length > 0 || getBlock(type)) return known;
  return Object.keys(block?.slots ?? {});
}

function blockId(value: unknown, fallback: string): string {
  const raw = typeof value === "string" ? value : fallback;
  if (BLOCK_ID.test(raw)) return raw;
  const cleaned = raw.replace(/[^A-Za-z0-9_-]/g, "").slice(0, 80);
  return cleaned.length > 0 ? cleaned : fallback;
}

function isItem(value: unknown): value is PuckItem {
  if (typeof value !== "object" || value === null) return false;
  const item = value as { type?: unknown; props?: unknown };
  return typeof item.type === "string" && typeof item.props === "object" && item.props !== null && !Array.isArray(item.props);
}

function itemToBlock(item: PuckItem, index: number): BlockNode | null {
  if (!BLOCK_TYPE.test(item.type)) return null;
  const source = { ...item.props };
  const id = blockId(source.id, `block-${index}`);
  delete source.id;
  const names = new Set(slotNames(item.type));
  if (!getBlock(item.type)) {
    for (const [key, value] of Object.entries(source)) {
      if (Array.isArray(value) && value.length > 0 && value.every(isItem)) names.add(key);
    }
  }
  const slots: Record<string, BlockNode[]> = {};
  for (const name of names) {
    const value = source[name];
    delete source[name];
    const children = Array.isArray(value) ? value : [];
    slots[name] = children.flatMap((child, childIndex) => {
      if (!isItem(child)) return [];
      const block = itemToBlock(child, childIndex);
      return block ? [block] : [];
    });
  }
  const props = jsonProps(source);
  const block: BlockNode = { id, type: item.type, props };
  if (Object.keys(slots).length > 0) block.slots = slots;
  return block;
}

export function loomToPuck(blocks: BlockNode[]): PuckData {
  return {
    root: { props: {} },
    content: blocks.map((block) => blockToItem(block)),
  };
}

function blockToItem(block: BlockNode): PuckItem {
  const props: Record<string, unknown> = { id: block.id, ...block.props };
  for (const name of slotNames(block.type, block)) {
    props[name] = (block.slots?.[name] ?? []).map((child) => blockToItem(child));
  }
  return { type: block.type, props };
}

export function puckToLoom(data: { content?: PuckItem[] }): BlockNode[] {
  return (data.content ?? []).flatMap((item, index) => {
    const block = itemToBlock(item, index);
    return block ? [block] : [];
  });
}
