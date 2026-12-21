import type { JsonValue } from "@loom/core";
import { headingStyle, pill } from "../chrome";
import { Hint } from "../hint";
import type { BlockDefinition } from "../types";
import { asRecords, asString, recordString, safeHref, safeImageSrc } from "../value";

function lines(value: string): string[] {
  return value
    .split("\n")
    .map((line) => line.trim())
    .filter((line) => line.length > 0);
}

export const quote: BlockDefinition = {
  type: "quote",
  label: "Quote",
  category: "Content",
  fields: {
    text: { type: "textarea", label: "Quote" },
    name: { type: "text", label: "Name" },
    role: { type: "text", label: "Role" },
  },
  defaultProps: { text: "A sentence worth keeping.", name: "Name", role: "Role" },
  render(props, _slots, context) {
    const text = asString(props.text);
    if (!text) return context.editing ? <Hint>Add the quote.</Hint> : null;
    const name = asString(props.name);
    const role = asString(props.role);
    const byline = [name, role].filter((part) => part.length > 0).join(" · ");
    return (
      <blockquote className="loom-quote">
        <p style={headingStyle(context)}>{text}</p>
        {byline ? <footer>{byline}</footer> : null}
      </blockquote>
    );
  },
};

export const stats: BlockDefinition = {
  type: "stats",
  label: "Stats",
  category: "Content",
  fields: {
    items: {
      type: "array",
      label: "Figures",
      max: 4,
      summaryKey: "label",
      defaultItemProps: { value: "0", label: "Label" },
      arrayFields: {
        value: { type: "text", label: "Value" },
        label: { type: "text", label: "Label" },
      },
    },
  },
  defaultProps: { items: [] },
  render(props, _slots, context) {
    const items = asRecords(props.items);
    if (items.length === 0) return context.editing ? <Hint>Add a figure and a short label.</Hint> : null;
    return (
      <section className="loom-stats">
        {items.map((item, index) => (
          <div key={`${recordString(item, "label")}-${index}`}>
            <p>{recordString(item, "value")}</p>
            <span>{recordString(item, "label")}</span>
          </div>
        ))}
      </section>
    );
  },
};

