/** The capital lambda from the Loupi wordmark (MARK_INK in mark-data.ts), cropped to a square. */
const LAMBDA_PATH =
  "M57 10h2v1h-2zM51 11h9v1h-9zM47 12h13v1h-13zM46 13h14v2h-14zM45 15h15v1h-15zM45 16h16v1h-16zM44 17h17v3h-17zM43 20h18v2h-18zM42 22h19v1h-19zM42 23h20v1h-20zM41 24h8v2h-8zM50 24h12v3h-12zM40 26h8v2h-8zM39 28h8v2h-8zM51 27h11v4h-11zM38 30h9v1h-9zM38 31h8v1h-8zM37 32h9v1h-9zM51 31h12v3h-12zM37 33h8v1h-8zM36 34h9v1h-9zM36 35h8v1h-8zM52 34h11v3h-11zM35 36h9v1h-9zM35 37h8v1h-8zM34 38h9v1h-9zM34 39h8v1h-8zM52 37h12v4h-12zM33 40h9v2h-9zM53 41h11v3h-11zM32 42h9v2h-9zM31 44h9v2h-9zM53 44h12v3h-12zM30 46h9v2h-9zM30 48h8v1h-8zM54 47h11v3h-11zM29 49h9v2h-9zM28 51h9v2h-9zM54 50h12v4h-12zM27 53h9v2h-9zM55 54h11v2h-11zM26 55h9v2h-9zM25 57h9v2h-9zM55 56h12v5h-12zM24 59h9v2h-9zM23 61h10v1h-10zM56 61h11v1h-11zM23 62h9v1h-9zM22 63h10v1h-10zM22 64h9v1h-9zM21 65h10v1h-10zM56 62h12v5h-12zM21 66h9v1h-9zM56 67h13v1h-13zM20 67h10v1h-10zM20 68h9v1h-9zM57 68h12v3h-12zM19 69h10v2h-10zM18 71h10v1h-10zM57 71h13v2h-13zM17 72h11v1h-11zM16 73h13v1h-13zM56 73h15v1h-15zM55 74h18v1h-18zM15 74h14v1h-14zM51 75h26v1h-26zM12 75h27v2h-27zM47 76h30v3h-30zM11 77h28v2h-28zM11 79h27v1h-27zM47 79h29v2h-29zM10 80h28v1h-28zM46 81h30v1h-30zM23 81h15v1h-15zM11 81h11v1h-11z";

export const LOGO_ORANGE = "#d75a33";

/** The Loupi favicon in one colour. Every app serves this so the tab icon is the same everywhere. */
export function faviconSvg(fill: string = LOGO_ORANGE): string {
  return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="5.5 8 76 76" shape-rendering="crispEdges"><path fill="${fill}" d="${LAMBDA_PATH}"/></svg>`;
}

/** A route response for the favicon, cached for a day. */
export function faviconResponse(fill?: string): Response {
  return new Response(faviconSvg(fill), {
    headers: { "Content-Type": "image/svg+xml", "Cache-Control": "public, max-age=86400" },
  });
}

/** Layout metadata pointing the tab icon at the favicon.svg route each app serves. */
export const faviconIcons = { icon: { url: "/favicon.svg", type: "image/svg+xml" } };
