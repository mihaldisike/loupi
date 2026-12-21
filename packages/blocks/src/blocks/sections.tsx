import type { CSSProperties } from "react";
import { headingStyle, pill } from "../chrome";
import { Hint } from "../hint";
import type { BlockDefinition } from "../types";
import { asRecords, asString, recordString, safeHref, safeImageSrc } from "../value";

export const section: BlockDefinition = {
  type: "section",
  label: "Section",
  category: "Layout",
  fields: {
    eyebrow: { type: "text", label: "Eyebrow" },
    title: { type: "text", label: "Title" },
  },
  slots: {
    content: { label: "Content" },
  },
  defaultProps: { eyebrow: "", title: "" },
  render(props, slots, context) {
    const eyebrow = asString(props.eyebrow);
    const title = asString(props.title);
    return (
      <section className="loom-group">
        {eyebrow || title ? (
          <header className="loom-group-head">
            {eyebrow ? <p className="loom-meta">{eyebrow}</p> : null}
            {title ? <h2 style={headingStyle(context)}>{title}</h2> : null}
          </header>
        ) : null}
        {slots.content ?? (context.editing ? <Hint>Drop blocks into this section.</Hint> : null)}
      </section>
    );
  },
};

export const featureRow: BlockDefinition = {
  type: "feature-row",
  label: "Feature",
  category: "Content",
  fields: {
    title: { type: "text", label: "Title" },
    text: { type: "textarea", label: "Text" },
    image: { type: "text", label: "Image URL" },
    href: { type: "text", label: "Link" },
    label: { type: "text", label: "Link label" },
    side: {
      type: "select",
      label: "Image side",
      options: [
        { label: "Left", value: "left" },
        { label: "Right", value: "right" },
      ],
    },
  },
  defaultProps: { title: "Feature", text: "", image: "", href: "", label: "", side: "left" },
  render(props, _slots, context) {
    const title = asString(props.title);
    const text = asString(props.text);
    const image = safeImageSrc(asString(props.image));
    const href = safeHref(asString(props.href));
    const label = asString(props.label);
    if (!title && !text && !image) return context.editing ? <Hint>Add a title, some text, or an image.</Hint> : null;
    return (
      <article className={image || context.editing ? "loom-split" : "loom-split loom-split-text"} data-flip={asString(props.side) === "right" ? "true" : "false"}>
        {image ? <img src={image} alt="" /> : context.editing ? <Hint>Add an image URL.</Hint> : null}
        <div>
          {title ? <h2 style={headingStyle(context)}>{title}</h2> : null}
          {text ? <p>{text}</p> : null}
          {href && label ? (
            <a className={pill} href={href}>
              {label}
            </a>
          ) : null}
        </div>
      </article>
    );
  },
};

export const steps: BlockDefinition = {
  type: "steps",
  label: "Steps",
  category: "Content",
  fields: {
    heading: { type: "text", label: "Heading" },
    items: {
      type: "array",
      label: "Steps",
      max: 6,
      summaryKey: "title",
      defaultItemProps: { title: "Step", text: "" },
      arrayFields: {
        title: { type: "text", label: "Title" },
        text: { type: "textarea", label: "Text" },
      },
    },
  },
  defaultProps: { heading: "How it works", items: [] },
  render(props, _slots, context) {
    const heading = asString(props.heading);
    const items = asRecords(props.items);
    if (items.length === 0) return context.editing ? <Hint>Add a step.</Hint> : null;
    return (
      <section>
        {heading ? (
          <h2 className="loom-heading loom-heading-small" style={headingStyle(context)}>
            {heading}
          </h2>
        ) : null}
        <ol className="loom-steps">
          {items.map((item, index) => (
            <li key={`${recordString(item, "title")}-${index}`}>
              <span>{String(index + 1).padStart(2, "0")}</span>
              <div>
                <strong>{recordString(item, "title")}</strong>
                {recordString(item, "text") ? <p>{recordString(item, "text")}</p> : null}
              </div>
            </li>
          ))}
        </ol>
      </section>
    );
  },
};

