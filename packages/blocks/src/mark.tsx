import { MARK_DOTS, MARK_INK, MARK_VIEW } from "./mark-data";
import { safeColor } from "./value";

type Rect = readonly [number, number, number, number];

function unpack(packed: string): Rect[] {
  const values = packed.split(",").map(Number);
  const rects: Rect[] = [];
  for (let index = 0; index < values.length; index += 4) {
    rects.push([values[index] ?? 0, values[index + 1] ?? 0, values[index + 2] ?? 0, values[index + 3] ?? 0]);
  }
  return rects;
}

const ink = unpack(MARK_INK);
const dots = unpack(MARK_DOTS);

export type MarkColors = {
  ink: string;
  dot: string;
};

/** Letters use the logo color, then the item color. Dots use the item color. */
export function markColors(color: string, logo: string, fallbackColor = "", fallbackLogo = ""): MarkColors {
  const accent = safeColor(color) ?? safeColor(fallbackColor);
  const letters = safeColor(logo) ?? safeColor(fallbackLogo) ?? accent;
  return {
    ink: letters ?? "currentColor",
    dot: accent ?? letters ?? "#d75a33",
  };
}

export function LoupiMark({
  color = "",
  logo = "",
  className = "loom-logo",
}: {
  color?: string;
  logo?: string;
  className?: string;
}) {
  const paints = markColors(color, logo);
  return (
    <svg className={className} viewBox={`0 0 ${MARK_VIEW.width} ${MARK_VIEW.height}`} aria-hidden="true">
      <g fill={paints.ink}>
        {ink.map(([x, y, width, height], index) => (
          <rect key={index} x={x} y={y} width={width} height={height} />
        ))}
      </g>
      <g fill={paints.dot}>
        {dots.map(([x, y, width, height], index) => (
          <rect key={index} x={x} y={y} width={width} height={height} />
        ))}
      </g>
    </svg>
  );
}
