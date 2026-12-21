export { countryFromRegion } from "@loom/blocks";

/** One URL for a matched country, or the home list when the region has no page. */
export function regionHref(country: string | null, siteQuery?: string): string {
  const params = new URLSearchParams();
  if (siteQuery) params.set("site", siteQuery);
  if (!country) params.set("all", "1");
  const query = params.toString();
  const path = country ? `/${country}` : "/";
  return query === "" ? path : `${path}?${query}`;
}
