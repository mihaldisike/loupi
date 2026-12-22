import type { BlockNode, JsonValue } from "@loom/core";
import type { CSSProperties } from "react";
import { headingStyle } from "../chrome";
import { Hint } from "../hint";
import { ProductIcon } from "../icons";
import { LifeScene } from "../life-scene";
import { TabSwitch, tabGroup } from "../tabs";
import type { BlockDefinition, BlockRenderContext } from "../types";
import { asNumber, asRecords, asString, recordString, safeColor, safeImageSrc } from "../value";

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

/**
 * Sections are filled by the site from the organisation's products:
 * `sections: [{ name, text, color, line, products: [{ name, icon }] }]` and `core` in the same shape.
 */
type SectionRecord = Record<string, JsonValue>;

function sectionStyle(section: SectionRecord): CSSProperties {
  const color = safeColor(recordString(section, "color"));
  const line = safeColor(recordString(section, "line"));
  return { ...(color ? { "--section": color } : {}), ...(line ? { "--section-line": line } : {}) } as CSSProperties;
}

function productsOf(section: SectionRecord): SectionRecord[] {
  return asRecords(section.products);
}

function injectedCore(props: Record<string, JsonValue>): SectionRecord | null {
  const core = props.core;
  return typeof core === "object" && core !== null && !Array.isArray(core) ? core : null;
}

function SectionCard({ section, context, className }: { section: SectionRecord; context: BlockRenderContext; className: string }) {
  return (
    <article className={className} style={sectionStyle(section)}>
      <h3 style={headingStyle(context)}>{recordString(section, "name")}</h3>
      {recordString(section, "text") ? <p>{recordString(section, "text")}</p> : null}
      {productsOf(section).length > 0 ? (
        <ul>
          {productsOf(section).map((product, index) => (
            <li key={`${recordString(product, "name")}-${index}`}>
              <span className="loom-product-icon">
                <ProductIcon id={recordString(product, "icon")} />
              </span>
              {recordString(product, "name")}
            </li>
          ))}
        </ul>
      ) : null}
    </article>
  );
}

function SectionCards({ sections, core, context }: { sections: SectionRecord[]; core: SectionRecord | null; context: BlockRenderContext }) {
  return (
    <div className="loom-sections">
      <div className="loom-sections-row">
        {sections.map((section, index) => (
          <SectionCard key={`${recordString(section, "name")}-${index}`} section={section} context={context} className="loom-section-card" />
        ))}
      </div>
      {core ? <SectionCard section={core} context={context} className="loom-section-card loom-section-core" /> : null}
    </div>
  );
}

const fromProducts = "Filled from the organisation's products when the page is published.";

