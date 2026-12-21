import type { SiteConfig } from "@loom/core";

const alegreya = "var(--font-sans), ui-serif, Georgia, serif";

export const sites: readonly SiteConfig[] = [
  {
    id: "loupiclub",
    hostnames: ["loupi.local"],
    defaultLanguage: "en",
    theme: {
      colors: {
        background: "#ffffff",
        foreground: "#0d0d0d",
        accent: "#d75a33",
      },
      logo: "",
      fonts: {
        body: alegreya,
        heading: alegreya,
      },
    },
  },
  {
    id: "loupiorg",
    hostnames: ["loupiorg.local"],
    defaultLanguage: "en",
    theme: {
      colors: {
        background: "#ffffff",
        foreground: "#0d0d0d",
        accent: "#d75a33",
      },
      logo: "",
      fonts: {
        body: alegreya,
        heading: alegreya,
      },
    },
  },
];

export const adminHostname = "loupibuilder.local";

/** Separate C++ applications. They are not served by this repository. */
export const applicationHosts = {
  loupiclub: "app.loupiclub.local",
  loupiorg: "app.loupiorg.local",
} as const;

export function applicationOrigin(siteId: string): string | null {
  const host = applicationHosts[siteId as keyof typeof applicationHosts];
  return host ? `http://${host}` : null;
}
