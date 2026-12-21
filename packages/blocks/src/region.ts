const TIMEZONE_COUNTRY: Record<string, string> = {
  "Europe/Amsterdam": "nl",
  "Europe/Andorra": "ad",
  "Europe/Athens": "gr",
  "Europe/Belgrade": "rs",
  "Europe/Berlin": "de",
  "Europe/Bratislava": "sk",
  "Europe/Brussels": "be",
  "Europe/Bucharest": "ro",
  "Europe/Budapest": "hu",
  "Europe/Copenhagen": "dk",
  "Europe/Dublin": "ie",
  "Europe/Gibraltar": "gi",
  "Europe/Helsinki": "fi",
  "Europe/Istanbul": "tr",
  "Europe/Kaliningrad": "ru",
  "Europe/Kyiv": "ua",
  "Europe/Lisbon": "pt",
  "Europe/Ljubljana": "si",
  "Europe/London": "gb",
  "Europe/Luxembourg": "lu",
  "Europe/Madrid": "es",
  "Europe/Malta": "mt",
  "Europe/Monaco": "mc",
  "Europe/Moscow": "ru",
  "Europe/Oslo": "no",
  "Europe/Paris": "fr",
  "Europe/Prague": "cz",
  "Europe/Riga": "lv",
  "Europe/Rome": "it",
  "Europe/San_Marino": "sm",
  "Europe/Sarajevo": "ba",
  "Europe/Skopje": "mk",
  "Europe/Sofia": "bg",
  "Europe/Stockholm": "se",
  "Europe/Tallinn": "ee",
  "Europe/Tirane": "al",
  "Europe/Vaduz": "li",
  "Europe/Vatican": "va",
  "Europe/Vienna": "at",
  "Europe/Vilnius": "lt",
  "Europe/Warsaw": "pl",
  "Europe/Zagreb": "hr",
  "Europe/Zurich": "ch",
  "Atlantic/Azores": "pt",
  "Atlantic/Canary": "es",
  "Atlantic/Madeira": "pt",
  "Atlantic/Reykjavik": "is",
  "America/New_York": "us",
  "America/Chicago": "us",
  "America/Denver": "us",
  "America/Los_Angeles": "us",
  "America/Toronto": "ca",
  "America/Vancouver": "ca",
  "America/Mexico_City": "mx",
  "America/Sao_Paulo": "br",
  "America/Buenos_Aires": "ar",
  "Africa/Cairo": "eg",
  "Africa/Johannesburg": "za",
  "Africa/Lagos": "ng",
  "Asia/Dubai": "ae",
  "Asia/Jerusalem": "il",
  "Asia/Kolkata": "in",
  "Asia/Shanghai": "cn",
  "Asia/Singapore": "sg",
  "Asia/Tokyo": "jp",
  "Australia/Sydney": "au",
  "Pacific/Auckland": "nz",
};

function regionFromLanguage(tag: string): string | null {
  try {
    const region = new Intl.Locale(tag).region;
    return region && /^[A-Za-z]{2}$/.test(region) ? region.toLowerCase() : null;
  } catch {
    return null;
  }
}

export function countryFromRegion(languages: readonly string[], timeZone: string): string | null {
  const fromZone = TIMEZONE_COUNTRY[timeZone];
  if (fromZone) return fromZone;
  for (const tag of languages) {
    const region = regionFromLanguage(tag);
    if (region) return region;
  }
  return null;
}
