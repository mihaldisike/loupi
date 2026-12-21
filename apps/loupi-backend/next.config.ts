import type { NextConfig } from "next";
import path from "node:path";

const nextConfig: NextConfig = {
  output: "standalone",
  outputFileTracingRoot: path.join(import.meta.dirname, "../.."),
  poweredByHeader: false,
  reactStrictMode: true,
  devIndicators: false,
  agentRules: false,
  transpilePackages: ["@loom/blocks", "@loom/core", "@loom/editor", "@loupi/shared"],
  distDir: process.env.LOOM_DIST_DIR ?? ".next",
  allowedDevOrigins: ["127.0.0.1", "localhost", "loupibuilder.local"],
};

export default nextConfig;
