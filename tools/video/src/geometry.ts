// Coordinates of the breadboard and the Uno on a 1080x1920 canvas, plus automatic wire routing.
import type { Part, Wire } from "./spec";

export type Pt = [number, number];

export const STEP = 27.5;                                 // breadboard pitch (2.54 mm) in pixels
export const COLS = 30;
export const colX = (c: number) => 125 + (c - 1) * STEP;
export const ROW_Y: Record<string, number> = {
  a: 1100, b: 1130, c: 1160, d: 1190, e: 1220,           // top half
  f: 1300, g: 1330, h: 1360, i: 1390, j: 1420,           // bottom half (after the trench)
};
export const RAIL_Y = { "+": 1010, "-": 1040 };
export const BOTTOM_RAIL_Y = { "-": 1480, "+": 1510 };   // under row j, mirrored: + is the outer one
export const BOARD = { x: 100, y: 975, w: 880, h: 560 };
export const UNO = { x: 140, y: 260, w: 800, h: 500 };

// Uno headers: [first pin x, y, pin names left to right]
export const HEADERS: [number, number, string[]][] = [
  [400, 292, ["SCL", "SDA", "AREF", "GND_TOP", "D13", "D12", "D11", "D10", "D9", "D8"]],
  [720, 292, ["D7", "D6", "D5", "D4", "D3", "D2", "D1", "D0"]],
  [300, 728, ["NC", "IOREF", "RESET", "3V3", "5V", "GND", "GND2", "VIN"]],
  [600, 728, ["A0", "A1", "A2", "A3", "A4", "A5"]],
];
export const PINS: Record<string, Pt> = {};
for (const [x0, y, names] of HEADERS) names.forEach((n, i) => (PINS[n] = [x0 + i * 30, y]));

export const isUnoPin = (n: string) => n in PINS;
export const isTopPin = (n: string) => isUnoPin(n) && PINS[n][1] < 500;

// ---------- Modules (off-breadboard boxes in a row under the breadboard) ----------
export const MOD_Y = 1615;            // top edge of every module = y of its pins
export const MOD_H = 135;
export const MOD_PIN_STEP = 30;
type ModulePart = Extract<Part, { type: "module" }>;
const MODULES = new Map<string, ModulePart>();
export function setModules(parts: Part[]) {
  MODULES.clear();
  for (const p of parts) if (p.type === "module") MODULES.set(p.id, p);
}
export const hasModules = () => MODULES.size > 0;
export const moduleWidth = (m: ModulePart) => Math.max(120, m.pins.length * MOD_PIN_STEP + 22);
export const modulePinX = (m: ModulePart, i: number) => m.x + 26 + i * MOD_PIN_STEP;
export const isModulePin = (n: string) => /^[\w-]+\./.test(n) && MODULES.has(n.slice(0, n.indexOf(".")));

export function pt(n: string): Pt {
  if (PINS[n]) return PINS[n];
  const dot = n.indexOf(".");
  if (dot > 0) {
    const m = MODULES.get(n.slice(0, dot));
    if (!m) throw new Error(`Unknown module in "${n}"`);
    const i = m.pins.indexOf(n.slice(dot + 1));
    if (i < 0) throw new Error(`Module "${m.id}" has no pin "${n.slice(dot + 1)}" (pins: ${m.pins.join(" ")})`);
    return [modulePinX(m, i), MOD_Y];
  }
  const br = /^B([+\-])(\d{1,2})$/.exec(n);
  if (br) {
    const c = Number(br[2]);
    if (c < 1 || c > COLS) throw new Error(`Column out of range in "${n}" (1..${COLS})`);
    return [colX(c), BOTTOM_RAIL_Y[br[1] as "+" | "-"]];
  }
  const m = /^([a-j+\-])(\d{1,2})$/.exec(n);
  if (!m) throw new Error(`Unknown hole or pin "${n}"`);
  const c = Number(m[2]);
  if (c < 1 || c > COLS) throw new Error(`Column out of range in "${n}" (1..${COLS})`);
  const y = m[1] === "+" || m[1] === "-" ? RAIL_Y[m[1]] : ROW_Y[m[1]];
  return [colX(c), y];
}

// ---------- Routing ----------
// Wires from the Uno: down (or up and around the side) to a horizontal "lane" between
// the Uno and the breadboard, across to the target column, then down into the hole.
// Lanes are assigned by trying every order and keeping the one with the fewest crossings.

const LANE0 = 795, LANE_STEP = 22;
type Seg = [number, number, number, number];

function unoPath(w: Wire, lane: number, topIdx: number): Pt[] {
  const [px, py] = pt(w.from);
  const [tx, ty] = pt(w.to);
  const ly = LANE0 + lane * LANE_STEP;
  if (!isTopPin(w.from)) return [[px, py], [px, ly], [tx, ly], [tx, ty]];
  const up = 225 - topIdx * 18;
  const side = tx >= 540 ? 1005 + topIdx * 16 : 75 - topIdx * 16;
  return [[px, py], [px, up], [side, up], [side, ly], [tx, ly], [tx, ty]];
}

