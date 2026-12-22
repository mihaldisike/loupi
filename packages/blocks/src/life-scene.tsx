import type { CSSProperties, ReactNode } from "react";
import { timelineCss } from "./life-scene-timeline";

/**
 * A street drawn in SVG and animated with CSS. The person leaves work, drives home, then to the
 * hospital, home again, back to work, to an art studio, and back to work, where the loop starts
 * again. The route and its keyframes live in life-scene-timeline.ts; the looks and the small
 * motions (walking, lights, birds) in life-scene.css. Colours are theme variables: daytime in
 * the light theme, dusk in the dark theme, in the brand's orange, gold, black and blue.
 * Decorative only.
 */

/** Fill from a scene colour variable, e.g. paint("ground") → var(--scene-ground). */
function paint(name: string): CSSProperties {
  return { fill: `var(--scene-${name})` };
}

function stop(name: string): CSSProperties {
  return { stopColor: `var(--scene-${name})` };
}

const LIGHT = "#f6c98a";

/** Generated once: the keyframes for everything that moves along the route. */
const TIMELINE = timelineCss();

function Tree({ x, scale = 1 }: { x: number; scale?: number }) {
  return (
    <g transform={`translate(${x} 470) scale(${scale})`}>
      <rect x="-3" y="-34" width="6" height="34" style={paint("trunk")} />
      <circle cx="0" cy="-52" r="24" style={paint("tree")} />
      <circle cx="-13" cy="-40" r="15" style={paint("tree")} />
      <circle cx="13" cy="-40" r="15" style={paint("tree-light")} />
    </g>
  );
}

function StreetLamp({ x }: { x: number }) {
  return (
    <g transform={`translate(${x} 470)`}>
      <g className="loom-scene-lamp-light">
        <path className="loom-scene-lamp-glow" d="M14 -104 L-26 0 H54Z" fill={LIGHT} opacity="0.14" />
        <circle className="loom-scene-lamp-glow" cx="14" cy="-106" r="16" fill={LIGHT} opacity="0.35" />
      </g>
      <path d="M0 0 V-112 Q0 -118 8 -118 H18" strokeWidth="4" fill="none" style={{ stroke: "var(--scene-pole)" }} />
      <rect x="8" y="-112" width="12" height="6" rx="2" fill="#ffe9c2" />
    </g>
  );
}

/** The person's look: an orange top, blue trousers, black shoes and hair. */
const LOOK = {
  skin: "#e8b48f",
  skinShade: "#cf9670",
  hair: "#1d1714",
  top: "#d75a33",
  topShade: "#b4472a",
  trousers: "#2f4f9a",
  trousersShade: "#243d78",
  shoes: "#141418",
  blush: "#f08f7e",
  mouth: "#7a3426",
} as const;

type Segment = { width: number; length: number; fill: string; edge?: string };

/**
 * A two-part limb hinged at its top (hip or shoulder) and its middle (knee or elbow). While walking,
 * the parts swing with the `kind` keyframes; `back` limbs run half a step behind and are shaded.
 */
function Limb({ x, y, kind, back, upper, lower, end }: { x: number; y: number; kind: "leg" | "arm"; back: boolean; upper: Segment; lower: Segment; end: ReactNode }) {
  const motion = (part: string) => `loom-scene-joint loom-scene-${kind}-${part}${back ? " loom-scene-half-step" : ""}`;
  return (
    <g transform={`translate(${x} ${y})`}>
      <g className={motion("upper")}>
        <rect x={-upper.width / 2} y="0" width={upper.width} height={upper.length + 2} rx={upper.width / 2} fill={upper.fill} stroke={upper.edge} strokeWidth="0.8" />
        <g transform={`translate(0 ${upper.length})`}>
          <g className={motion("lower")}>
            <rect x={-lower.width / 2} y="0" width={lower.width} height={lower.length} rx={lower.width / 2} fill={lower.fill} stroke={lower.edge} strokeWidth="0.8" />
            <g transform={`translate(0 ${lower.length})`}>{end}</g>
          </g>
        </g>
      </g>
    </g>
  );
}

function Leg({ back }: { back: boolean }) {
  const cloth = back ? LOOK.trousersShade : LOOK.trousers;
  return (
    <Limb
      x={0}
      y={-46}
      kind="leg"
      back={back}
      upper={{ width: 8, length: 22, fill: cloth }}
      lower={{ width: 7, length: 20, fill: cloth }}
      end={<path d="M-4 -2 H7 Q12 -2 12 2 V4 H-4Z" fill={LOOK.shoes} />}
    />
  );
}

