import { faviconIcons } from "@loom/blocks";
import { Alegreya } from "next/font/google";
import type { ReactNode } from "react";
import { PlaceCookie } from "../place-cookie";
import { themeScript } from "../theme-toggle";
import "./globals.css";

const alegreya = Alegreya({ subsets: ["latin", "latin-ext"], display: "swap", variable: "--font-sans" });

export const metadata = {
  title: "Loupi",
  description: "Loupi",
  icons: faviconIcons,
};

export default function RootLayout({ children }: { children: ReactNode }) {
  return (
    <html lang="en" className={`${alegreya.variable} ${alegreya.className}`} suppressHydrationWarning>
      <head>
        <script dangerouslySetInnerHTML={{ __html: themeScript }} />
      </head>
      <body>
        <PlaceCookie />
        {children}
      </body>
    </html>
  );
}
