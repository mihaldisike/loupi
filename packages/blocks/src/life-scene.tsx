import type { CSSProperties, ReactNode } from "react";

/**
 * A street drawn in SVG and animated with CSS (one 24-second loop, see life-scene.css).
 * A person walks to their car, drives home, goes in and the living room lights up, then walks on to
 * the hospital. At each door they stop, turn to the viewer and wave while the camera zooms in on
 * their face. Colours are theme variables: daytime in the light theme, dusk in the dark theme,
 * both in the brand's orange, gold, black and blue. Decorative only.
 */

/** Fill from a scene colour variable, e.g. paint("ground") → var(--scene-ground). */
function paint(name: string): CSSProperties {
  return { fill: `var(--scene-${name})` };
}

function stop(name: string): CSSProperties {
  return { stopColor: `var(--scene-${name})` };
}

const LIGHT = "#f6c98a";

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

/** The same person standing and facing the viewer, feet at 0,0. `wave` raises the right hand. */
function FacingPerson({ wave = false }: { wave?: boolean }) {
  return (
    <g>
      <rect x="-7.5" y="-48" width="6.5" height="46" rx="3" fill={LOOK.trousers} />
      <rect x="1" y="-48" width="6.5" height="46" rx="3" fill={LOOK.trousersShade} />
      <ellipse cx="-4.5" cy="-1.5" rx="5" ry="3" fill={LOOK.shoes} />
      <ellipse cx="4.5" cy="-1.5" rx="5" ry="3" fill={LOOK.shoes} />
      <rect x="-9" y="-52" width="18" height="9" rx="3" fill={LOOK.trousers} />
      <path d="M-10 -72 Q0 -77 10 -72 L9.5 -47 Q0 -44 -9.5 -47Z" fill={LOOK.top} />
      <rect x="-14.5" y="-71" width="5.5" height="27" rx="2.7" fill={LOOK.topShade} />
      <circle cx="-11.8" cy="-42" r="3.1" fill={LOOK.skin} />
      {wave ? (
        <g transform="translate(11.5 -69)">
          <g className="loom-scene-joint loom-scene-wave">
            <rect x="-2.7" y="-24" width="5.5" height="26" rx="2.7" fill={LOOK.topShade} />
            <circle cx="0" cy="-26" r="3.3" fill={LOOK.skin} />
          </g>
        </g>
      ) : (
        <>
          <rect x="9" y="-71" width="5.5" height="27" rx="2.7" fill={LOOK.topShade} />
          <circle cx="11.8" cy="-42" r="3.1" fill={LOOK.skin} />
        </>
      )}
      <FrontHead />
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
      {/* The person inside */}
      <g className="loom-scene-room-person">
        <g transform="scale(0.78)">
          <FacingPerson />
        </g>
      </g>
      <g className="loom-scene-room-dim">
        <rect className="loom-scene-room-night" x="878" y="322" width="184" height="130" fill="#0b0d14" />
      </g>
    </g>
  );
}

export function LifeScene() {
  return (
    <svg className="loom-scene" viewBox="0 0 1600 900" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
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
      </defs>

      <rect x="-800" width="3200" height="560" fill="url(#loom-scene-sky)" />
      {/* The camera follows the person on narrower screens and zooms in on their face at each door. */}
      <g className="loom-scene-camera">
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

        {/* Hills */}
        <path d="M-800 410 Q-400 370 0 420 Q200 360 420 410 T860 400 T1300 380 T1600 400 T2400 410 V500 H-800Z" style={paint("hill-far")} />
        <path d="M-800 440 Q-400 420 0 450 Q260 410 520 445 T1040 440 T1600 430 T2400 440 V500 H-800Z" style={paint("hill-near")} />

        {/* Ground and road */}
        <rect x="-800" y="470" width="3200" height="430" style={paint("ground")} />
        <rect x="-800" y="470" width="3200" height="34" style={paint("road")} />
        <path d="M-800 487 H2400" stroke="#b8923a" strokeWidth="2" strokeDasharray="26 22" opacity="0.7" />

        <Tree x={110} />
        <Tree x={600} scale={0.85} />
        <Tree x={1215} scale={0.75} />
        <Tree x={1545} />
        <StreetLamp x={250} />
        <StreetLamp x={790} />

        {/* Home: a big front window onto the living room */}
        <g>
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

        {/* Hospital with sliding doors */}
        <g>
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
        <g className="loom-scene-car">
          <path className="loom-scene-beam" d="M494 434 L640 414 V470 Z" fill="#ffe2b0" opacity="0.22" />
          <path d="M330 462 V440 Q332 428 346 426 L372 424 L392 402 Q398 396 410 396 H448 Q458 396 464 404 L480 424 Q492 426 494 436 V462Z" fill="#2f6fd6" />
          <path d="M380 424 L396 406 Q400 402 408 402 H426 V424Z M432 402 H446 Q452 402 456 408 L468 424 H432Z" fill="#bcd3f5" />
          <rect x="488" y="434" width="7" height="6" rx="2" fill="#ffe2b0" />
          <rect x="330" y="436" width="5" height="6" rx="2" fill="#d75a33" />
          <Wheel x={362} />
          <Wheel x={462} />
        </g>

        {/* The person outside: walking in profile, or stopped at a door and facing the viewer */}
        <g className="loom-scene-walker">
          <g transform="scale(0.9)">
            <g className="loom-scene-pose-walk">
              <g className="loom-scene-bob">
                <WalkingPerson />
              </g>
            </g>
            <g className="loom-scene-pose-stand">
              <FacingPerson wave />
            </g>
          </g>
        </g>
      </g>
    </svg>
  );
}
