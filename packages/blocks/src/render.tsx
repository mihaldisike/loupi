import type { BlockNode } from "@loom/core";
import type { ReactNode } from "react";
import { getBlock } from "./registry";
import type { BlockRenderContext } from "./types";

function BlockList({
  blocks,
  context,
  nested,
}: {
  blocks: BlockNode[];
  context: BlockRenderContext;
  nested: boolean;
}) {
  return (
    <div className={nested ? "space-y-4" : "space-y-16"}>
      {blocks.map((block) => (
        <BlockView key={block.id} block={block} context={context} />
      ))}
    </div>
  );
}

function BlockView({ block, context }: { block: BlockNode; context: BlockRenderContext }) {
  const definition = getBlock(block.type);
  if (!definition) return null;
  const slots: Record<string, ReactNode> = {};
  for (const name of Object.keys(definition.slots ?? {})) {
    slots[name] = <BlockList blocks={block.slots?.[name] ?? []} context={context} nested />;
  }
  return definition.render(block.props, slots, context);
}

export function RenderBlocks({ blocks, context }: { blocks: BlockNode[]; context: BlockRenderContext }) {
  return <BlockList blocks={blocks} context={context} nested={false} />;
}
