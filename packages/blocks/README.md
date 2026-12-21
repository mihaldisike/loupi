# @loom/blocks

Layout and content blocks. The public site and the editor preview both call `RenderBlocks`, so a block looks the same in both places.

This package does not import the editor or Puck. Country and project lists read the published page list they are given. They do not open a content store.