function Arm({ back }: { back: boolean }) {
  const cloth = back ? LOOK.topShade : LOOK.top;
  return (
    <Limb
      x={1}
      y={-71}
      kind="arm"
      back={back}
      upper={{ width: 6, length: 15, fill: cloth, edge: LOOK.topShade }}
      lower={{ width: 5, length: 12, fill: cloth, edge: LOOK.topShade }}
      end={<ellipse cx="0.5" cy="2" rx="3" ry="3.4" fill={back ? LOOK.skinShade : LOOK.skin} />}
    />
  );
}

/** Head in profile, facing right. */
function SideHead() {
  return (
    <g transform="translate(2 -88)">
      <rect x="-3" y="8" width="7" height="8" fill={LOOK.skinShade} />
      <path d="M-10 0 Q-10 -12 1 -12 Q12 -12 12 -2 L14 2 Q14.5 3.5 12.5 4 L12 7 Q11 11 5 11 Q-10 11 -10 0Z" fill={LOOK.skin} />
      <path d="M-11 2 Q-13 -14 2 -14 Q13 -14 13 -5 Q8 -9 3 -8 Q1 -4 -3 -4 Q-4 0 -6 3 Q-9 5 -11 2Z" fill={LOOK.hair} />
      <ellipse cx="-3.5" cy="1" rx="2.2" ry="3" fill={LOOK.skinShade} />
      <path d="M5 -3.5 Q7.5 -5 10 -3.8" stroke={LOOK.hair} strokeWidth="1.3" fill="none" strokeLinecap="round" />
      <circle cx="7.6" cy="-0.6" r="1.5" fill="#1d1a1a" />
      <circle cx="8.1" cy="-1.1" r="0.5" fill="#ffffff" />
      <circle cx="6" cy="4.5" r="2.4" fill={LOOK.blush} opacity="0.45" />
      <path d="M8 6.5 Q10 8 12 6.6" stroke={LOOK.mouth} strokeWidth="1.1" fill="none" strokeLinecap="round" />
    </g>
  );
}

/** Head facing the viewer: the face the camera zooms in on. Centre at 0,-90. */
function FrontHead() {
  return (
    <g transform="translate(0 -90)">
      <rect x="-3" y="9" width="6" height="7" fill={LOOK.skinShade} />
      <ellipse cx="-10" cy="1" rx="2.3" ry="3.2" fill={LOOK.skinShade} />
      <ellipse cx="10" cy="1" rx="2.3" ry="3.2" fill={LOOK.skinShade} />
      <ellipse cx="0" cy="0" rx="10" ry="11.5" fill={LOOK.skin} />
      <path d="M-11 0 Q-12 -14 0 -14 Q12 -14 11 0 Q9 -7 3 -7.5 Q-2 -5 -7 -7.5 Q-10 -5 -11 0Z" fill={LOOK.hair} />
      <path d="M-6.5 -3 Q-4.5 -4.4 -2.2 -3.4 M2.2 -3.4 Q4.5 -4.4 6.5 -3" stroke={LOOK.hair} strokeWidth="1.1" fill="none" strokeLinecap="round" />
      <circle cx="-4" cy="0" r="1.6" fill="#1d1a1a" />
      <circle cx="4" cy="0" r="1.6" fill="#1d1a1a" />
      <circle cx="-3.5" cy="-0.5" r="0.5" fill="#ffffff" />
      <circle cx="4.5" cy="-0.5" r="0.5" fill="#ffffff" />
      <path d="M0.4 1.5 Q1.8 4 -0.4 4.4" stroke={LOOK.skinShade} strokeWidth="1" fill="none" strokeLinecap="round" />
      <circle cx="-6.5" cy="4.5" r="2.2" fill={LOOK.blush} opacity="0.45" />
      <circle cx="6.5" cy="4.5" r="2.2" fill={LOOK.blush} opacity="0.45" />
      <path d="M-4 6 Q0 9.8 4 6 Q0 7.6 -4 6Z" fill={LOOK.mouth} stroke={LOOK.mouth} strokeWidth="0.8" strokeLinejoin="round" />
    </g>
  );
}

