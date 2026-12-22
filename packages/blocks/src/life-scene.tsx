/**
 * A calm dusk street, drawn in SVG and animated with CSS (one 24-second loop, see life-scene.css).
 * A person walks to their car, drives home, goes in and the living room lights up, then they walk
 * on to the hospital. The car is Camper blue, the hospital cross Life green, the speaker ring
 * Technology cyan. Decorative only.
 */

const SKY_TOP = "#1d2440";
const HORIZON = "#e9a46a";
const GROUND = "#161a2b";
const WARM = "#f6c98a";
const SKIN = "#f3e6d8";

function Tree({ x, scale = 1 }: { x: number; scale?: number }) {
  return (
    <g transform={`translate(${x} 470) scale(${scale})`}>
      <rect x="-3" y="-34" width="6" height="34" fill="#2b2f45" />
      <circle cx="0" cy="-52" r="24" fill="#26304a" />
      <circle cx="-13" cy="-40" r="15" fill="#26304a" />
      <circle cx="13" cy="-40" r="15" fill="#2a3452" />
    </g>
  );
}

function StreetLamp({ x }: { x: number }) {
  return (
    <g transform={`translate(${x} 470)`}>
      <path className="loom-scene-lamp-glow" d="M14 -104 L-26 0 H54Z" fill={WARM} opacity="0.12" />
      <circle className="loom-scene-lamp-glow" cx="14" cy="-106" r="16" fill={WARM} opacity="0.3" />
      <path d="M0 0 V-112 Q0 -118 8 -118 H18" stroke="#3b405c" strokeWidth="4" fill="none" />
      <rect x="8" y="-112" width="12" height="6" rx="2" fill="#ffe9c2" />
    </g>
  );
}

