import type { ReactElement, ReactNode } from "react";

export type PuckItem = {
  type: string;
  props: Record<string, unknown>;
};

export type PuckData = {
  root?: { props?: Record<string, unknown> };
  content: PuckItem[];
  zones?: Record<string, PuckItem[]>;
};

export type PuckConfig = {
  categories?: Record<string, { title?: string; components?: string[]; defaultExpanded?: boolean }>;
  components: Record<
    string,
    {
      label?: string;
      fields?: Record<string, object>;
      defaultProps?: Record<string, unknown>;
      resolveFields?: (data: { props?: Record<string, unknown> }, params: object) => Record<string, object>;
      render: (props: Record<string, unknown>) => ReactNode;
    }
  >;
};

export function Puck(props: {
  config: PuckConfig;
  data: PuckData;
  onPublish?: (data: PuckData) => void;
  onChange?: (data: PuckData) => void;
  iframe?: { enabled?: boolean };
  headerTitle?: string;
  headerPath?: string;
  height?: number | string;
  overrides?: {
    headerActions?: (props: { children?: ReactNode }) => ReactElement;
    preview?: (props: { children?: ReactNode }) => ReactElement;
  };
}): ReactElement;
