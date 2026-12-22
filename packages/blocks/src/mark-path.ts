import { MARK_DOTS, MARK_INK } from "./mark-data";

type Rect = readonly [number, number, number, number];

function unpack(packed: string): Rect[] {
  const values = packed.split(",").map(Number);
  const rects: Rect[] = [];
  for (let index = 0; index < values.length; index += 4) {
    rects.push([values[index] ?? 0, values[index + 1] ?? 0, values[index + 2] ?? 0, values[index + 3] ?? 0]);
  }
  return rects;
}

/**
 * Pixel runs as a single path. One path is filled in one pass, so neighbouring runs blend
 * smoothly instead of showing thin seams between rows.
 */
function runsPath(rects: readonly Rect[]): string {
  return rects.map(([x, y, width, height]) => `M${x} ${y}h${width}v${height}h${-width}z`).join("");
}

const inkRects = unpack(MARK_INK);

export const MARK_INK_PATH = runsPath(inkRects);
export const MARK_DOTS_PATH = runsPath(unpack(MARK_DOTS));

/** The capital lambda: the ink runs left of the second letter. */
export const LAMBDA_PATH = runsPath(inkRects.filter(([x]) => x < 82));
export const LAMBDA_VIEWBOX = "5.5 8 76 76";
