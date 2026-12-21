import type { JsonValue } from "@loom/core";
import type { ReactNode } from "react";
import { headingStyle, pill } from "../chrome";
import { embedSource } from "../embed";
import { Hint } from "../hint";
import { sanitizeRichText } from "../sanitize";
import type { BlockDefinition, BlockRenderContext } from "../types";
import { asRecords, asString, mailHref, recordString, safeHref, safeImageSrc } from "../value";

function textLink(href: string, label: string, className: string, style?: { color: string }): ReactNode {
  const safe = safeHref(href);
  if (!safe || label.trim() === "") return null;
  return (
    <a className={className} style={style} href={safe}>
      {label}
    </a>
  );
}

export const hero: BlockDefinition = {
  type: "hero",
  label: "Hero",
  category: "Content",
  fields: {
    eyebrow: { type: "text", label: "Eyebrow" },
    title: { type: "text", label: "Title" },
    subtitle: { type: "textarea", label: "Subtitle" },
    image: { type: "text", label: "Image URL" },
    buttons: {
      type: "array",
      label: "Buttons",
      max: 2,
      summaryKey: "label",
      defaultItemProps: { label: "Button", href: "/" },
      arrayFields: {
        label: { type: "text", label: "Label" },
        href: { type: "text", label: "Link" },
      },
    },
  },
  defaultProps: { eyebrow: "", title: "Title", subtitle: "", image: "", buttons: [] },
  render(props, _slots, context) {
    const eyebrow = asString(props.eyebrow);
    const title = asString(props.title);
    const subtitle = asString(props.subtitle);
    const image = safeImageSrc(asString(props.image));
    const buttons = asRecords(props.buttons);
    const copy = (
      <div className="loom-hero-copy">
        {eyebrow ? (
          <p className="loom-kicker">
            <span className="loom-kicker-dot" style={{ background: image ? "#d75a33" : context.theme.accent }} />
            {eyebrow}
          </p>
        ) : null}
        <h2 className="loom-display" style={headingStyle(context)}>
          {title || (context.editing ? "Hero" : "")}
        </h2>
        {subtitle ? <p className="loom-deck">{subtitle}</p> : null}
        {buttons.length > 0 ? (
          <div className="loom-actions">
            {buttons.map((button, index) => {
              const link = textLink(recordString(button, "href"), recordString(button, "label"), index === 0 ? pill : `${pill} loom-pill-ghost`);
              return link ? <span key={`${recordString(button, "href")}-${index}`}>{link}</span> : null;
            })}
          </div>
        ) : null}
      </div>
    );
    if (!image) {
      return (
        <section className="loom-hero">
          {context.editing ? <Hint>Add an image URL to fill this hero with a photograph.</Hint> : null}
          {copy}
        </section>
      );
    }
    return (
      <section className="loom-hero loom-hero-media">
        <img className="loom-hero-photo" src={image} alt="" />
        {copy}
      </section>
    );
  },
};

function pathCard(props: Record<string, JsonValue>, side: "left" | "right", context: BlockRenderContext): ReactNode {
  const title = asString(props[`${side}Title`]);
  const text = asString(props[`${side}Text`]);
  const image = safeImageSrc(asString(props[`${side}Image`]));
  const href = safeHref(asString(props[`${side}Href`]));
  const body = image ? (
    <>
      <img src={image} alt="" />
      <div className="loom-tile-copy">
        <h3 style={headingStyle(context)}>{title || (context.editing ? "Path" : "")}</h3>
        {text ? <p>{text}</p> : null}
      </div>
    </>
  ) : (
    <>
      <span className="loom-index">{side === "left" ? "01" : "02"}</span>
      <h3 className="text-3xl font-semibold" style={headingStyle(context)}>
        {title || (context.editing ? "Path" : "")}
      </h3>
      {text ? <p className="mt-3 leading-7 text-[var(--muted)]">{text}</p> : null}
    </>
  );
  const className = image ? "loom-tile" : "loom-card";
  if (!href) return <div className={className}>{body}</div>;
  return (
    <a className={className} href={href}>
      {body}
    </a>
  );
}

