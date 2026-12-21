export type EmbedSource = {
  src: string;
  kind: "video" | "map";
};

const VIDEO_ID = /^[A-Za-z0-9_-]{6,}$/;

function video(id: string | undefined): EmbedSource | null {
  if (!id || !VIDEO_ID.test(id)) return null;
  return { src: `https://www.youtube-nocookie.com/embed/${id}`, kind: "video" };
}

/** YouTube and Google Maps only. The returned src is always https. */
export function embedSource(raw: string): EmbedSource | null {
  let url: URL;
  try {
    url = new URL(raw.trim());
  } catch {
    return null;
  }
  if (url.protocol !== "https:") return null;
  const host = url.hostname.toLowerCase().replace(/^www\./, "");
  if (host === "youtu.be") {
    return video(url.pathname.split("/").filter(Boolean)[0]);
  }
  if (host === "youtube.com" || host === "youtube-nocookie.com") {
    const parts = url.pathname.split("/").filter(Boolean);
    const fromPath = parts[0] === "embed" || parts[0] === "shorts" ? parts[1] : undefined;
    return video(fromPath ?? url.searchParams.get("v") ?? undefined);
  }
  if ((host === "google.com" || host === "maps.google.com") && (url.pathname === "/maps" || url.pathname.startsWith("/maps/"))) {
    return { src: url.toString(), kind: "map" };
  }
  return null;
}