export const banner: BlockDefinition = {
  type: "banner",
  label: "Banner",
  category: "Content",
  fields: {
    text: { type: "text", label: "Text" },
    label: { type: "text", label: "Link label" },
    href: { type: "text", label: "Link" },
  },
  defaultProps: { text: "A short announcement.", label: "", href: "" },
  render(props, _slots, context) {
    const text = asString(props.text);
    const href = safeHref(asString(props.href));
    const label = asString(props.label);
    if (!text) return context.editing ? <Hint>Write the announcement.</Hint> : null;
    return (
      <p className="loom-banner">
        <span>{text}</span>
        {href && label ? <a href={href}>{label}</a> : null}
      </p>
    );
  },
};

export const list: BlockDefinition = {
  type: "list",
  label: "List",
  category: "Content",
  fields: {
    style: {
      type: "select",
      label: "Style",
      options: [
        { label: "Bullets", value: "bullet" },
        { label: "Numbers", value: "number" },
      ],
    },
    items: { type: "textarea", label: "Items, one per line" },
  },
  defaultProps: { style: "bullet", items: "First\nSecond\nThird" },
  render(props, _slots, context) {
    const lines = asString(props.items)
      .split("\n")
      .map((line) => line.trim())
      .filter((line) => line.length > 0);
    if (lines.length === 0) return context.editing ? <Hint>Add one item per line.</Hint> : null;
    const numbered = asString(props.style) === "number";
    const Tag = numbered ? "ol" : "ul";
    return (
      <Tag className={numbered ? "loom-list loom-list-numbers" : "loom-list"}>
        {lines.map((line, index) => (
          <li key={`${line}-${index}`}>{line}</li>
        ))}
      </Tag>
    );
  },
};

export const testimonials: BlockDefinition = {
  type: "testimonials",
  label: "Testimonials",
  category: "Content",
  fields: {
    heading: { type: "text", label: "Heading" },
    items: {
      type: "array",
      label: "Quotes",
      max: 6,
      summaryKey: "name",
      defaultItemProps: { quote: "A short quote.", name: "Name", role: "" },
      arrayFields: {
        quote: { type: "textarea", label: "Quote" },
        name: { type: "text", label: "Name" },
        role: { type: "text", label: "Role" },
      },
    },
  },
  defaultProps: { heading: "", items: [] },
  render(props, _slots, context) {
    const heading = asString(props.heading);
    const items = asRecords(props.items);
    if (items.length === 0) return context.editing ? <Hint>Add a quote.</Hint> : null;
    return (
      <section>
        {heading ? (
          <h2 className="loom-heading loom-heading-small" style={headingStyle(context)}>
            {heading}
          </h2>
        ) : null}
        <div className="loom-testimonials">
          {items.map((item, index) => (
            <blockquote key={`${recordString(item, "name")}-${index}`}>
              <p>{recordString(item, "quote")}</p>
              <footer>
                {recordString(item, "name")}
                {recordString(item, "role") ? <span>{recordString(item, "role")}</span> : null}
              </footer>
            </blockquote>
          ))}
        </div>
      </section>
    );
  },
};

export const notice: BlockDefinition = {
  type: "notice",
  label: "Notice",
  category: "Content",
  fields: {
    title: { type: "text", label: "Title" },
    text: { type: "textarea", label: "Text" },
    tone: {
      type: "select",
      label: "Tone",
      options: [
        { label: "Note", value: "note" },
        { label: "Warning", value: "warning" },
      ],
    },
  },
  defaultProps: { title: "Note", text: "", tone: "note" },
  render(props, _slots, context) {
    const title = asString(props.title);
    const text = asString(props.text);
    if (!title && !text) return context.editing ? <Hint>Add a note.</Hint> : null;
    const warning = asString(props.tone) === "warning";
    return (
      <aside className={warning ? "loom-notice loom-notice-warning" : "loom-notice"} style={{ "--notice": warning ? "#b45309" : context.theme.accent } as CSSProperties}>
        {title ? <strong>{title}</strong> : null}
        {text ? <p>{text}</p> : null}
      </aside>
    );
  },
};