/** A cartoon person seen from the side, walking right, with feet at 0,0 and about 100 units tall. */
function WalkingPerson() {
  return (
    <g>
      <ellipse cx="2" cy="1" rx="13" ry="2.6" fill="#000000" opacity="0.3" />
      <Arm back />
      <Leg back />
      <rect x="-8" y="-50" width="17" height="9" rx="3" fill={LOOK.trousers} />
      <path d="M-8 -72 Q1 -77 10 -72 L10 -47 Q1 -44 -8 -47Z" fill={LOOK.top} />
      <path d="M-8 -72 Q-9 -60 -8 -47 L-4 -47 Q-6 -60 -4 -73Z" fill={LOOK.topShade} opacity="0.6" />
      <Leg back={false} />
      <SideHead />
      <Arm back={false} />
    </g>
  );
}

/** The same person standing and facing the viewer, feet at 0,0. */
function FacingPerson() {
  return (
    <g>
      <rect x="-7.5" y="-48" width="6.5" height="46" rx="3" fill={LOOK.trousers} />
      <rect x="1" y="-48" width="6.5" height="46" rx="3" fill={LOOK.trousersShade} />
      <ellipse cx="-4.5" cy="-1.5" rx="5" ry="3" fill={LOOK.shoes} />
      <ellipse cx="4.5" cy="-1.5" rx="5" ry="3" fill={LOOK.shoes} />
      <rect x="-9" y="-52" width="18" height="9" rx="3" fill={LOOK.trousers} />
      <path d="M-10 -72 Q0 -77 10 -72 L9.5 -47 Q0 -44 -9.5 -47Z" fill={LOOK.top} />
      {[-11.8, 11.8].map((x) => (
        <g key={x}>
          <rect x={x - 2.7} y="-71" width="5.5" height="27" rx="2.7" fill={LOOK.topShade} />
          <circle cx={x} cy="-42" r="3.1" fill={LOOK.skin} />
        </g>
      ))}
      <FrontHead />
    </g>
  );
}

/** Someone inside a room, shown while the person is in that building. */
function Occupant({ x, floor, scale, className }: { x: number; floor: number; scale: number; className: string }) {
  return (
    <g transform={`translate(${x} ${floor}) scale(${scale})`}>
      <g className={className}>
        <FacingPerson />
      </g>
    </g>
  );
}

/** A dark layer over a room's window that lifts when the lights go on. */
function RoomShade({ x, y, width, height, className }: { x: number; y: number; width: number; height: number; className: string }) {
  return (
    <g className="loom-scene-room-dim">
      <rect className={className} x={x} y={y} width={width} height={height} fill="#0b0d14" />
    </g>
  );
}

function Wheel({ x }: { x: number }) {
  return (
    <g transform={`translate(${x} 464)`}>
      <g className="loom-scene-wheel">
        <circle r="12" fill="#10131f" />
        <circle r="6" fill="#8b93ad" />
        <path d="M0 -6 V6 M-6 0 H6" stroke="#10131f" strokeWidth="1.6" />
      </g>
    </g>
  );
}

/** The living room seen through the big front window. The shade fades when the lights go on. */
function LivingRoom() {
  return (
    <g clipPath="url(#loom-scene-window)">
      <rect x="878" y="322" width="184" height="130" fill="#f2d39a" />
      <rect x="878" y="440" width="184" height="12" fill="#5a3e2c" />
      {/* Ceiling lamp and its light */}
      <path d="M925 322 V336" stroke="#141418" strokeWidth="2" />
      <path d="M914 346 L918 336 H932 L936 346Z" fill="#b8923a" />
      <path className="loom-scene-room-cone" d="M917 346 L884 452 H966 L933 346Z" fill="#fff6e0" opacity="0.45" />
      {/* Wall TV on a stand, with a smart speaker */}
      <rect x="988" y="344" width="62" height="38" rx="2" fill="#141418" />
      <rect className="loom-scene-tv" x="991" y="347" width="56" height="32" fill="#2f6fd6" />
      <rect x="996" y="392" width="54" height="6" fill="#141418" />
      <rect x="1031" y="380" width="8" height="12" rx="3" fill="#202230" />
      <rect className="loom-scene-speaker" x="1031" y="380" width="8" height="2.5" rx="1" fill="#17b3c4" />
      {/* Sofa, table and laptop */}
      <rect x="886" y="408" width="70" height="20" rx="5" fill="#2f4f9a" />
      <rect x="882" y="422" width="78" height="18" rx="4" fill="#3a5fb0" />
      <rect x="896" y="414" width="14" height="10" rx="3" fill="#d75a33" />
      <rect x="966" y="430" width="44" height="4" fill="#b8923a" />
      <rect x="972" y="434" width="3" height="6" fill="#141418" />
      <rect x="1001" y="434" width="3" height="6" fill="#141418" />
      <path d="M976 430 L979 416 H995 L993 430Z" fill="#c9ccd6" />
      <path className="loom-scene-laptop" d="M980.5 418 H993 L991 428 H978.5Z" fill="#bfe6ff" />
      {/* Plant */}
      <rect x="1046" y="426" width="12" height="14" rx="2" fill="#d75a33" />
      <ellipse cx="1046" cy="418" rx="5" ry="10" transform="rotate(-25 1046 418)" fill="#2e9e5b" />
      <ellipse cx="1058" cy="416" rx="5" ry="11" transform="rotate(20 1058 416)" fill="#2e9e5b" />
      <ellipse cx="1052" cy="412" rx="4" ry="12" fill="#3fb36e" />
      <Occupant x={1000} floor={440} scale={0.78} className="loom-scene-home-person" />
      <RoomShade x={878} y={322} width={184} height={130} className="loom-scene-home-night" />
    </g>
  );
}

