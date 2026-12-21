import { headingStyle, pill } from "../chrome";
import { Hint } from "../hint";
import type { BlockDefinition } from "../types";
import { asRecords, asString, recordString, safeHref } from "../value";

export const heading: BlockDefinition = {
  type: "heading",
  label: "Heading",
  category: "Content",
  fields: {
    text: { type: "text", label: "Text" },
    level: {
      type: "select",
      label: "Size",
      options: [
        { label: "Large", value: "h2" },
        { label: "Medium", value: "h3" },
      ],
    },
  },
  defaultProps: { text: "Heading", level: "h2" },
  render(props, _slots, context) {
    const text = asString(props.text);
    if (!text) return context.editing ? <Hint>Add the heading.</Hint> : null;
    const Tag = asString(props.level) === "h3" ? "h3" : "h2";
    return (
      <Tag className={Tag === "h2" ? "loom-heading" : "loom-heading loom-heading-small"} style={headingStyle(context)}>
        {text}
      </Tag>
    );
  },
};

export const buttons: BlockDefinition = {
  type: "buttons",
  label: "Buttons",
  category: "Content",
  fields: {
    buttons: {
      type: "array",
      label: "Buttons",
      max: 3,
      summaryKey: "label",
      defaultItemProps: { label: "Continue", href: "/" },
      arrayFields: {
        label: { type: "text", label: "Label" },
        href: { type: "text", label: "Link" },
      },
    },
  },
  defaultProps: { buttons: [] },
  render(props, _slots, context) {
    const items = asRecords(props.buttons);
    if (items.length === 0) return context.editing ? <Hint>Add a button.</Hint> : null;
    return (
      <div className="loom-actions">
        {items.map((item, index) => {
          const href = safeHref(recordString(item, "href"));
          const label = recordString(item, "label");
          if (!href || !label) return null;
          return (
            <a key={`${label}-${index}`} className={index === 0 ? pill : `${pill} loom-pill-ghost`} href={href}>
              {label}
            </a>
          );
        })}
      </div>
    );
  },
};

function cells(line: string): string[] {
  return line.split("|").map((cell) => cell.trim());
}

export const table: BlockDefinition = {
  type: "table",
  label: "Table",
  category: "Content",
  fields: {
    text: { type: "textarea", label: "Table. First line is the header. Separate cells with |" },
  },
  defaultProps: { text: "Name | Detail\nOne | A short note" },
  render(props, _slots, context) {
    const lines = asString(props.text)
      .split("\n")
      .map((line) => line.trim())
      .filter((line) => line.length > 0);
    if (lines.length === 0) return context.editing ? <Hint>Add a header line, then one line per row.</Hint> : null;
    const [header, ...rows] = lines;
    const heads = cells(header ?? "");
    return (
      <div className="loom-table-wrap">
        <table className="loom-table">
          <thead>
            <tr>
              {heads.map((cell, index) => (
                <th key={`${cell}-${index}`}>{cell}</th>
              ))}
            </tr>
          </thead>
          <tbody>
            {rows.map((row, rowIndex) => (
              <tr key={`${row}-${rowIndex}`}>
                {cells(row).map((cell, index) => (
                  <td key={`${cell}-${index}`}>{cell}</td>
                ))}
              </tr>
            ))}
          </tbody>
        </table>
      </div>
    );
  },
};

export const variable: BlockDefinition = {
  type: "variable",
  label: "Variable",
  category: "Content",
  fields: {
    key: { type: "text", label: "Variable key" },
    fallback: { type: "textarea", label: "Shown when this place has no value" },
  },
  defaultProps: { key: "", fallback: "" },
  render(props, _slots, context) {
    const key = asString(props.key).trim();
    const fallback = asString(props.fallback);
    const found = (context.variables ?? []).find((item) => item.key === key);
    const first = found?.values.find((item) => item.text.trim().length > 0)?.text ?? "";
    if (!key) return context.editing ? <Hint>Choose a variable key from Variables in the sidebar.</Hint> : null;
    if (context.editing) {
      return (
        <p className="loom-variable">
          <strong>{found?.label || key}</strong>
          <span>{fallback || first || "No value yet"}</span>
          {found ? <span className="loom-meta">{found.values.length} places</span> : <span className="loom-meta">This key is not in Variables yet.</span>}
        </p>
      );
    }
    const text = context.placeValues?.[key] || fallback;
    if (!text) return null;
    return <p className="loom-variable">{text}</p>;
  },
};
