/**
 * Line icons for the organisation's products, keyed by product id. Drawn on a 24px grid with
 * `currentColor`, so they take the colour of their tile. Unknown ids get the generic mark.
 */
const paths: Record<string, string[]> = {
  apps: ["M8 2.5h8a1.5 1.5 0 0 1 1.5 1.5v16a1.5 1.5 0 0 1-1.5 1.5H8A1.5 1.5 0 0 1 6.5 20V4A1.5 1.5 0 0 1 8 2.5Z", "M11 18.5h2"],
  internal: ["M3.5 5h17v11h-17Z", "M9 20h6", "M12 16v4", "M8 10.5l2 2-2 2", "M12.5 14.5h3"],
  banking: ["M3 9.5 12 4l9 5.5", "M4.5 20.5h15", "M6 10.5v7", "M10 10.5v7", "M14 10.5v7", "M18 10.5v7"],
  energy: ["M13 2.5 5.5 13.5H11l-1 8 7.5-11H12l1-8Z"],
  water: ["M12 3s6 6.4 6 11a6 6 0 0 1-12 0c0-4.6 6-11 6-11Z", "M9 14.5a3 3 0 0 0 3 3"],
  food: ["M12 7c-4-2.5-8 0-7.5 5S8 21 12 19.5C16 21 19 17 19.5 12S16 4.5 12 7Z", "M12 7c0-2 1-3.5 3-4"],
  life: ["M4 4h16v16H4Z", "M12 8v8", "M8 12h8"],
  medicines: ["M10.6 3.4a5 5 0 0 1 7.1 7.1l-7.2 7.2a5 5 0 0 1-7.1-7.1Z", "M7 7l10 10"],
  insurance: ["M12 3 4.5 6v5.5c0 4.5 3.2 8.2 7.5 9.5 4.3-1.3 7.5-5 7.5-9.5V6Z", "M9 12l2 2 4-4"],
  housing: ["M3.5 11 12 4l8.5 7", "M6 9.5V20h12V9.5", "M10 20v-5h4v5"],
  cars: ["M4 16.5V12l2-5h12l2 5v4.5", "M3 16.5h18", "M4 12h16", "M7.5 19.5a1.5 1.5 0 1 0 0-3 1.5 1.5 0 0 0 0 3Z", "M16.5 19.5a1.5 1.5 0 1 0 0-3 1.5 1.5 0 0 0 0 3Z"],
  airline: ["M21 15.5 13 11V5a1.5 1.5 0 0 0-3 0v6l-8 4.5v2l8-2.5v4l-2.5 2v1.5L11.5 21l4 1.5V21L13 19v-4l8 2.5Z"],
  default: ["M12 20.5a8.5 8.5 0 1 0 0-17 8.5 8.5 0 0 0 0 17Z", "M12 15a3 3 0 1 0 0-6 3 3 0 0 0 0 6Z"],
};

export function ProductIcon({ id, className }: { id: string; className?: string }) {
  const lines = paths[id] ?? paths.default ?? [];
  return (
    <svg className={className} viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="1.6" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
      {lines.map((d) => (
        <path key={d} d={d} />
      ))}
    </svg>
  );
}
