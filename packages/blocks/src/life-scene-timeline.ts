/**
 * The life scene's route and the CSS keyframes that play it. Everything that moves along the
 * route (the person, the car, the camera, doors and room lights) is generated from ROUTE, so the
 * story can be changed in one place. The loop ends where it starts, so it replays without a jump.
 */

export type Stop = "studio" | "work" | "home" | "hospital";

/** Door positions along the street, in scene units. */
export const DOORS: Record<Stop, number> = { studio: 300, work: 1000, home: 1700, hospital: 2400 };

/** Leave work, home, hospital, home, work, art studio, then back to work and round again. */
export const ROUTE: readonly Stop[] = ["work", "home", "hospital", "home", "work", "studio"];

/** Seconds per leg, and moments within a leg. */
const LEG = 8;
/**
 * Moments within a leg: out of the door, along the pavement to the car, in, the car turns if it
 * must, drives, parks, out, back along the pavement and in through the door.
 */
const AT = { appear: 0.3, atCar: 1.3, inCar: 1.5, go: 2.2, arrive: 4.7, outCar: 4.9, atDoor: 5.9, inside: 6.1 } as const;

/** The car parks this far right of a door; the camera centres between door and car. */
export const PARK = 110;
/** The person gets in and out here: beside the driver's door, behind the car from the viewer. */
const KERB = PARK - 24;
/** The pavement line the person walks on, in front of the buildings and behind the road. */
export const PAVEMENT = 482;
const CAR_CENTRE = 412;
const VIEW_CENTRE = 800;
const SPIN_PER_LEG = 1080;

export const LOOP = ROUTE.length * LEG;

type Frame = { t: number; css: string };

const legs = ROUTE.map((from, index) => {
  const to = ROUTE[(index + 1) % ROUTE.length] ?? from;
  return { index, from, to, a: DOORS[from], b: DOORS[to], t0: index * LEG, dir: Math.sign(DOORS[to] - DOORS[from]) || 1 };
});

const ease = "animation-timing-function: ease-in-out;";

function percent(t: number): string {
  return `${Number(((t / LOOP) * 100).toFixed(3))}%`;
}

function keyframes(name: string, frames: Frame[]): string {
  const sorted = [...frames].sort((left, right) => left.t - right.t);
  return `@keyframes ${name} {${sorted.map((frame) => `${percent(frame.t)}{${frame.css}}`).join("")}}`;
}

function rule(selector: string, name: string, timing = "linear"): string {
  return `${selector}{animation:${name} ${LOOP}s ${timing} infinite;}`;
}

const walkerAt = (x: number, dir: number, opacity: number) => `transform:translate(${x}px,${PAVEMENT}px) scale(${dir},1);opacity:${opacity};`;
const carAt = (x: number) => `transform:translateX(${x - CAR_CENTRE}px);`;
const cameraAt = (door: number) => `transform:translateX(${VIEW_CENTRE - (door + PARK / 2)}px);`;

function walkerFrames(): Frame[] {
  const frames = legs.flatMap(({ a, b, t0 }) => [
    { t: t0, css: walkerAt(a, 1, 0) },
    { t: t0 + AT.appear, css: walkerAt(a, 1, 1) },
    { t: t0 + AT.atCar, css: walkerAt(a + KERB, 1, 1) },
    { t: t0 + AT.inCar, css: walkerAt(a + KERB, 1, 0) },
    { t: t0 + AT.arrive, css: walkerAt(b + KERB, -1, 0) },
    { t: t0 + AT.outCar, css: walkerAt(b + KERB, -1, 1) },
    { t: t0 + AT.atDoor, css: walkerAt(b, -1, 1) },
    { t: t0 + AT.inside, css: walkerAt(b, -1, 0) },
  ]);
  return [...frames, { t: LOOP, css: walkerAt(DOORS[ROUTE[0] ?? "work"], 1, 0) }];
}

/** Holds still while parked, then eases from one parking spot to the next. */
function travelFrames(at: (door: number) => string): Frame[] {
  const frames = legs.flatMap(({ a, b, t0 }) => [
    { t: t0, css: at(a) },
    { t: t0 + AT.go, css: at(a) + ease },
    { t: t0 + AT.arrive, css: at(b) },
  ]);
  return [...frames, { t: LOOP, css: at(DOORS[ROUTE[0] ?? "work"]) }];
}

/** Once the person is in, the car turns to face the way it is about to drive. */
function flipFrames(): Frame[] {
  const facing = (dir: number) => `transform:scaleX(${dir});`;
  const frames = legs.flatMap(({ index, dir, t0 }) => {
    const before = legs[(index + legs.length - 1) % legs.length]?.dir ?? dir;
    return [
      { t: t0 + AT.inCar, css: facing(before) + ease },
      { t: t0 + AT.go, css: facing(dir) },
    ];
  });
  const last = legs[legs.length - 1]?.dir ?? 1;
  return [{ t: 0, css: facing(last) }, ...frames, { t: LOOP, css: facing(last) }];
}