export const twoPathChooser: BlockDefinition = {
  type: "two-path-chooser",
  label: "Two paths",
  category: "Content",
  fields: {
    leftTitle: { type: "text", label: "Left title" },
    leftText: { type: "textarea", label: "Left text" },
    leftImage: { type: "text", label: "Left image URL" },
    leftHref: { type: "text", label: "Left link" },
    rightTitle: { type: "text", label: "Right title" },
    rightText: { type: "textarea", label: "Right text" },
    rightImage: { type: "text", label: "Right image URL" },
    rightHref: { type: "text", label: "Right link" },
  },
  defaultProps: {
    leftTitle: "First",
    leftText: "",
    leftImage: "",
    leftHref: "/",
    rightTitle: "Second",
    rightText: "",
    rightImage: "",
    rightHref: "/",
  },
  render(props, _slots, context) {
    return (
      <div className="grid gap-4 md:grid-cols-2">
        {pathCard(props, "left", context)}
        {pathCard(props, "right", context)}
      </div>
    );
  },
};

export const richText: BlockDefinition = {
  type: "rich-text",
  label: "Rich text",
  category: "Content",
  fields: {
    html: { type: "textarea", label: "HTML" },
  },
  defaultProps: { html: "<p>Write here.</p>" },
  render(props, _slots, context) {
    const html = sanitizeRichText(asString(props.html));
    if (html.trim() === "") return context.editing ? <Hint>Rich text</Hint> : null;
    return <div className="loom-rich-text" dangerouslySetInnerHTML={{ __html: html }} />;
  },
};

export const image: BlockDefinition = {
  type: "image",
  label: "Image",
  category: "Content",
  fields: {
    src: { type: "text", label: "Image URL" },
    alt: { type: "text", label: "Alt text" },
    caption: { type: "text", label: "Caption" },
  },
  defaultProps: { src: "", alt: "", caption: "" },
  render(props, _slots, context) {
    const src = safeImageSrc(asString(props.src));
    const caption = asString(props.caption);
    if (!src) return context.editing ? <Hint>Add an image URL.</Hint> : null;
    return (
      <figure className="loom-figure">
        <img src={src} alt={asString(props.alt)} />
        {caption ? <figcaption>{caption}</figcaption> : null}
      </figure>
    );
  },
};

export const imageGallery: BlockDefinition = {
  type: "image-gallery",
  label: "Gallery",
  category: "Content",
  fields: {
    images: {
      type: "array",
      label: "Images",
      summaryKey: "alt",
      defaultItemProps: { src: "", alt: "" },
      arrayFields: {
        src: { type: "text", label: "Image URL" },
        alt: { type: "text", label: "Alt text" },
      },
    },
  },
  defaultProps: { images: [] },
  render(props, _slots, context) {
    const images = asRecords(props.images).flatMap((item) => {
      const src = safeImageSrc(recordString(item, "src"));
      return src ? [{ src, alt: recordString(item, "alt") }] : [];
    });
    if (images.length === 0) return context.editing ? <Hint>Add image URLs to the gallery.</Hint> : null;
    return (
      <div className="loom-gallery">
        {images.map((item) => (
          <img key={item.src} src={item.src} alt={item.alt} />
        ))}
      </div>
    );
  },
};

export const cardGrid: BlockDefinition = {
  type: "card-grid",
  label: "Cards",
  category: "Content",
  fields: {
    cards: {
      type: "array",
      label: "Cards",
      summaryKey: "title",
      defaultItemProps: { title: "Card", text: "", href: "", image: "" },
      arrayFields: {
        title: { type: "text", label: "Title" },
        text: { type: "textarea", label: "Text" },
        href: { type: "text", label: "Link" },
        image: { type: "text", label: "Image URL" },
      },
    },
  },
  defaultProps: { cards: [] },
  render(props, _slots, context) {
    const cards = asRecords(props.cards);
    if (cards.length === 0) return context.editing ? <Hint>Add a card.</Hint> : null;
    return (
      <div className="grid gap-4 md:grid-cols-3">
        {cards.map((card, index) => {
          const title = recordString(card, "title");
          const text = recordString(card, "text");
          const href = safeHref(recordString(card, "href"));
          const image = safeImageSrc(recordString(card, "image"));
          const body = image ? (
            <>
              <img className="loom-shot" src={image} alt="" />
              <div className="loom-card-copy">
                <h3 className="text-2xl font-semibold" style={headingStyle(context)}>
                  {title}
                </h3>
                {text ? <p className="mt-2 leading-7 text-[var(--muted)]">{text}</p> : null}
              </div>
            </>
          ) : (
            <>
              <span className="loom-index">{String(index + 1).padStart(2, "0")}</span>
              <h3 className="text-2xl font-semibold" style={headingStyle(context)}>
                {title}
              </h3>
              {text ? <p className="mt-2 leading-7 text-[var(--muted)]">{text}</p> : null}
            </>
          );
          const className = image ? "loom-card loom-card-shot" : "loom-card";
          return href ? (
            <a key={`${title}-${index}`} className={className} href={href}>
              {body}
            </a>
          ) : (
            <div key={`${title}-${index}`} className={className}>
              {body}
            </div>
          );
        })}
      </div>
    );
  },
};

