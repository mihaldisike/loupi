import type { BlockNode, JsonValue } from "@loom/core";
import type { CSSProperties } from "react";
import { headingStyle } from "../chrome";
import { Hint } from "../hint";
import { TabSwitch, tabGroup } from "../tabs";
import type { BlockDefinition } from "../types";
import { asNumber, asRecords, asString, recordString, safeImageSrc } from "../value";

/**
 * A page whose top-level blocks are all slides renders as a one-page slider.
 * Items marked `data-reveal` (with `--i` for their order) animate in when their slide is active.
 */
export type SlideLink = { id: string; label: string };

function slug(text: string): string {
  return text.toLowerCase().replace(/[^a-z0-9]+/g, "-").replace(/^-|-$/g, "");
}

function slideLabel(props: Record<string, JsonValue>): string {
  return asString(props.nav) || asString(props.title);
}

function slideId(props: Record<string, JsonValue>): string {
  return slug(slideLabel(props)) || "slide";
}

/** The slides of a slider page, in order, or an empty list when the page is not a slider. */
export function slideLinks(blocks: readonly BlockNode[]): SlideLink[] {
  if (blocks.length === 0 || blocks.some((block) => block.type !== "slide")) return [];
  return blocks.map((block) => ({ id: slideId(block.props), label: slideLabel(block.props) }));
}

function reveal(index: number, style: CSSProperties = {}): { "data-reveal": true; style: CSSProperties } {
  return { "data-reveal": true, style: { ...style, "--i": index } as CSSProperties };
}

export const slide: BlockDefinition = {
  type: "slide",
  label: "Slide",
  category: "Layout",
  fields: {
    nav: { type: "text", label: "Menu label" },
    kicker: { type: "text", label: "Kicker" },
    title: { type: "text", label: "Title" },
    text: { type: "textarea", label: "Text" },
    tone: {
      type: "select",
      label: "Tone",
      options: [
        { label: "Page", value: "page" },
        { label: "Inverted", value: "inverted" },
        { label: "Photo", value: "photo" },
      ],
    },
    image: { type: "text", label: "Photo URL", showWhen: (props) => asString(props.tone) === "photo" },
    motion: {
      type: "radio",
      label: "Animation",
      options: [
        { label: "Rise in", value: "rise" },
        { label: "None", value: "none" },
      ],
    },
  },
  slots: {
    content: { label: "Slide content" },
  },
  defaultProps: { nav: "", kicker: "", title: "Slide", text: "", tone: "page", image: "", motion: "rise" },
  render(props, slots, context) {
    const kicker = asString(props.kicker);
    const title = asString(props.title);
    const text = asString(props.text);
    const image = asString(props.tone) === "photo" ? safeImageSrc(asString(props.image)) : null;
    const tone = image ? "photo" : asString(props.tone) === "inverted" ? "inverted" : "page";
    return (
      <section className="loom-slide" id={slideId(props)} data-tone={tone} data-motion={asString(props.motion) === "none" ? "none" : "rise"} aria-label={slideLabel(props)}>
        {image ? <img className="loom-slide-photo" src={image} alt="" /> : null}
        <div className="loom-slide-inner">
          {kicker || title || text ? (
            <header className="loom-slide-head">
              {kicker ? (
                <p className="loom-kicker" {...reveal(0)}>
                  <span className="loom-kicker-dot" style={{ background: context.theme.accent }} />
                  {kicker}
                </p>
              ) : null}
              {title ? (
                <h2 className="loom-slide-title" {...reveal(1, headingStyle(context))}>
                  {title}
                </h2>
              ) : null}
              {text ? (
                <p className="loom-slide-text" {...reveal(2)}>
                  {text}
                </p>
              ) : null}
            </header>
          ) : null}
          <div className="loom-slide-body">
            {slots.content ?? (context.editing ? <Hint>Drop blocks into this slide.</Hint> : null)}
          </div>
        </div>
      </section>
    );
  },
};

export const reasons: BlockDefinition = {
  type: "reasons",
  label: "Reasons",
  category: "Content",
  fields: {
    items: {
      type: "array",
      label: "Reasons",
      max: 6,
      summaryKey: "title",
      defaultItemProps: { title: "Reason", text: "" },
      arrayFields: {
        title: { type: "text", label: "Title" },
        text: { type: "textarea", label: "Text" },
      },
    },
  },
  defaultProps: { items: [] },
  render(props, _slots, context) {
    const items = asRecords(props.items);
    if (items.length === 0) return context.editing ? <Hint>Add a reason to join.</Hint> : null;
    return (
      <ul className="loom-reasons">
        {items.map((item, index) => (
          <li key={`${recordString(item, "title")}-${index}`} {...reveal(index + 3)}>
            <span className="loom-reasons-mark" aria-hidden="true">
              {String(index + 1).padStart(2, "0")}
            </span>
            <h3 style={headingStyle(context)}>{recordString(item, "title")}</h3>
            {recordString(item, "text") ? <p>{recordString(item, "text")}</p> : null}
          </li>
        ))}
      </ul>
    );
  },
};

