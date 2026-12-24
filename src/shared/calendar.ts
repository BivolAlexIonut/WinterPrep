/** Sun, season, weather and temperature. Everything here is a pure function of
 *  (seed, time) so the host and every client agree without extra traffic. */
import { clamp, hash, lerp, noise, smooth } from './util.ts';

export const DAY = 600;          // real seconds per in-game day
export const START_T = 0.36;     // day 1, 08:38
export const SUN_DAY = 14.5;     // noon on day 15: the sun clears the mountains again
export const SEASON = 19;
export const JUL = 7;            // day 8 is julaften (yule eve)
export const TROLL_NIGHTS = [5, 8, 11];

export const dayOf = (t: number) => Math.floor(t) + 1;
export const hourOf = (t: number) => (t - Math.floor(t)) * 24;
/** noon sun altitude in degrees: 10 at the start, below the horizon from day 6 to 14 */
export const noonAlt = (t: number) => 1.5 + 8.5 * Math.cos(2 * Math.PI * t / SEASON);
export const sunAlt = (t: number) => noonAlt(t) - 21 * (1 - Math.cos((hourOf(t) - 12) / 24 * 2 * Math.PI));
/** 0 = deep night, 1 = full day. Civil twilight gives the blue hour of the polar night. */
export const daylight = (t: number) => smooth(-13, 3.5, sunAlt(t));
export const isNight = (t: number) => sunAlt(t) < -11;
export const isPolarNight = (t: number) => noonAlt(t) < 0;

export interface Weather { kind: Kind; snow: number; wind: number; cloud: number; fog: number; aurora: number; windDir: number }
export type Kind = 'clear' | 'cloudy' | 'snow' | 'blizzard' | 'fog';
const W: Record<Kind, number[]> = { // snow wind cloud fog
  clear: [0, .12, .05, 0], cloudy: [.05, .3, .8, .1], snow: [.45, .35, 1, .22], blizzard: [1, 1, 1, .75], fog: [.02, .04, .7, 1],
};
const SEG = 5; // weather segments per day
export function kindAt(seed: number, seg: number): Kind {
  if (seg <= 3) return seg < 2 ? 'clear' : 'snow';
  const d = seg / SEG;
  // guaranteed storms, always in the evening so the approach is readable
  for (const s of [2.7, 6.3, 9.7, 12.5]) if (Math.floor(s * SEG) === seg) return 'blizzard';
  if (Math.floor(7.7 * SEG) === seg || Math.floor(14.4 * SEG) === seg || Math.floor(14.6 * SEG) === seg) return 'clear';
  const r = hash(seg, 77, seed), storm = d > 4 ? .1 : .03;
  return r < storm ? 'blizzard' : r < .34 ? 'snow' : r < .5 ? 'cloudy' : r < .6 ? 'fog' : 'clear';
}
export function weatherAt(seed: number, t: number, force?: Kind | null): Weather {
  const s = t * SEG, i = Math.floor(s), k = smooth(.78, 1, s - i);
  const a = force || kindAt(seed, i), b = force || kindAt(seed, i + 1), A = W[a], B = W[b];
  const v = (j: number) => lerp(A[j], B[j], k), gust = noise(t * 220, 0, seed) * .12;
  const cloud = v(2), night = 1 - smooth(-9, -4, sunAlt(t));
  return { kind: k > .5 ? b : a, snow: v(0), wind: clamp(v(1) + gust * (.4 + v(1))), cloud, fog: v(3), windDir: noise(t * 1.3, 5, seed) * Math.PI * 1.4,
    aurora: clamp((1 - cloud * 1.4) * night) * (.35 + .65 * smooth(-.2, .5, noise(t * 5, 9, seed) + (isPolarNight(t) ? .35 : 0))) };
}
/** Hours until the next blizzard, or -1 when none is due within a day. */
export function stormIn(seed: number, t: number) {
  const s = Math.floor(t * SEG); if (kindAt(seed, s) === 'blizzard') return 0;
  for (let i = s + 1; i < s + 6; i++) if (kindAt(seed, i) === 'blizzard') return (i / SEG - t) * 24;
  return -1;
}
/** Outdoor air temperature in C before local effects. */
export function airTemp(seed: number, t: number, w: Weather, vardes = 0) {
  const season = -4 - 21 * (1 - Math.cos(2 * Math.PI * (t - .8) / SEASON)) / 2;
  const diurnal = 3.5 * Math.cos((hourOf(t) - 14) / 24 * 2 * Math.PI);
  const clearNight = (1 - w.cloud) * (1 - daylight(t)) * -4;
  return season + diurnal + clearNight - w.snow * 3 - (w.kind === 'blizzard' ? 4 * w.wind : 0) + vardes * 1.5;
}
