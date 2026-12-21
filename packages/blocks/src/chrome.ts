import type { BlockRenderContext } from "./types";

export const surface = "rounded-3xl border border-[var(--line)] bg-[var(--card)] shadow-[var(--shadow)]";

export const pill = "loom-pill";

export function headingStyle(context: BlockRenderContext): { fontFamily: string } {
  return { fontFamily: context.theme.headingFont };
}