export const fillMeters: BlockDefinition = {
  type: "fill-meters",
  label: "Fill meters",
  category: "Content",
  fields: {
    unit: { type: "text", label: "Unit" },
    items: {
      type: "array",
      label: "Sections",
      max: 4,
      summaryKey: "name",
      defaultItemProps: { name: "Section", text: "", points: 0, goal: 100 },
      arrayFields: {
        name: { type: "text", label: "Name" },
        text: { type: "textarea", label: "Text" },
        points: { type: "number", label: "Points filled (example)", min: 0 },
        goal: { type: "number", label: "Goal", min: 1 },
      },
    },
  },
  defaultProps: { unit: "points", items: [] },
  render(props, _slots, context) {
    const items = asRecords(props.items);
    const unit = asString(props.unit);
    if (items.length === 0) return context.editing ? <Hint>Add a section to fill.</Hint> : null;
    return (
      <div className="loom-meters">
        {items.map((item, index) => {
          const goal = Math.max(1, asNumber(item.goal, 100));
          const points = Math.min(goal, Math.max(0, asNumber(item.points, 0)));
          const fill = `${Math.round((points / goal) * 100)}%`;
          return (
            <figure key={`${recordString(item, "name")}-${index}`} className="loom-meter" {...reveal(index + 3)}>
              <div className="loom-meter-glass" role="img" aria-label={`${points} of ${goal} ${unit}`}>
                <span className="loom-meter-fill" style={{ "--fill": fill } as CSSProperties} />
                <span className="loom-meter-goal">
                  {goal.toLocaleString("en")} {unit}
                </span>
              </div>
              <figcaption>
                <strong style={headingStyle(context)}>{recordString(item, "name")}</strong>
                {recordString(item, "text") ? <span>{recordString(item, "text")}</span> : null}
              </figcaption>
            </figure>
          );
        })}
      </div>
    );
  },
};

export const perkLadder: BlockDefinition = {
  type: "perk-ladder",
  label: "Perk ladder",
  category: "Content",
  fields: {
    items: {
      type: "array",
      label: "Goals",
      max: 6,
      summaryKey: "title",
      defaultItemProps: { points: "100 points", title: "Perk", text: "" },
      arrayFields: {
        points: { type: "text", label: "Goal" },
        title: { type: "text", label: "Perk" },
        text: { type: "textarea", label: "Text" },
      },
    },
  },
  defaultProps: { items: [] },
  render(props, _slots, context) {
    const items = asRecords(props.items);
    if (items.length === 0) return context.editing ? <Hint>Add a goal and its perk.</Hint> : null;
    return (
      <ol className="loom-ladder">
        {items.map((item, index) => (
          <li key={`${recordString(item, "points")}-${index}`} {...reveal(index + 3)}>
            <span className="loom-ladder-goal">{recordString(item, "points")}</span>
            <h3 style={headingStyle(context)}>{recordString(item, "title")}</h3>
            {recordString(item, "text") ? <p>{recordString(item, "text")}</p> : null}
          </li>
        ))}
      </ol>
    );
  },
};

export const partners: BlockDefinition = {
  type: "partners",
  label: "Partners",
  category: "Content",
  fields: {
    directLabel: { type: "text", label: "Direct tab" },
    directText: { type: "textarea", label: "Direct intro" },
    thirdLabel: { type: "text", label: "Third-party tab" },
    thirdText: { type: "textarea", label: "Third-party intro" },
    logos: {
      type: "array",
      label: "Third-party logos",
      summaryKey: "name",
      defaultItemProps: { name: "Partner", logo: "" },
      arrayFields: {
        name: { type: "text", label: "Name" },
        logo: { type: "text", label: "Logo URL" },
      },
    },
    emptyText: { type: "text", label: "When there are no logos yet" },
  },
  defaultProps: {
    directLabel: "Direct partners",
    directText: "",
    thirdLabel: "Third-party partners",
    thirdText: "",
    logos: [],
    emptyText: "Logos appear here as partners join.",
  },
  /** `direct` is filled by the site from the organisation's projects: [{ name, products: [{ name, image }] }]. */
  render(props, _slots, context) {
    const labels = [asString(props.directLabel) || "Direct partners", asString(props.thirdLabel) || "Third-party partners"];
    const direct = asRecords(props.direct);
    const logos = asRecords(props.logos);
    const directText = asString(props.directText);
    const thirdText = asString(props.thirdText);
    return (
      <section className="loom-partners loom-tabbed">
        <TabSwitch group={tabGroup("partners", labels)} label="Partners" labels={labels} />
        <div data-panel="0">
          {directText ? <p className="loom-partners-text">{directText}</p> : null}
          {direct.length > 0 ? (
            <div className="loom-partners-direct">
              {direct.map((project, index) => (
                <article key={`${recordString(project, "name")}-${index}`}>
                  <h3 style={headingStyle(context)}>{recordString(project, "name")}</h3>
                  <ul>
                    {asRecords(project.products).map((product, productIndex) => {
                      const image = safeImageSrc(recordString(product, "image"));
                      return (
                        <li key={`${recordString(product, "name")}-${productIndex}`}>
                          {image ? <img src={image} alt="" /> : <span className="loom-partners-blank" />}
                          {recordString(product, "name")}
                        </li>
                      );
                    })}
                  </ul>
                </article>
              ))}
            </div>
          ) : context.editing ? (
            <Hint>Direct partners come from the organisation's projects when the page is published.</Hint>
          ) : null}
        </div>
        <div data-panel="1">
          {thirdText ? <p className="loom-partners-text">{thirdText}</p> : null}
          {logos.length > 0 ? (
            <ul className="loom-logos">
              {logos.map((item, index) => {
                const logo = safeImageSrc(recordString(item, "logo"));
                const name = recordString(item, "name");
                return <li key={`${name}-${index}`}>{logo ? <img src={logo} alt={name} /> : <span>{name}</span>}</li>;
              })}
            </ul>
          ) : (
            <p className="loom-partners-empty">{asString(props.emptyText)}</p>
          )}
        </div>
      </section>
    );
  },
};
