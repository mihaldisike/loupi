import { createHash } from "node:crypto";
import { spawnSync } from "node:child_process";
import { cp, mkdir, readdir, readFile, rm, writeFile } from "node:fs/promises";
import { existsSync } from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const here = path.dirname(fileURLToPath(import.meta.url));
const vendor = path.resolve(here, "../vendor/puck");
const bundleDir = path.join(vendor, "bundle");
const stampPath = path.join(bundleDir, ".stamp");
const work = "/tmp/loom-puck-build";
const store = "/tmp/loom-puck-store";

const lock = await readFile(path.join(vendor, "vendor.lock.json"), "utf8");
const patchNames = (await readdir(path.join(vendor, "patches")))
  .filter((name) => name.endsWith(".patch"))
  .sort();
const hash = createHash("sha256");
hash.update(lock);
for (const name of patchNames) {
  hash.update(await readFile(path.join(vendor, "patches", name)));
}
const stamp = hash.digest("hex");

if (
  existsSync(stampPath) &&
  existsSync(path.join(bundleDir, "index.js")) &&
  existsSync(path.join(bundleDir, "puck.css")) &&
  (await readFile(stampPath, "utf8")) === stamp
) {
  console.log("puck bundle is current");
  process.exit(0);
}

if (!existsSync(path.join(vendor, "upstream/packages/core/package.json"))) {
  console.error("Missing unmodified Puck source in packages/editor/vendor/puck/upstream");
  process.exit(1);
}

await rm(work, { recursive: true, force: true });
await cp(path.join(vendor, "upstream"), work, { recursive: true });

for (const name of patchNames) {
  const result = spawnSync(
    "patch",
    ["-p1", "--forward", "--batch", "--input", path.join(vendor, "patches", name)],
    { cwd: work, stdio: "inherit" },
  );
  if (result.status !== 0) process.exit(result.status ?? 1);
}

const pnpm = process.env.PNPM ?? "pnpm";
const env = {
  ...process.env,
  npm_config_engine_strict: "false",
  npm_config_package_manager_strict: "false",
  PUPPETEER_SKIP_DOWNLOAD: "true",
};
function run(args) {
  const result = spawnSync(pnpm, args, { cwd: work, stdio: "inherit", env });
  if (result.status !== 0) process.exit(result.status ?? 1);
}

// Install the whole upstream workspace. `classnames` is imported by core but
// declared on the demo app, and the upstream build relies on that hoist.
run(["install", "--frozen-lockfile", "--store-dir", store]);
if (!existsSync(path.join(work, "packages/core/dist/index.mjs"))) {
  run(["--filter", "@puckeditor/core", "run", "build"]);
}

await mkdir(bundleDir, { recursive: true });
const entry = path.join(work, "packages/core/dist/index.mjs");
const css = path.join(work, "packages/core/dist/index.css");
if (!existsSync(entry) || !existsSync(css)) {
  console.error("Puck build did not write dist/index.mjs and dist/index.css");
  process.exit(1);
}

run([
  "--filter",
  "@puckeditor/core",
  "exec",
  "esbuild",
  entry,
  "--bundle",
  "--format=esm",
  "--platform=browser",
  "--target=es2022",
  "--external:react",
  "--external:react-dom",
  "--external:react/jsx-runtime",
  "--external:react/jsx-dev-runtime",
  "--loader:.css=empty",
  `--outfile=${path.join(bundleDir, "index.js")}`,
]);
await cp(css, path.join(bundleDir, "puck.css"));
await writeFile(stampPath, stamp);
console.log("puck bundle written");
