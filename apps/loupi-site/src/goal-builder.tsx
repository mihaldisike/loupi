"use client";

import { useState, type CSSProperties, type ReactNode } from "react";

export type BuilderOption = { key: string; name: string; points: number; icon: ReactNode };
export type BuilderGroup = { key: string; name: string; text: string; options: BuilderOption[] };
export type BuilderPerk = { points: number; title: string; text: string };

function formatPoints(points: number): string {
  return `${points.toLocaleString("en")} points`;
}

/**
 * The order builder on a section page: one pick per group. The picks add up to the section's points
 * goal, and Core shows how far that goal takes the combined total toward its perks.
 */
export function GoalBuilder({
  sectionName,
  sectionStyle,
  groups,
  perks,
  joinHref,
}: {
  sectionName: string;
  sectionStyle: CSSProperties;
  groups: BuilderGroup[];
  perks: BuilderPerk[];
  joinHref: string | null;
}) {
  const [picks, setPicks] = useState<Record<string, string>>({});
  const chosen = groups.flatMap((group) => group.options.filter((option) => picks[group.key] === option.key).map((option) => ({ group, option })));
  const total = chosen.reduce((sum, { option }) => sum + option.points, 0);
  const coreTop = Math.max(1, ...perks.map((perk) => perk.points));
  return (
    <div className="loom-builder" style={sectionStyle}>
      <div className="loom-builder-picks">
        {groups.map((group) => (
          <fieldset key={group.key} className="loom-choice-group">
            <legend>
              <span className="loom-choice-title">{group.name}</span>
              <span className="loom-choice-text">{group.text}</span>
            </legend>
            <div className="loom-choices">
              {group.options.map((option) => (
                <label key={option.key} className="loom-choice">
                  <input
                    type="radio"
                    name={group.key}
                    value={option.key}
                    checked={picks[group.key] === option.key}
                    onChange={() => setPicks((current) => ({ ...current, [group.key]: option.key }))}
                  />
                  <span className="loom-choice-icon">{option.icon}</span>
                  <strong>{option.name}</strong>
                  <span className="loom-choice-points">{formatPoints(option.points)}</span>
                </label>
              ))}
            </div>
          </fieldset>
        ))}
      </div>
      <aside className="loom-goal" aria-live="polite">
        <p className="loom-goal-label">Your {sectionName} goal</p>
        <p className="loom-goal-total">{formatPoints(total)}</p>
        {chosen.length > 0 ? (
          <ul className="loom-goal-lines">
            {chosen.map(({ group, option }) => (
              <li key={group.key}>
                <span>
                  {group.name}: {option.name}
                </span>
                <span>{option.points.toLocaleString("en")}</span>
              </li>
            ))}
          </ul>
        ) : (
          <p className="loom-goal-hint">Pick one of each to set your goal.</p>
        )}
        <div className="loom-core">
          <p className="loom-goal-label">Core filler</p>
          <p className="loom-core-text">Core combines the points of Technology, Life, and Camper. This goal alone fills it this far.</p>
          <div className="loom-core-bar">
            <span style={{ width: `${Math.min(100, (total / coreTop) * 100)}%` }} />
          </div>
          <ol className="loom-core-perks">
            {perks.map((perk) => (
              <li key={perk.points} data-reached={total >= perk.points ? "" : undefined}>
                <span className="loom-core-points">{formatPoints(perk.points)}</span>
                <strong>{perk.title}</strong>
                <span>{perk.text}</span>
              </li>
            ))}
          </ol>
        </div>
        {joinHref ? (
          <a className="loom-pill" href={joinHref}>
            Join the club to start filling
          </a>
        ) : null}
      </aside>
    </div>
  );
}