export const cta: BlockDefinition = {
  type: "cta",
  label: "Call to action",
  category: "Content",
  fields: {
    title: { type: "text", label: "Title" },
    text: { type: "textarea", label: "Text" },
    label: { type: "text", label: "Button label" },
    href: { type: "text", label: "Button link" },
  },
  defaultProps: { title: "Next step", text: "", label: "Continue", href: "/" },
  render(props, _slots, context) {
    const label = asString(props.label);
    const href = safeHref(asString(props.href));
    return (
      <section className="loom-cta">
        <div>
          <h2 style={headingStyle(context)}>{asString(props.title)}</h2>
          {asString(props.text) ? <p className="loom-deck">{asString(props.text)}</p> : null}
        </div>
        {label && href ? (
          <a className={pill} href={href}>
            {label}
          </a>
        ) : null}
      </section>
    );
  },
};

export const faq: BlockDefinition = {
  type: "faq",
  label: "FAQ",
  category: "Content",
  fields: {
    items: {
      type: "array",
      label: "Questions",
      summaryKey: "question",
      defaultItemProps: { question: "Question", answer: "" },
      arrayFields: {
        question: { type: "text", label: "Question" },
        answer: { type: "textarea", label: "Answer" },
      },
    },
  },
  defaultProps: { items: [] },
  render(props, _slots, context) {
    const items = asRecords(props.items).filter((item) => recordString(item, "question").trim() !== "");
    if (items.length === 0) return context.editing ? <Hint>Add a question.</Hint> : null;
    return (
      <div className="space-y-3">
        {items.map((item, index) => (
          <details key={`${recordString(item, "question")}-${index}`} className="loom-faq">
            <summary>{recordString(item, "question")}</summary>
            {recordString(item, "answer") ? <p className="mt-3 leading-7 text-[var(--muted)]">{recordString(item, "answer")}</p> : null}
          </details>
        ))}
      </div>
    );
  },
};

export const contact: BlockDefinition = {
  type: "contact",
  label: "Contact",
  category: "Content",
  fields: {
    heading: { type: "text", label: "Heading" },
    address: { type: "textarea", label: "Address" },
    email: { type: "text", label: "Email" },
    phone: { type: "text", label: "Phone" },
  },
  defaultProps: { heading: "Contact", address: "", email: "", phone: "" },
  render(props, _slots, context) {
    const email = mailHref(asString(props.email));
    const phone = asString(props.phone);
    return (
      <address className="loom-card min-h-0 not-italic">
        <h2 className="text-3xl font-semibold" style={headingStyle(context)}>
          {asString(props.heading) || (context.editing ? "Contact" : "")}
        </h2>
        {asString(props.address) ? <p className="mt-3 whitespace-pre-line opacity-80">{asString(props.address)}</p> : null}
        {email ? (
          <p className="mt-3">
            <a style={{ color: context.theme.accent }} href={email}>
              {asString(props.email).replace(/^mailto:/i, "")}
            </a>
          </p>
        ) : null}
        {phone ? <p className="mt-1">{phone}</p> : null}
      </address>
    );
  },
};

export const embed: BlockDefinition = {
  type: "embed",
  label: "Embed",
  category: "Content",
  fields: {
    url: { type: "text", label: "YouTube or Google Maps URL" },
    title: { type: "text", label: "Title" },
  },
  defaultProps: { url: "", title: "" },
  render(props, _slots, context) {
    const source = embedSource(asString(props.url));
    if (!source) {
      return context.editing ? <Hint>Paste a YouTube or Google Maps link. Other addresses are not shown.</Hint> : null;
    }
    return (
      <iframe
        className={source.kind === "video" ? "aspect-video w-full rounded-2xl" : "h-80 w-full rounded-2xl"}
        src={source.src}
        title={asString(props.title) || (source.kind === "video" ? "Video" : "Map")}
        allow="accelerometer; autoplay; clipboard-write; encrypted-media; gyroscope; picture-in-picture"
        allowFullScreen
        referrerPolicy="strict-origin-when-cross-origin"
      />
    );
  },
};
