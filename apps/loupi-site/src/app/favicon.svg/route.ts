import { faviconResponse } from "@loom/blocks";

/** The org tab icon is black; the club's is the logo orange. */
export function GET() {
  return faviconResponse(process.env.LOOM_SITE === "loupiorg" ? "#000000" : undefined);
}
