import type { NextConfig } from "next";
import path from "node:path";

const nextConfig: NextConfig = {
  output: "standalone",
  outputFileTracingRoot: path.join(import.meta.dirname, "../.."),
  poweredByHeader: false,
  reactStrictMode: true,
  devIndicators: false,
  agentRules: false,
  transpilePackages: ["@loom/blocks", "@loom/core", "@loupi/shared"],
  distDir: process.env.LOOM_DIST_DIR ?? ".next",
  allowedDevOrigins: ["127.0.0.1", "localhost", "loupi.local", "loupiorg.local"],
};

export default nextConfig;
