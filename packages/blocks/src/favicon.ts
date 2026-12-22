import { LAMBDA_PATH, LAMBDA_VIEWBOX } from "./mark-path";

export const LOGO_ORANGE = "#d75a33";

/** The Loupi favicon in one colour. Every app serves this so the tab icon is the same everywhere. */
export function faviconSvg(fill: string = LOGO_ORANGE): string {
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="${LAMBDA_VIEWBOX}"><path fill="${fill}" d="${LAMBDA_PATH}"/></svg>`;
}

/** A route response for the favicon, cached for a day. */
export function faviconResponse(fill?: string): Response {
  return new Response(faviconSvg(fill), {
    headers: { "Content-Type": "image/svg+xml", "Cache-Control": "public, max-age=86400" },
  });
}

/** Layout metadata pointing the tab icon at the favicon.svg route each app serves. */
export const faviconIcons = { icon: { url: "/favicon.svg", type: "image/svg+xml" } };