/** The art studio: a sawtooth roof and a big window onto an easel. Door at x 300. */
function Studio() {
  return (
    <g>
      <rect x="170" y="340" width="260" height="130" style={paint("studio")} />
      <path d="M160 344 L210 300 V344 L260 300 V344 L310 300 V344 L360 300 V344 L410 300 V344 H440Z" fill="#141418" />
      <g clipPath="url(#loom-scene-studio-window)">
        <rect x="190" y="356" width="90" height="88" fill="#f4e7cf" />
        <rect x="190" y="436" width="90" height="8" fill="#5a3e2c" />
        <rect x="236" y="362" width="34" height="24" fill="#2f6fd6" stroke="#b8923a" strokeWidth="2" />
        <circle cx="246" cy="372" r="5" fill="#f2c14e" />
        <path d="M238 384 L250 376 L268 384Z" fill="#2e9e5b" />
        <path d="M204 436 L214 392 M226 436 L216 392 M215 436 V400" stroke="#b8923a" strokeWidth="2" />
        <rect x="203" y="388" width="24" height="20" fill="#ffffff" stroke="#141418" strokeWidth="1" />
        <circle cx="210" cy="395" r="4" fill="#d75a33" />
        <rect x="214" y="398" width="9" height="6" fill="#17b3c4" />
        <Occupant x={248} floor={436} scale={0.55} className="loom-scene-studio-person" />
        <RoomShade x={190} y={356} width={90} height={88} className="loom-scene-studio-night" />
      </g>
      <rect x="190" y="356" width="90" height="88" fill="none" stroke="#141418" strokeWidth="4" />
      <rect x="285" y="405" width="30" height="65" fill="#141418" />
      <rect className="loom-scene-studio-door" x="285" y="405" width="30" height="65" fill={LIGHT} />
      <g transform="translate(372 392)">
        <path d="M-22 0 Q-22 -18 0 -18 Q22 -18 22 -2 Q22 8 10 6 Q4 5 4 12 Q4 18 -6 16 Q-22 14 -22 0Z" fill="#b8923a" />
        <circle cx="-10" cy="-6" r="3.5" fill="#d75a33" />
        <circle cx="0" cy="-10" r="3.5" fill="#2f6fd6" />
        <circle cx="10" cy="-6" r="3.5" fill="#2e9e5b" />
        <circle cx="-12" cy="5" r="3.5" fill="#17b3c4" />
      </g>
    </g>
  );
}

/** The office tower where the person works. Door at x 1000. */
function Office() {
  const columns = [896, 926, 956, 1026, 1056, 1086];
  const rows = [186, 216, 246, 276, 306, 336, 366];
  return (
    <g>
      <rect x="880" y="160" width="240" height="310" style={paint("office")} />
      <rect x="880" y="160" width="240" height="8" fill="#d75a33" />
      <path d="M1000 160 V128 M992 136 H1008" stroke="#141418" strokeWidth="3" />
      <g className="loom-scene-work-lit">
        {rows.flatMap((y) => columns.map((x) => <rect key={`${x}-${y}`} x={x} y={y} width="18" height="18" fill={LIGHT} />))}
      </g>
      <rect x="972" y="186" width="56" height="198" fill="#141418" opacity="0.35" />
      <rect x="974" y="404" width="52" height="66" fill="#9fc4d8" stroke="#141418" strokeWidth="2" />
      <path d="M1000 404 V470" stroke="#141418" strokeWidth="2" />
      <rect className="loom-scene-work-door" x="974" y="404" width="52" height="66" fill={LIGHT} />
    </g>
  );
}

