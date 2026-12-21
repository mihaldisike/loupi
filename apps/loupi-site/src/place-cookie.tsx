"use client";

import { useRouter } from "next/navigation";
import { useEffect } from "react";
import { countryFromRegion } from "./region";

/** Remember the visitor's place without printing it. The next render uses only that place's values. */
export function PlaceCookie() {
  const router = useRouter();
  useEffect(() => {
    const code = countryFromRegion(navigator.languages, Intl.DateTimeFormat().resolvedOptions().timeZone);
    if (!code) return;
    const current = document.cookie
      .split("; ")
      .find((row) => row.startsWith("loupi_place="))
      ?.slice("loupi_place=".length);
    if (current === code) return;
    document.cookie = `loupi_place=${code}; Path=/; Max-Age=31536000; SameSite=Lax`;
    router.refresh();
  }, [router]);
  return null;
}