export const sectionCards: BlockDefinition = {
  type: "section-cards",
  label: "Section cards",
  category: "Content",
  fields: {
    showCore: {
      type: "radio",
      label: "Core products",
      options: [
        { label: "Show", value: "show" },
        { label: "Hide", value: "hide" },
      ],
    },
  },
  defaultProps: { showCore: "show" },
  render(props, _slots, context) {
    const sections = asRecords(props.sections);
    if (sections.length === 0) return context.editing ? <Hint>{fromProducts}</Hint> : null;
    return <SectionCards sections={sections} core={asString(props.showCore) === "hide" ? null : injectedCore(props)} context={context} />;
  },
};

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
        { label: "Life scene (animated)", value: "scene" },
      ],
    },
    image: { type: "text", label: "Photo URL", showWhen: (props) => asString(props.tone) === "photo" },
    align: {
      type: "radio",
      label: "Content position",
      options: [
        { label: "Middle", value: "center" },
        { label: "Top", value: "top" },
      ],
    },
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
  defaultProps: { nav: "", kicker: "", title: "Slide", text: "", tone: "page", image: "", align: "center", motion: "rise" },
  render(props, slots, context) {
    const kicker = asString(props.kicker);
    const title = asString(props.title);
    const text = asString(props.text);
    const requested = asString(props.tone);
    const image = requested === "photo" ? safeImageSrc(asString(props.image)) : null;
    const tone = image ? "photo" : requested === "scene" || requested === "inverted" ? requested : "page";
    return (
      <section className="loom-slide" id={slideId(props)} data-tone={tone} data-align={asString(props.align) === "top" ? "top" : "center"} data-motion={asString(props.motion) === "none" ? "none" : "rise"} aria-label={slideLabel(props)}>
        {image ? <img className="loom-slide-photo" src={image} alt="" /> : null}
        {tone === "scene" ? <LifeScene /> : null}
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
  /** With injected `sections`, names, colours and product icons (inside the tank) come from them; `items` keep the example fill by position. */
  render(props, _slots, context) {
    const examples = asRecords(props.items);
    const sections = asRecords(props.sections);
    const filled: SectionRecord[] = sections.map((section, index) => ({
      ...section,
      text: "",
      points: examples[index]?.points ?? 0,
      goal: examples[index]?.goal ?? 100,
    }));
    const core = injectedCore(props);
    const total = (key: string) => filled.reduce((sum, item) => sum + asNumber(item[key], 0), 0);
    /** Core combines the points and goals of every section. */
    const items: SectionRecord[] =
      sections.length > 0 ? [...filled, ...(core ? [{ ...core, text: "", points: total("points"), goal: total("goal"), core: true }] : [])] : examples;
    const unit = asString(props.unit);
    if (items.length === 0) return context.editing ? <Hint>Add a section to fill.</Hint> : null;
    return (
      <div className="loom-meters">
        {items.map((item, index) => {
          const goal = Math.max(1, asNumber(item.goal, 100));
          const points = Math.min(goal, Math.max(0, asNumber(item.points, 0)));
          const fill = `${Math.round((points / goal) * 100)}%`;
          return (
            <figure
              key={`${recordString(item, "name")}-${index}`}
              className="loom-meter"
              data-core={item.core === true ? "" : undefined}
              {...reveal(index + 3, sectionStyle(item))}
            >
              <div className="loom-meter-glass" role="group" aria-label={`${points} of ${goal} ${unit}`}>
                <span className="loom-meter-fill" style={{ "--fill": fill } as CSSProperties} />
                <span className="loom-meter-goal">
                  {goal.toLocaleString("en")} {unit}
                </span>
                {productsOf(item).length > 0 ? (
                  <ul className="loom-meter-products">
                    {productsOf(item).map((product, productIndex) => (
                      <li key={`${recordString(product, "name")}-${productIndex}`} title={recordString(product, "name")}>
                        <ProductIcon id={recordString(product, "icon")} />
                        <span className="sr-only">{recordString(product, "name")}</span>
                      </li>
                    ))}
                  </ul>
                ) : null}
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
  /** The direct tab shows the injected `sections` and `core`. */
  render(props, _slots, context) {
    const labels = [asString(props.directLabel) || "Direct partners", asString(props.thirdLabel) || "Third-party partners"];
    const direct = asRecords(props.sections);
    const logos = asRecords(props.logos);
    const directText = asString(props.directText);
    const thirdText = asString(props.thirdText);
    return (
      <section className="loom-partners loom-tabbed">
        <TabSwitch group={tabGroup("partners", labels)} label="Partners" labels={labels} />
        <div data-panel="0">
          {directText ? <p className="loom-partners-text">{directText}</p> : null}
          {direct.length > 0 ? (
            <SectionCards sections={direct} core={injectedCore(props)} context={context} />
          ) : context.editing ? (
            <Hint>{fromProducts}</Hint>
          ) : null}
        </div>
        <div data-panel="1">
          {thirdText ? <p className="loom-partners-text">{thirdText}</p> : null}
          {logos.length > 0 ? (
            <ul className="loom-logos">
              {logos.map((item, index) => {
                const logo = safeImageSrc(recordString(item, "logo"));
                const name = recordString(item, "name");
                return <li key={`${name}-${index}`} title={name}>{logo ? <img src={logo} alt={name} /> : <span>{name}</span>}</li>;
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

/** Blocks the site fills with `sections` and `core` from the organisation's products. */
export const sectionBlockTypes: readonly string[] = [fillMeters.type, sectionCards.type, partners.type];
