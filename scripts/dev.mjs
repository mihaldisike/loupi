import { spawn } from "node:child_process";

const children = [
  {
    name: "backend",
    args: ["--filter", "@loupi/backend", "exec", "next", "dev", "--hostname", "0.0.0.0", "--port", "3100"],
    env: { LOOM_DIST_DIR: ".next-admin" },
  },
  {
    name: "loupiclub",
    args: ["--filter", "@loupi/site", "exec", "next", "dev", "--hostname", "0.0.0.0", "--port", "3000"],
    env: { LOOM_SITE: "loupiclub", LOOM_DIST_DIR: ".next-club" },
  },
  {
    name: "loupiorg",
    args: ["--filter", "@loupi/site", "exec", "next", "dev", "--hostname", "0.0.0.0", "--port", "3001"],
    env: { LOOM_SITE: "loupiorg", LOOM_DIST_DIR: ".next-loupiorg" },
  },
];

const procs = children.map((child) => {
  const proc = spawn("pnpm", child.args, {
    stdio: "inherit",
    env: { ...process.env, ...child.env },
  });
  proc.on("exit", (code, signal) => {
    if (signal) return;
    if (code && code !== 0) {
      shutdown(code);
    }
  });
  return proc;
});

function shutdown(code = 0) {
  for (const proc of procs) {
    if (!proc.killed) proc.kill("SIGTERM");
  }
  process.exit(code);
}

process.on("SIGINT", () => shutdown(0));
process.on("SIGTERM", () => shutdown(0));
