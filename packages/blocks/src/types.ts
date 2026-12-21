import type { JsonValue } from "@loom/core";
import type { ReactNode } from "react";

export type BlockTheme = {
  background: string;
  foreground: string;
  accent: string;
  bodyFont: string;
  headingFont: string;
};

export type PageSummary = {
  path: string;
  title: string;
};

export type JurisdictionValue = {
  code: string;
  text: string;
};

export type JurisdictionVariable = {
  key: string;
  label: string;
  values: JurisdictionValue[];
};

export type BlockRenderContext = {
  siteId: string;
  pagePath: string;
  pages: PageSummary[];
  theme: BlockTheme;
  editing: boolean;
  variables?: readonly JurisdictionVariable[];
  /** Text for the current visitor only. Other places stay on the server. */
  placeValues?: Readonly<Record<string, string>>;
};

type FieldBase = {
  label: string;
  showWhen?: (props: Record<string, JsonValue>) => boolean;
};

export type BlockField =
  | (FieldBase & { type: "text" | "textarea" | "color" })
  | (FieldBase & { type: "number"; min?: number; max?: number })
  | (FieldBase & { type: "select" | "radio"; options: { label: string; value: string }[] })
  | (FieldBase & {
      type: "array";
      arrayFields: Record<string, BlockField>;
      defaultItemProps: Record<string, JsonValue>;
      max?: number;
      summaryKey?: string;
    });

export type SlotDefinition = {
  label: string;
  showWhen?: (props: Record<string, JsonValue>) => boolean;
};

export type BlockDefinition = {
  type: string;
  label: string;
  category: "Layout" | "Content";
  fields: Record<string, BlockField>;
  slots?: Record<string, SlotDefinition>;
  defaultProps: Record<string, JsonValue>;
  render: (
    props: Record<string, JsonValue>,
    slots: Record<string, ReactNode>,
    context: BlockRenderContext,
  ) => ReactNode;
};
