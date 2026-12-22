import { MARK_VIEW } from "./mark-data";
import { MARK_DOTS_PATH, MARK_INK_PATH } from "./mark-path";
import { safeColor } from "./value";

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
      <path fill={paints.ink} d={MARK_INK_PATH} />
      <path fill={paints.dot} d={MARK_DOTS_PATH} />
    </svg>
  );
}
