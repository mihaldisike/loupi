import { blocks, type BlockDefinition, type BlockField, type BlockRenderContext } from "@loom/blocks";
import type { JsonValue } from "@loom/core";
import { createElement, type ReactNode } from "react";
import type { PuckConfig } from "../vendor/puck/bundle/index.js";
import { jsonProps } from "./convert";

function bounds(field: { min?: number; max?: number }): { min?: number; max?: number } {
  const result: { min?: number; max?: number } = {};
  if (typeof field.min === "number") result.min = field.min;
  if (typeof field.max === "number") result.max = field.max;
  return result;
}

function colorField(label: string): object {
  return {
    type: "custom",
    label,
    render: ({
      value,
      onChange,
      readOnly,
    }: {
      value?: string;
      onChange: (value: string) => void;
      readOnly?: boolean;
    }) => {
      const current = typeof value === "string" ? value : "";
      const picker = /^#[0-9a-fA-F]{6}$/.test(current) ? current : "#d75a33";
      return createElement(
        "span",
        { style: { display: "flex", alignItems: "center", gap: "0.5rem" } },
        createElement("input", {
          type: "color",
          value: picker,
          disabled: readOnly,
          "aria-label": label,
          onChange: (event: { target: { value: string } }) => onChange(event.target.value),
        }),
        createElement("input", {
          type: "text",
          value: current,
          placeholder: "Default",
          disabled: readOnly,
          onChange: (event: { target: { value: string } }) => onChange(event.target.value),
        }),
      );
    },
  };
}

function toPuckField(field: BlockField): object {
  if (field.type === "color") return colorField(field.label);
  if (field.type === "number") {
    return { type: field.type, label: field.label, ...bounds(field) };
  }
  if (field.type === "select" || field.type === "radio") {
    return { type: field.type, label: field.label, options: field.options };
  }
  if (field.type === "array") {
    const arrayFields: Record<string, object> = {};
    for (const [key, child] of Object.entries(field.arrayFields)) arrayFields[key] = toPuckField(child);
    return {
      type: "array",
      label: field.label,
      arrayFields,
      defaultItemProps: field.defaultItemProps,
      ...(typeof field.max === "number" ? { max: field.max } : {}),
      getItemSummary: (item: Record<string, unknown>) => {
        const value = field.summaryKey ? item[field.summaryKey] : undefined;
        return typeof value === "string" && value.length > 0 ? value : field.label;
      },
    };
  }
  return { type: field.type, label: field.label };
}

function visible(showWhen: ((props: Record<string, JsonValue>) => boolean) | undefined, props: Record<string, JsonValue> | null): boolean {
  if (!showWhen || !props) return true;
  return showWhen(props);
}

function fieldsFor(definition: BlockDefinition, props: Record<string, JsonValue> | null): Record<string, object> {
  const fields: Record<string, object> = {};
  for (const [key, field] of Object.entries(definition.fields)) {
    if (!visible(field.showWhen, props)) continue;
    fields[key] = toPuckField(field);
  }
  for (const [key, slot] of Object.entries(definition.slots ?? {})) {
    if (!visible(slot.showWhen, props)) continue;
    fields[key] = { type: "slot", label: slot.label };
  }
  return fields;
}

function componentConfig(definition: BlockDefinition, context: BlockRenderContext): PuckConfig["components"][string] {
  const defaultProps: Record<string, unknown> = { ...definition.defaultProps };
  for (const name of Object.keys(definition.slots ?? {})) defaultProps[name] = [];
  return {
    label: definition.label,
    fields: fieldsFor(definition, null),
    defaultProps,
    resolveFields: (data) => fieldsFor(definition, jsonProps(data.props ?? {})),
    render: (props) => {
      const values = jsonProps(props);
      const slots: Record<string, ReactNode> = {};
      for (const name of Object.keys(definition.slots ?? {})) {
        delete values[name];
        const slot = props[name];
        slots[name] = typeof slot === "function" ? createElement(slot as () => ReactNode) : null;
      }
      return definition.render(values, slots, context);
    },
  };
}

export function buildPuckConfig(context: BlockRenderContext): PuckConfig {
  const components: PuckConfig["components"] = {};
  for (const definition of blocks) components[definition.type] = componentConfig(definition, context);
  return {
    categories: {
      layout: {
        title: "Layout",
        defaultExpanded: true,
        components: blocks.filter((block) => block.category === "Layout").map((block) => block.type),
      },
      content: {
        title: "Content",
        defaultExpanded: true,
        components: blocks.filter((block) => block.category === "Content").map((block) => block.type),
      },
    },
    components,
  };
}
