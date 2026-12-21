import { Alegreya } from "next/font/google";
import type { ReactNode } from "react";
import { PlaceCookie } from "../place-cookie";
import "./globals.css";

const alegreya = Alegreya({ subsets: ["latin", "latin-ext"], display: "swap", variable: "--font-sans" });

export const metadata = {
  title: "Loupi",
  description: "Loupi",
};

export default function RootLayout({ children }: { children: ReactNode }) {
  return (
    <html lang="en" className={`${alegreya.variable} ${alegreya.className}`}>
      <body>
        <PlaceCookie />
        {children}
      </body>
    </html>
  );
}