export function LifeScene() {
  return (
    <svg className="loom-scene" viewBox="0 0 1600 900" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
      <style dangerouslySetInnerHTML={{ __html: TIMELINE }} />
      <defs>
        <linearGradient id="loom-scene-sky" x1="0" y1="0" x2="0" y2="1">
          <stop offset="0" style={stop("sky-top")} />
          <stop offset="0.3" style={stop("sky-top")} />
          <stop offset="0.52" style={stop("sky-mid")} />
          <stop offset="0.62" style={stop("horizon")} />
        </linearGradient>
        <radialGradient id="loom-scene-sun">
          <stop offset="0" style={stop("sun-core")} />
          <stop offset="0.35" style={{ ...stop("sun"), stopOpacity: 0.9 }} />
          <stop offset="1" style={{ ...stop("sun"), stopOpacity: 0 }} />
        </radialGradient>
        <filter id="loom-scene-soft" x="-20%" y="-200%" width="140%" height="500%">
          <feGaussianBlur stdDeviation="14" />
        </filter>
        <clipPath id="loom-scene-window">
          <rect x="878" y="322" width="184" height="130" />
        </clipPath>
        <pattern id="loom-scene-paving" width="36" height="20" patternUnits="userSpaceOnUse">
          <path d="M0 0.5 H36 M35.5 0 V20" stroke="#000000" strokeOpacity="0.12" strokeWidth="1" fill="none" />
        </pattern>
        <clipPath id="loom-scene-studio-window">
          <rect x="190" y="356" width="90" height="88" />
        </clipPath>
      </defs>

      <rect x="-800" width="3200" height="560" fill="url(#loom-scene-sky)" />
      <circle className="loom-scene-sun" cx="1180" cy="430" r="150" fill="url(#loom-scene-sun)" />
      <g className="loom-scene-night-only">
        <g fill="#fff3d6" className="loom-scene-stars">
          <circle cx="180" cy="90" r="1.6" />
          <circle cx="420" cy="60" r="1.2" />
          <circle cx="760" cy="110" r="1.4" />
          <circle cx="1030" cy="70" r="1.1" />
          <circle cx="1380" cy="120" r="1.5" />
          <circle cx="1500" cy="50" r="1.2" />
        </g>
      </g>
      <g className="loom-scene-cloud-layer">
        <g className="loom-scene-clouds" fill="#ffffff" filter="url(#loom-scene-soft)">
          <ellipse cx="300" cy="200" rx="140" ry="18" />
          <ellipse cx="900" cy="160" rx="190" ry="20" />
          <ellipse cx="1400" cy="240" rx="120" ry="14" />
        </g>
      </g>
      <g className="loom-scene-birds" stroke="#141418" strokeWidth="2.2" fill="none" strokeLinecap="round">
        <path className="loom-scene-wing" d="M0 0 Q6 -6 12 0 Q18 -6 24 0" />
        <path className="loom-scene-wing" d="M34 14 Q39 9 44 14 Q49 9 54 14" />
      </g>

      {/* The camera follows the person along the street. */}
      <g className="loom-scene-camera">
        {/* Hills */}
        <path d="M-1000 410 Q-800 370 -600 400 T-200 420 T200 395 T600 410 T1000 385 T1400 405 T1800 390 T2200 410 T2600 385 T3000 405 T3400 395 V500 H-1000Z" style={paint("hill-far")} />
        <path d="M-1000 445 Q-750 420 -500 440 T0 450 T500 435 T1000 448 T1500 432 T2000 446 T2500 434 T3000 448 T3500 438 V500 H-1000Z" style={paint("hill-near")} />

        {/* The street, back to front: pavement in front of the buildings, kerb, then a two-lane road. */}
        <rect x="-1000" y="470" width="4600" height="430" style={paint("ground")} />
        <rect x="-1000" y="470" width="4600" height="20" style={paint("pavement")} />
        <rect x="-1000" y="470" width="4600" height="20" fill="url(#loom-scene-paving)" />
        <rect x="-1000" y="488" width="4600" height="4" style={paint("kerb")} />
        <rect x="-1000" y="492" width="4600" height="64" style={paint("road")} />
        <path d="M-1000 532 H3600" stroke="#b8923a" strokeWidth="2.5" strokeDasharray="30 26" opacity="0.75" />
        <path d="M-1000 553 H3600" stroke="#ffffff" strokeWidth="1.5" opacity="0.25" />

        {[40, 700, 1300, 2010, 2720, 3000].map((x, index) => (
          <Tree key={x} x={x} scale={index % 2 ? 0.85 : 1} />
        ))}
        {[560, 1380, 2140, 2780].map((x) => (
          <StreetLamp key={x} x={x} />
        ))}

        <Studio />
        <Office />

        {/* Home: a big front window onto the living room. Door at x 1700. */}
        <g transform="translate(600 0)">
          <rect x="860" y="300" width="280" height="170" style={paint("house")} />
          <path d="M840 304 L1000 222 L1160 304Z" style={paint("roof")} />
          <rect x="1100" y="244" width="18" height="40" style={paint("roof")} />
          <LivingRoom />
          <rect x="878" y="322" width="184" height="130" fill="none" stroke="#141418" strokeWidth="5" />
          <path d="M970 322 V452" stroke="#141418" strokeWidth="3" />
          <rect x="1082" y="330" width="36" height="36" rx="2" fill={LIGHT} opacity="0.75" stroke="#141418" strokeWidth="2" />
          <rect x="1082" y="400" width="36" height="70" fill="#141418" />
          <circle cx="1112" cy="436" r="2" fill="#b8923a" />
          <rect className="loom-scene-home-door" x="1082" y="400" width="36" height="70" fill={LIGHT} />
        </g>

        {/* Hospital with sliding doors. Door at x 2400. */}
        <g transform="translate(1025 0)">
          <rect x="1260" y="320" width="230" height="150" style={paint("hospital")} />
          <rect x="1260" y="320" width="230" height="10" fill="#d75a33" />
          {[1276, 1306, 1430, 1460].flatMap((x, column) =>
            [344, 380].map((y, row) => (
              <rect key={`${x}-${y}`} className="loom-scene-ward" x={x} y={y} width="20" height="20" fill={LIGHT} style={{ animationDelay: `${-(column * 2 + row) * 1.3}s` }} />
            )),
          )}
          <g transform="translate(1375 360)">
            <g className="loom-scene-cross">
              <rect x="-7" y="-20" width="14" height="40" fill="#2e9e5b" />
              <rect x="-20" y="-7" width="40" height="14" fill="#2e9e5b" />
            </g>
          </g>
          <rect x="1351" y="412" width="48" height="58" fill="#fff1d6" />
          <rect className="loom-scene-door-left" x="1351" y="412" width="24" height="58" fill="#9fc4d8" stroke="#7d9fb2" />
          <rect className="loom-scene-door-right" x="1375" y="412" width="24" height="58" fill="#9fc4d8" stroke="#7d9fb2" />
        </g>

        {/* Car */}
        {/* The person outside */}
        <g className="loom-scene-walker">
          <g transform="scale(0.9)">
            <g className="loom-scene-bob">
              <WalkingPerson />
            </g>
          </g>
        </g>

        {/* Car: in the kerbside lane, in front of the pavement, so the person walks behind it. It always faces the way it drives. */}
        <g className="loom-scene-car">
          <g transform="translate(0 46)">
            <g className="loom-scene-car-flip">
              <ellipse cx="412" cy="476" rx="86" ry="5" fill="#000000" opacity="0.35" />
              <path className="loom-scene-beam" d="M494 434 L640 414 V470 Z" fill="#ffe2b0" opacity="0.22" />
              {/* Facing right: short boot at the back (left), cabin, sloped windscreen and a long bonnet at the front */}
              <path d="M332 462 V436 Q332 428 342 427 L354 426 L372 400 Q375 396 382 396 H414 Q421 396 425 401 L446 424 L484 428 Q494 430 494 440 V462Z" fill="#2f6fd6" />
              <path d="M375 424 L384 405 Q386 402 390 402 H399 V424Z M404 402 H413 Q418 402 421 406 L436 424 H404Z" fill="#bcd3f5" />
              <path d="M401 424 V458 M446 424 V456" stroke="#24539f" strokeWidth="1.5" />
              <rect x="389" y="430" width="8" height="2.5" rx="1" fill="#24539f" />
              <rect x="487" y="432" width="7" height="6" rx="2" fill="#ffe2b0" />
              <rect x="332" y="432" width="5" height="7" rx="2" fill="#d75a33" />
              <Wheel x={362} />
              <Wheel x={462} />
            </g>
          </g>
        </g>
      </g>
    </svg>
  );
}
