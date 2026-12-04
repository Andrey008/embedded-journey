// Wiring description written by Claude for each lesson step: projects/NN-name/steps/stepN.wiring.json
//
// Hole names:
//   breadboard   "a1".."j30"   (row letter + column number)
//   power rails  "+1".."+30", "-1".."-30"  (top rails: 5 V logic from the Uno)
//                "B+1".."B+30", "B-1".."B-30"  (bottom rails: motor power from a bench PSU / batteries)
//   Uno pins     "5V", "3V3", "GND", "VIN", "A0".."A5", "D0".."D13"
//   module pins  "<module id>.<pin>", e.g. "ibt.RPWM", "psu.+" (modules sit in a row under the breadboard)

export type WireColor = "red" | "black" | "yellow" | "orange" | "green" | "blue" | "white" | "purple" | "brown";
export type LedColor = "red" | "green" | "yellow" | "blue" | "white";

export type Part =
  | { id: string; type: "resistor"; from: string; to: string; label: string }
  | { id: string; type: "led"; anode: string; cathode: string; color?: LedColor; label?: string }
  | { id: string; type: "potentiometer"; legs: [string, string, string]; label?: string }
  | { id: string; type: "photoresistor"; legs: [string, string]; label?: string }
  | { id: string; type: "button"; legs: [string, string]; label?: string }
  | { id: string; type: "generic"; legs: string[]; label: string }
  | { id: string; type: "capacitor"; plus: string; minus: string; label?: string }   // electrolytic, stripe = minus
  // Off-breadboard module (driver board, sensor, PSU, motor): a box under the breadboard, pins on its top edge.
  // x = left edge on the 1080 px canvas; width follows the number of pins. kind picks the look.
  | { id: string; type: "module"; x: number; pins: string[]; label: string; kind?: ModuleKind };

export type ModuleKind = "board" | "psu" | "motor" | "sensor";

export type Wire = { from: string; to: string; color: WireColor; caption: string };

export type Live = {
  driver: string;      // part id that changes: potentiometer / photoresistor / button
  outputs: string[];   // LED ids whose brightness follows the reading
  readout: string;     // template: {raw} 0..1023, {pwm} 0..255, {volts} 0.00..5.00
};

export type Spec = {
  title: string;
  board: "uno";
  parts: Part[];
  wires: Wire[];
  live?: Live;
};

export type Platform = "arduino" | "esp32" | "stm32" | "rpi";
export type Cover = { badge: string; words: string; platform: Platform; brand?: string };

export type Props = { spec: Spec; cover: Cover };

export const PLATFORM_COLORS: Record<Platform, { bg: string; fg: string }> = {
  arduino: { bg: "#00979d", fg: "#ffffff" },
  esp32: { bg: "#e7352c", fg: "#ffffff" },
  stm32: { bg: "#3cb4e6", fg: "#03234b" },
  rpi: { bg: "#c51a4a", fg: "#ffffff" },
};

export const WIRE_COLORS: Record<WireColor, string> = {
  red: "#e5484d", black: "#1b1f23", yellow: "#f5c518", orange: "#f08a24",
  green: "#30a46c", blue: "#3b82f6", white: "#e8e8e8", purple: "#8e4ec6", brown: "#9a6234",
};

export const LED_COLORS: Record<LedColor, string> = {
  red: "#ff3b30", green: "#34c759", yellow: "#ffcc00", blue: "#0a84ff", white: "#f2f2f2",
};

// Timeline (seconds). Every frame is a pure function of t.
export function timings(spec: Spec) {
  const PARTS0 = 1.2, PD = 0.3;
  const W0 = PARTS0 + spec.parts.length * PD + 0.3;
  const WD = Math.min(0.45, 6 / Math.max(1, spec.wires.length));   // many wires: all of them within ~6 s
  const LIVE = W0 + spec.wires.length * WD + 0.3;
  const END = LIVE + (spec.live ? 4.2 : 2.0);   // live: 2.2 s sweep to max + 2.0 s hold (last 0.5 s is the crossfade)
  return { PARTS0, PD, W0, WD, LIVE, END };
}