export const storyList: BlockDefinition = {
  type: "story-list",
  label: "Story list",
  category: "Content",
  fields: {
    heading: { type: "text", label: "Heading" },
    viewAllLabel: { type: "text", label: "View-all label" },
    viewAllHref: { type: "text", label: "View-all link" },
    items: {
      type: "array",
      label: "Stories",
      max: 8,
      summaryKey: "title",
      defaultItemProps: { title: "Story", kicker: "Note", meta: "", href: "/", image: "" },
      arrayFields: {
        title: { type: "text", label: "Title" },
        kicker: { type: "text", label: "Kicker" },
        meta: { type: "text", label: "Date or detail" },
        href: { type: "text", label: "Link" },
        image: { type: "text", label: "Image URL" },
      },
    },
  },
  defaultProps: {
    heading: "Latest",
    viewAllLabel: "",
    viewAllHref: "",
    items: [],
  },
  render(props, _slots, context) {
    const heading = asString(props.heading);
    const viewAll = safeHref(asString(props.viewAllHref));
    const viewAllLabel = asString(props.viewAllLabel);
    const items = asRecords(props.items);
    return (
      <section>
        <div className="loom-section-title">
          {heading ? <h2 style={headingStyle(context)}>{heading}</h2> : <span />}
          {viewAll && viewAllLabel ? (
            <a className="loom-meta no-underline" href={viewAll}>
              {viewAllLabel}
            </a>
          ) : null}
        </div>
        {items.length === 0 ? (
          context.editing ? <Hint>Add a story. Each row is a title, a short kicker, and a link.</Hint> : null
        ) : (
          <div>
            {items.map((item, index) => {
              const title = recordString(item, "title");
              const href = safeHref(recordString(item, "href"));
              const kicker = recordString(item, "kicker");
              const meta = recordString(item, "meta");
              const image = safeImageSrc(recordString(item, "image"));
              const featured = index === 0;
              const body = featured ? (
                <>
                  {image ? <img src={image} alt="" /> : null}
                  <div className="loom-feature-copy">
                    <span className="loom-meta">{[kicker, meta].filter((part) => part.length > 0).join(" · ")}</span>
                    <strong>{title}</strong>
                  </div>
                </>
              ) : (
                <>
                  <span className="loom-meta">{kicker}</span>
                  <strong>{title}</strong>
                  <span className="loom-meta">{meta}</span>
                </>
              );
              const className = featured ? (image ? "loom-feature-row loom-feature-media" : "loom-feature-row") : "loom-row";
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
        )}
      </section>
    );
  },
};

export const plans: BlockDefinition = {
  type: "plans",
  label: "Plans",
  category: "Content",
  fields: {
    heading: { type: "text", label: "Heading" },
    plans: {
      type: "array",
      label: "Plans",
      max: 4,
      summaryKey: "name",
      defaultItemProps: { name: "Plan", price: "0", detail: "", features: "Included\nIncluded", label: "Choose", href: "/" },
      arrayFields: {
        name: { type: "text", label: "Name" },
        price: { type: "text", label: "Price" },
        detail: { type: "textarea", label: "Detail" },
        features: { type: "textarea", label: "Features, one per line" },
        label: { type: "text", label: "Button label" },
        href: { type: "text", label: "Button link" },
      },
    },
  },
  defaultProps: { heading: "Plans", plans: [] },
  render(props, _slots, context) {
    const heading = asString(props.heading);
    const tiers = asRecords(props.plans);
    return (
      <section>
        {heading ? (
          <h2 className="mb-6 text-2xl font-semibold tracking-[-0.03em]" style={headingStyle(context)}>
            {heading}
          </h2>
        ) : null}
        {tiers.length === 0 ? (
          context.editing ? <Hint>Add a plan with a price and one feature per line.</Hint> : null
        ) : (
          <div className={tiers.length === 2 ? "grid gap-4 md:grid-cols-2" : "grid gap-4 md:grid-cols-3"}>
            {tiers.map((tier, index) => {
              const href = safeHref(recordString(tier, "href"));
              const label = recordString(tier, "label");
              const features = lines(recordString(tier, "features"));
              return (
                <article key={`${recordString(tier, "name")}-${index}`} className={index === 1 ? "loom-plan loom-plan-lead" : "loom-plan"}>
                  <h3 className="loom-meta">{recordString(tier, "name")}</h3>
                  <p className="mt-3 text-5xl font-semibold tracking-[-0.05em]">{recordString(tier, "price")}</p>
                  {recordString(tier, "detail") ? <p className="mt-2 text-sm leading-6 text-[var(--muted)]">{recordString(tier, "detail")}</p> : null}
                  {features.length > 0 ? (
                    <ul className="mt-6 list-disc space-y-2 pl-4 text-sm leading-6">
                      {features.map((feature, featureIndex) => (
                        <li key={`${feature}-${featureIndex}`}>{feature}</li>
                      ))}
                    </ul>
                  ) : null}
                  {href && label ? (
                    <a className={`mt-6 ${pill}`} href={href}>
                      {label}
                    </a>
                  ) : null}
                </article>
              );
            })}
          </div>
        )}
      </section>
    );
  },
};

export const priceTabs: BlockDefinition = {
  type: "price-tabs",
  label: "Price tabs",
  category: "Content",
  fields: {
    detail: { type: "textarea", label: "Same for every amount" },
    features: { type: "textarea", label: "Included, one per line" },
    tabs: {
      type: "array",
      label: "Amounts",
      max: 4,
      summaryKey: "price",
      defaultItemProps: { label: "€5", price: "€5" },
      arrayFields: {
        label: { type: "text", label: "Tab" },
        price: { type: "text", label: "Amount" },
      },
    },
    actionLabel: { type: "text", label: "Join label" },
    actionHref: { type: "text", label: "Join link" },
    warning: { type: "textarea", label: "Warning" },
    seatNote: { type: "textarea", label: "Elite Seat note" },
    donateLabel: { type: "text", label: "Donate label" },
    donateHref: { type: "text", label: "Donate link" },
  },
  defaultProps: {
    detail: "The same membership. Pay what you are willing to pay to see the project grow.",
    features: "The same access, worldwide",
    tabs: [
      { label: "€5", price: "€5" },
      { label: "€10", price: "€10" },
    ],
    actionLabel: "Join the club",
    actionHref: "/",
    warning: "If the amount is more than 1% of your salary, do not sign up.",
    seatNote: "There are 100,000 Elite Seats at €1,000 each, with 300 bonus points per seat. You have to be a member to buy one.",
    donateLabel: "Donate",
    donateHref: "/",
  },
  render(props, _slots, context) {
    const tabs = asRecords(props.tabs).slice(0, 4);
    const detail = asString(props.detail);
    const features = lines(asString(props.features));
    const actionLabel = asString(props.actionLabel);
    const actionHref = safeHref(asString(props.actionHref));
    const warning = asString(props.warning);
    const seatNote = asString(props.seatNote);
    const donateLabel = asString(props.donateLabel);
    const donateHref = safeHref(asString(props.donateHref));
    if (tabs.length === 0) return context.editing ? <Hint>Add an amount. Each tab is the same membership.</Hint> : null;
    const group = `price-${tabs.map((tab) => recordString(tab, "price")).join("-").toLowerCase().replace(/[^a-z0-9]+/g, "")}`;
    return (
      <section className="loom-price">
        <div className="loom-price-switch" role="tablist" aria-label="Amount">
          {tabs.map((tab, index) => {
            const id = `${group}-${index}`;
            return (
              <span key={id}>
                <input id={id} data-tab={String(index)} type="radio" name={group} defaultChecked={index === 0} />
                <label htmlFor={id}>{recordString(tab, "label") || recordString(tab, "price")}</label>
              </span>
            );
          })}
        </div>
        {tabs.map((tab, index) => (
          <article key={`${group}-panel-${index}`} className="loom-price-card" data-panel={String(index)}>
            <p className="loom-price-amount" style={headingStyle(context)}>
              {recordString(tab, "price")}
            </p>
            {detail ? <p className="loom-price-detail">{detail}</p> : null}
            {features.length > 0 ? (
              <ul>
                {features.map((feature) => (
                  <li key={feature}>{feature}</li>
                ))}
              </ul>
            ) : null}
            {actionHref && actionLabel ? (
              <a className={pill} href={actionHref}>
                {actionLabel}
              </a>
            ) : null}
          </article>
        ))}
        {warning ? <p className="loom-price-warn">{warning}</p> : null}
        {seatNote ? <p className="loom-price-seats">{seatNote}</p> : null}
        {donateHref && donateLabel ? (
          <a className={`${pill} loom-pill-ghost`} href={donateHref}>
            {donateLabel}
          </a>
        ) : null}
      </section>
    );
  },
};

function groupsOf(items: Record<string, JsonValue>[]): { name: string; links: { label: string; href: string }[] }[] {
  const order: string[] = [];
  const byName = new Map<string, { label: string; href: string }[]>();
  for (const item of items) {
    const name = recordString(item, "group") || "Links";
    const label = recordString(item, "label");
    const href = safeHref(recordString(item, "href"));
    if (!label || !href) continue;
    const links = byName.get(name);
    if (links) {
      links.push({ label, href });
      continue;
    }
    byName.set(name, [{ label, href }]);
    order.push(name);
  }
  return order.map((name) => ({ name, links: byName.get(name) ?? [] }));
}

export const linkColumns: BlockDefinition = {
  type: "link-columns",
  label: "Link columns",
  category: "Content",
  fields: {
    links: {
      type: "array",
      label: "Links",
      max: 24,
      summaryKey: "label",
      defaultItemProps: { group: "Group", label: "Link", href: "/" },
      arrayFields: {
        group: { type: "text", label: "Column" },
        label: { type: "text", label: "Label" },
        href: { type: "text", label: "Link" },
      },
    },
  },
  defaultProps: { links: [] },
  render(props, _slots, context) {
    const groups = groupsOf(asRecords(props.links));
    if (groups.length === 0) return context.editing ? <Hint>Add links. The column name groups them.</Hint> : null;
    return (
      <section className="loom-links">
        {groups.map((group) => (
          <div key={group.name}>
            <h2 style={headingStyle(context)}>
              {group.name}
            </h2>
            <ul className="m-0 mt-3 list-none space-y-2 p-0">
              {group.links.map((link) => (
                <li key={`${group.name}-${link.href}-${link.label}`}>
                  <a className="text-sm text-inherit no-underline" href={link.href}>
                    {link.label}
                  </a>
                </li>
              ))}
            </ul>
          </div>
        ))}
      </section>
    );
  },
};