function segs(p: Pt[]): Seg[] {
  const s: Seg[] = [];
  for (let i = 1; i < p.length; i++) s.push([p[i - 1][0], p[i - 1][1], p[i][0], p[i][1]]);
  return s;
}

function crosses(a: Seg, b: Seg): boolean {
  const aH = a[1] === a[3], bH = b[1] === b[3];
  if (aH === bH) return false;
  const [h, v] = aH ? [a, b] : [b, a];
  const x = v[0], y = h[1];
  const inH = x > Math.min(h[0], h[2]) && x < Math.max(h[0], h[2]);
  const inV = y > Math.min(v[1], v[3]) && y < Math.max(v[1], v[3]);
  return inH && inV;
}

function countCrossings(paths: Pt[][]): number {
  let n = 0;
  const all = paths.map(segs);
  for (let i = 0; i < all.length; i++)
    for (let j = i + 1; j < all.length; j++)
      for (const a of all[i]) for (const b of all[j]) if (crosses(a, b)) n++;
  return n;
}

function* permutations(n: number): Generator<number[]> {
  const a = [...Array(n).keys()];
  const c = Array(n).fill(0);
  yield a.slice();
  let i = 0;
  while (i < n) {
    if (c[i] < i) {
      const k = i % 2 ? c[i] : 0;
      [a[i], a[k]] = [a[k], a[i]];
      yield a.slice();
      c[i]++; i = 0;
    } else { c[i] = 0; i++; }
  }
}

// Wires to a module pin: through a "module lane" between the breadboard and the modules.
// From the Uno they go around the side of the breadboard (outside the side used by the
// breadboard wires), then along the lane, then down to the pin.
const MLANE0 = 1550, MLANE_STEP = 9, MLANES = 6;

function modulePath(w: Wire, lane: number, sideIdx: number, upIdx: number): Pt[] {
  // a = the module end, b = the other end
  const [aName, bName] = isModulePin(w.to) ? [w.to, w.from] : [w.from, w.to];
  const [ax, ay] = pt(aName), [bx, by] = pt(bName);
  const ly = MLANE0 + (lane % MLANES) * MLANE_STEP;
  let p: Pt[];
  if (isUnoPin(bName)) {
    const side = ax >= 540 ? 1045 + sideIdx * 11 : 35 - sideIdx * 11;
    if (isTopPin(bName)) {
      const up = 225 - upIdx * 18;
      p = [[bx, by], [bx, up], [side, up], [side, ly], [ax, ly], [ax, ay]];
    } else {
      const down = 772 + sideIdx * 6;
      p = [[bx, by], [bx, down], [side, down], [side, ly], [ax, ly], [ax, ay]];
    }
  } else if (Math.abs(ax - bx) < 2) {
    p = [[bx, by], [ax, ay]];                                   // straight down from a rail hole
  } else {
    p = [[bx, by], [bx, ly], [ax, ly], [ax, ay]];
  }
  return aName === w.to ? p : p.slice().reverse();
}

export function routeAll(wires: Wire[]): Pt[][] {
  const out: Pt[][] = wires.map((w) => [pt(w.from), pt(w.to)]);   // jumpers: straight
  const toModule = (w: Wire) => isModulePin(w.from) || isModulePin(w.to);
  const uno = wires.map((w, i) => (isUnoPin(w.from) && !toModule(w) ? i : -1)).filter((i) => i >= 0);
  const topIdx: Record<number, number> = {};
  uno.filter((i) => isTopPin(wires[i].from)).forEach((i, k) => (topIdx[i] = k));

  let best: Pt[][] = [], bestScore = Infinity;
  const tryOrder = (order: number[]) => {
    const paths = uno.map((wi, k) => unoPath(wires[wi], order[k], topIdx[wi] ?? 0));
    const score = countCrossings(paths);
    if (score < bestScore) { bestScore = score; best = paths; }
  };
  if (uno.length <= 7) for (const p of permutations(uno.length)) { tryOrder(p); if (bestScore === 0) break; }
  else tryOrder(uno.map((_, k) => k));
  uno.forEach((wi, k) => (out[wi] = best[k]));

  // Module wires: lanes in order, Uno ones get their own side offset and their own "up" row.
  let lane = 0, side = 0, up = Object.keys(topIdx).length;
  wires.forEach((w, i) => {
    if (!toModule(w)) return;
    const other = isModulePin(w.to) ? w.from : w.to;
    const fromUno = isUnoPin(other);
    out[i] = modulePath(w, lane++, fromUno ? side++ : 0, fromUno && isTopPin(other) ? up++ : 0);
  });
  return out;
}

export const pathD = (p: Pt[]) => "M" + p.map((q) => q.join(" ")).join(" L");
export const pathLen = (p: Pt[]) =>
  p.slice(1).reduce((s, q, i) => s + Math.hypot(q[0] - p[i][0], q[1] - p[i][1]), 0);
