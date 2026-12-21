import { readFile } from "node:fs/promises";
import path from "node:path";
import { z } from "zod";
import { resolveContentRoot } from "./content-root";

// Mirrors class/eliteseat.h in the club app, which writes elite-seats.json after every sale.
export const eliteSeatTotal = 100_000;
export const eliteSeatPriceEuros = 1000;
export const eliteSeatBonusPoints = 300;

const holderSchema = z.object({
  userId: z.number().int().positive(),
  at: z.string().max(40),
});

const eliteSeatDocumentSchema = z.object({
  total: z.number().int().positive().max(eliteSeatTotal).default(eliteSeatTotal),
  priceEuros: z.number().int().positive().default(eliteSeatPriceEuros),
  holders: z.array(holderSchema).max(eliteSeatTotal).default([]),
});

export type EliteSeats = {
  total: number;
  priceEuros: number;
  left: number;
};

function eliteSeatFile(): string {
  return path.join(resolveContentRoot(), "loom-private", "elite-seats.json");
}

function formatCount(value: number): string {
  return new Intl.NumberFormat("en-GB").format(value);
}

export function eliteSeatNote(seats: EliteSeats): string {
  return `There are ${formatCount(seats.total)} Elite Seats at €${formatCount(seats.priceEuros)} each, with ${eliteSeatBonusPoints} bonus points per seat. You have to be a member to buy one. ${formatCount(seats.left)} seats left.`;
}

export async function readEliteSeats(): Promise<EliteSeats> {
  const fallback = { total: eliteSeatTotal, priceEuros: eliteSeatPriceEuros, left: eliteSeatTotal };
  let raw: string;
  try {
    raw = await readFile(eliteSeatFile(), "utf8");
  } catch (error) {
    if (error instanceof Error && "code" in error && error.code === "ENOENT") return fallback;
    throw error;
  }
  let json: unknown;
  try {
    json = JSON.parse(raw);
  } catch {
    return fallback;
  }
  const parsed = eliteSeatDocumentSchema.safeParse(json);
  if (!parsed.success) return fallback;
  const total = eliteSeatTotal;
  const sold = Math.min(parsed.data.holders.length, total);
  return { total, priceEuros: eliteSeatPriceEuros, left: total - sold };
}