/** Wheels turn only while driving. Each leg adds whole turns, so the loop restarts seamlessly. */
function wheelFrames(): Frame[] {
  const spin = (turns: number) => `transform:rotate(${turns}deg);`;
  const frames = legs.flatMap(({ index, t0 }) => [
    { t: t0, css: spin(index * SPIN_PER_LEG) },
    { t: t0 + AT.go, css: spin(index * SPIN_PER_LEG) + ease },
    { t: t0 + AT.arrive, css: spin((index + 1) * SPIN_PER_LEG) },
  ]);
  return [...frames, { t: LOOP, css: spin(legs.length * SPIN_PER_LEG) }];
}

type Interval = readonly [number, number];

/** Splits an interval that runs past the end of the loop into two. */
function wrap([start, end]: Interval): Interval[] {
  if (end <= LOOP) return [[start, end]];
  return [
    [start, LOOP],
    [0, end - LOOP],
  ];
}

/** Keyframes that switch between `off` and `on` during the given intervals, fading over `fade` seconds. */
function toggleFrames(intervals: Interval[], off: string, on: string, fadeTime: number): Frame[] {
  const parts = intervals.flatMap(wrap).sort((left, right) => left[0] - right[0]);
  const frames: Frame[] = [];
  for (const [start, end] of parts) {
    const fade = Math.min(fadeTime, (end - start) / 2);
    if (start === 0) frames.push({ t: 0, css: on });
    else frames.push({ t: start, css: off }, { t: start + fade, css: on });
    if (end === LOOP) frames.push({ t: LOOP, css: on });
    else frames.push({ t: end - fade, css: on }, { t: end, css: off });
  }
  if (!frames.some((frame) => frame.t === 0)) frames.unshift({ t: 0, css: off });
  if (!frames.some((frame) => frame.t === LOOP)) frames.push({ t: LOOP, css: off });
  return frames;
}

/** When the person is inside a building: from going in until coming out at the start of the next leg. */
function insideAt(stop: Stop): Interval[] {
  return legs.filter((leg) => leg.to === stop).map(({ t0 }) => [t0 + AT.inside, t0 + LEG + AT.appear] as const);
}

/** The moments the person passes through a building's door, going in or coming out. */
function doorwayAt(stop: Stop, before: number, after: number): Interval[] {
  return legs.flatMap(({ from, to, t0 }) => [
    ...(to === stop ? [[t0 + AT.atDoor - before, t0 + AT.inside + after] as const] : []),
    ...(from === stop ? [[t0 - before + (t0 === 0 ? before : 0), t0 + AT.appear + after] as const] : []),
  ]);
}

/** All of the scene's route-driven animation, as one stylesheet. */
export function timelineCss(): string {
  const toggles: [string, Interval[], string, string, number][] = [
    ["home-night", insideAt("home"), "opacity:0.84;", "opacity:0;", 0.6],
    ["home-person", insideAt("home"), "opacity:0;", "opacity:1;", 0.5],
    ["studio-night", insideAt("studio"), "opacity:0.84;", "opacity:0;", 0.6],
    ["studio-person", insideAt("studio"), "opacity:0;", "opacity:1;", 0.5],
    ["work-lit", insideAt("work"), "opacity:0.45;", "opacity:1;", 0.6],
    ["home-door", doorwayAt("home", 0, 0.2), "opacity:0;", "opacity:0.9;", 0.15],
    ["studio-door", doorwayAt("studio", 0, 0.2), "opacity:0;", "opacity:0.9;", 0.15],
    ["work-door", doorwayAt("work", 0, 0.2), "opacity:0;", "opacity:0.9;", 0.15],
    ["door-left", doorwayAt("hospital", 0.6, 0.5), "transform:translateX(0);", "transform:translateX(-22px);", 0.4],
    ["door-right", doorwayAt("hospital", 0.6, 0.5), "transform:translateX(0);", "transform:translateX(22px);", 0.4],
  ];
  const beam = toggleFrames(
    legs.map(({ t0 }) => [t0 + AT.inCar, t0 + AT.arrive] as const),
    "opacity:0;",
    "opacity:1;",
    0.25,
  );
  return [
    keyframes("loom-scene-walker", walkerFrames()),
    rule(".loom-scene-walker", "loom-scene-walker"),
    keyframes("loom-scene-camera", travelFrames(cameraAt)),
    rule(".loom-scene-camera", "loom-scene-camera"),
    keyframes("loom-scene-car", travelFrames(carAt)),
    rule(".loom-scene-car", "loom-scene-car"),
    keyframes("loom-scene-car-flip", flipFrames()),
    rule(".loom-scene-car-flip", "loom-scene-car-flip"),
    keyframes("loom-scene-wheel", wheelFrames()),
    rule(".loom-scene-wheel", "loom-scene-wheel"),
    keyframes("loom-scene-beam", beam),
    rule(".loom-scene-beam", "loom-scene-beam"),
    ...toggles.flatMap(([name, intervals, off, on, fade]) => [keyframes(`loom-scene-${name}`, toggleFrames(intervals, off, on, fade)), rule(`.loom-scene-${name}`, `loom-scene-${name}`)]),
  ].join("\n");
}
