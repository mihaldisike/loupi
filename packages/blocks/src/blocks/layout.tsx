import { Hint } from "../hint";
import type { BlockDefinition } from "../types";
import { asNumber } from "../value";

const SLOT_NAMES = ["column1", "column2", "column3", "column4"] as const;

export const columns: BlockDefinition = {
  type: "columns",
  label: "Columns",
  category: "Layout",
  fields: {
    columns: { type: "number", label: "Columns", min: 2, max: 4 },
  },
  slots: {
    column1: { label: "Column 1" },
    column2: { label: "Column 2", showWhen: (props) => asNumber(props.columns, 2) >= 2 },
    column3: { label: "Column 3", showWhen: (props) => asNumber(props.columns, 2) >= 3 },
    column4: { label: "Column 4", showWhen: (props) => asNumber(props.columns, 2) >= 4 },
  },
  defaultProps: { columns: 2 },
  render(props, slots, context) {
    const count = Math.min(4, Math.max(2, Math.round(asNumber(props.columns, 2))));
    return (
      <div className="loom-columns" data-count={count}>
        {SLOT_NAMES.slice(0, count).map((name) => (
          <div key={name} className="min-w-0">
            {slots[name] ?? (context.editing ? <Hint>{`Drop blocks in ${name}`}</Hint> : null)}
          </div>
        ))}
      </div>
    );
  },
};

export const spacer: BlockDefinition = {
  type: "spacer",
  label: "Spacer",
  category: "Layout",
  fields: {
    height: { type: "number", label: "Height", min: 0, max: 480 },
  },
  defaultProps: { height: 32 },
  render(props) {
    const height = Math.min(480, Math.max(0, asNumber(props.height, 32)));
    return <div aria-hidden="true" style={{ height }} />;
  },
};

export const divider: BlockDefinition = {
  type: "divider",
  label: "Divider",
  category: "Layout",
  fields: {},
  defaultProps: {},
  render() {
    return <hr className="border-0 border-t" style={{ borderColor: "color-mix(in srgb, currentColor 18%, transparent)" }} />;
  },
};