/** A standing person with its feet at 0,0. The legs and arm swing while the person walks. */
function Person({ walking = true }: { walking?: boolean }) {
  const swing = walking ? "loom-scene-leg" : undefined;
  return (
    <g fill={SKIN} stroke={SKIN} strokeLinecap="round">
      <circle cx="0" cy="-74" r="9" stroke="none" />
      <path d="M-8 -62 Q0 -66 8 -62 L7 -30 H-7Z" stroke="none" />
      <path className={swing} d="M-3 -31 V0" strokeWidth="5" />
      <path className={walking ? "loom-scene-leg loom-scene-leg-back" : undefined} d="M3 -31 V0" strokeWidth="5" />
      <path className={walking ? "loom-scene-arm" : undefined} d="M0 -60 V-36" strokeWidth="4" />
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

/** The living room seen through the big front window. The night layer fades when the lights go on. */
function LivingRoom() {
  return (
    <g clipPath="url(#loom-scene-window)">
      <rect x="878" y="322" width="184" height="130" fill="#f0c48c" />
      <rect x="878" y="440" width="184" height="12" fill="#6b4a3a" />
      {/* Ceiling lamp and its light */}
      <path d="M925 322 V336" stroke="#3a2c2a" strokeWidth="2" />
      <path d="M914 346 L918 336 H932 L936 346Z" fill="#3a2c2a" />
      <path className="loom-scene-room-cone" d="M917 346 L884 452 H966 L933 346Z" fill="#fff6e0" opacity="0.45" />
      {/* Wall TV on a stand, with a smart speaker */}
      <rect x="988" y="344" width="62" height="38" rx="2" fill="#151520" />
      <rect className="loom-scene-tv" x="991" y="347" width="56" height="32" fill="#3d7fd8" />
      <rect x="996" y="392" width="54" height="6" fill="#4a3530" />
      <rect x="1031" y="380" width="8" height="12" rx="3" fill="#202230" />
      <rect className="loom-scene-speaker" x="1031" y="380" width="8" height="2.5" rx="1" fill="#17b3c4" />
      {/* Sofa, table and laptop */}
      <rect x="886" y="408" width="70" height="20" rx="5" fill="#8a4f5f" />
      <rect x="882" y="422" width="78" height="18" rx="4" fill="#9c5c6c" />
      <rect x="966" y="430" width="44" height="4" fill="#4a3530" />
      <rect x="972" y="434" width="3" height="6" fill="#4a3530" />
      <rect x="1001" y="434" width="3" height="6" fill="#4a3530" />
      <path d="M976 430 L979 416 H995 L993 430Z" fill="#c9ccd6" />
      <path className="loom-scene-laptop" d="M980.5 418 H993 L991 428 H978.5Z" fill="#bfe6ff" />
      {/* Plant */}
      <rect x="1046" y="426" width="12" height="14" rx="2" fill="#a0573e" />
      <ellipse cx="1046" cy="418" rx="5" ry="10" transform="rotate(-25 1046 418)" fill="#3f8f5a" />
      <ellipse cx="1058" cy="416" rx="5" ry="11" transform="rotate(20 1058 416)" fill="#3f8f5a" />
      <ellipse cx="1052" cy="412" rx="4" ry="12" fill="#4fa56a" />
      {/* The person inside */}
      <g className="loom-scene-room-person">
        <g transform="scale(0.78)">
          <Person walking={false} />
        </g>
      </g>
      <rect className="loom-scene-room-night" x="878" y="322" width="184" height="130" fill="#0f0d1a" />
    </g>
  );
}

export function LifeScene() {
  return (
    <svg className="loom-scene" viewBox="0 0 1600 900" preserveAspectRatio="xMidYMid slice" aria-hidden="true">
      <defs>
        <linearGradient id="loom-scene-sky" x1="0" y1="0" x2="0" y2="1">
          <stop offset="0" stopColor={SKY_TOP} />
          <stop offset="0.3" stopColor={SKY_TOP} />
          <stop offset="0.52" stopColor="#6b5470" />
          <stop offset="0.62" stopColor={HORIZON} />
        </linearGradient>
        <radialGradient id="loom-scene-sun">
          <stop offset="0" stopColor="#ffe2b0" />
          <stop offset="0.35" stopColor={WARM} stopOpacity="0.9" />
          <stop offset="1" stopColor={WARM} stopOpacity="0" />
        </radialGradient>
        <filter id="loom-scene-soft" x="-20%" y="-200%" width="140%" height="500%">
          <feGaussianBlur stdDeviation="14" />
        </filter>
        <clipPath id="loom-scene-window">
          <rect x="878" y="322" width="184" height="130" />
        </clipPath>
      </defs>

      <rect x="-800" width="3200" height="560" fill="url(#loom-scene-sky)" />
      {/* On phones the camera pans along with the person (life-scene.css). */}
      <g className="loom-scene-camera">
        <circle className="loom-scene-sun" cx="1180" cy="430" r="150" fill="url(#loom-scene-sun)" />
        <g fill="#ffffff" className="loom-scene-stars">
          <circle cx="180" cy="90" r="1.6" />
          <circle cx="420" cy="60" r="1.2" />
          <circle cx="760" cy="110" r="1.4" />
          <circle cx="1030" cy="70" r="1.1" />
          <circle cx="1380" cy="120" r="1.5" />
          <circle cx="1500" cy="50" r="1.2" />
        </g>
        <g className="loom-scene-clouds" fill="#ffffff" opacity="0.1" filter="url(#loom-scene-soft)">
          <ellipse cx="300" cy="200" rx="140" ry="18" />
          <ellipse cx="900" cy="160" rx="190" ry="20" />
          <ellipse cx="1400" cy="240" rx="120" ry="14" />
        </g>
        <g className="loom-scene-birds" stroke="#0f1222" strokeWidth="2.2" fill="none" strokeLinecap="round">
          <path className="loom-scene-wing" d="M0 0 Q6 -6 12 0 Q18 -6 24 0" />
          <path className="loom-scene-wing" d="M34 14 Q39 9 44 14 Q49 9 54 14" />
        </g>

        {/* Hills */}
        <path d="M-800 410 Q-400 370 0 420 Q200 360 420 410 T860 400 T1300 380 T1600 400 T2400 410 V500 H-800Z" fill="#3a3656" />
        <path d="M-800 440 Q-400 420 0 450 Q260 410 520 445 T1040 440 T1600 430 T2400 440 V500 H-800Z" fill="#2b2c48" />

        {/* Ground and road */}
        <rect x="-800" y="470" width="3200" height="430" fill={GROUND} />
        <rect x="-800" y="470" width="3200" height="34" fill="#22263c" />
        <path d="M-800 487 H2400" stroke="#4a4f6e" strokeWidth="2" strokeDasharray="26 22" />

        <Tree x={110} />
        <Tree x={600} scale={0.85} />
        <Tree x={1215} scale={0.75} />
        <Tree x={1545} />
        <StreetLamp x={250} />
        <StreetLamp x={790} />

        {/* Home: a big front window onto the living room */}
        <g>
          <rect x="860" y="300" width="280" height="170" fill="#3a3550" />
          <path d="M840 304 L1000 222 L1160 304Z" fill="#2c2840" />
          <rect x="1100" y="244" width="18" height="40" fill="#2c2840" />
          <LivingRoom />
          <rect x="878" y="322" width="184" height="130" fill="none" stroke="#221f33" strokeWidth="5" />
          <path d="M970 322 V452" stroke="#221f33" strokeWidth="3" />
          <rect x="1082" y="330" width="36" height="36" rx="2" fill={WARM} opacity="0.75" />
          <rect x="1082" y="400" width="36" height="70" fill="#24213a" />
          <rect className="loom-scene-home-door" x="1082" y="400" width="36" height="70" fill={WARM} />
        </g>

        {/* Hospital with sliding doors */}
        <g>
          <rect x="1260" y="320" width="230" height="150" fill="#e8ece9" />
          <rect x="1260" y="320" width="230" height="10" fill="#d75a33" />
          {[1276, 1306, 1430, 1460].flatMap((x, column) =>
            [344, 380].map((y, row) => (
              <rect key={`${x}-${y}`} className="loom-scene-ward" x={x} y={y} width="20" height="20" fill={WARM} style={{ animationDelay: `${-(column * 2 + row) * 1.3}s` }} />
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
          <rect x="330" y="436" width="5" height="6" rx="2" fill="#e5484d" />
          <Wheel x={362} />
          <Wheel x={462} />
        </g>

        {/* The person outside */}
        <g className="loom-scene-walker">
          <g className="loom-scene-bob">
            <Person />
          </g>
        </g>
      </g>
    </svg>
  );
}
