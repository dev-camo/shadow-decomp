export interface TreemapInput {
  size: number;
}

export interface TreemapRect {
  x: number;
  y: number;
  w: number;
  h: number;
}

export type LaidOutItem<T extends TreemapInput> = T & TreemapRect;

/**
 * Order-preserving recursive binary-split treemap layout.
 * Splits along the longer axis (with 2:1 default aspect) at the last index
 * before the cumulative size exceeds half of the current partition total.
 */
export function layoutTreemap<T extends TreemapInput>(
  items: readonly T[],
  aspect = 2.0,
): Array<LaidOutItem<T>> {
  const out: Array<LaidOutItem<T>> = [];

  function partition(
    start: number,
    end: number,
    x: number,
    y: number,
    w: number,
    h: number,
    total: number,
  ): void {
    const count = end - start;
    if (count <= 0 || total <= 0) return;
    if (count === 1) {
      out.push({ ...items[start], x, y, w, h });
      return;
    }

    const half = total / 2;
    let acc = 0;
    let mid = start + 1;
    let leftSum = items[start].size;

    for (let i = start; i < end - 1; i++) {
      const s = items[i].size;
      if (acc + s > half) {
        mid = Math.max(start + 1, i);
        leftSum = mid === start + 1 ? items[start].size : acc;
        break;
      }
      acc += s;
      mid = i + 1;
      leftSum = acc;
    }

    const rightSum = total - leftSum;
    const ratio = leftSum / total;

    if (w * aspect >= h) {
      const wl = w * ratio;
      partition(start, mid, x, y, wl, h, leftSum);
      partition(mid, end, x + wl, y, w - wl, h, rightSum);
    } else {
      const hl = h * ratio;
      partition(start, mid, x, y, w, hl, leftSum);
      partition(mid, end, x, y + hl, w, h - hl, rightSum);
    }
  }

  let grandTotal = 0;
  for (let i = 0; i < items.length; i++) {
    grandTotal += items[i].size;
  }
  partition(0, items.length, 0, 0, 1, 1, grandTotal);
  return out;
}

function hslToRgb(h: number, s: number, l: number): [number, number, number] {
  const sNorm = s / 100;
  const lNorm = l / 100;
  const c = (1 - Math.abs(2 * lNorm - 1)) * sNorm;
  const x = c * (1 - Math.abs(((h / 60) % 2) - 1));
  const m = lNorm - c / 2;
  let r = 0;
  let g = 0;
  let b = 0;
  if (h < 60) [r, g, b] = [c, x, 0];
  else if (h < 120) [r, g, b] = [x, c, 0];
  else if (h < 180) [r, g, b] = [0, c, x];
  else if (h < 240) [r, g, b] = [0, x, c];
  else if (h < 300) [r, g, b] = [x, 0, c];
  else [r, g, b] = [c, 0, x];
  return [(r + m) * 255, (g + m) * 255, (b + m) * 255];
}

const DARK_STOP0_START = hslToRgb(216, 14, 24);
const DARK_STOP0_END = hslToRgb(199, 95, 50);
const DARK_STOP1_START = hslToRgb(216, 15, 18);
const DARK_STOP1_END = hslToRgb(201, 90, 36);

const LIGHT_STOP0_START = hslToRgb(214, 28, 89);
const LIGHT_STOP0_END = hslToRgb(199, 92, 48);
const LIGHT_STOP1_START = hslToRgb(214, 24, 82);
const LIGHT_STOP1_END = hslToRgb(201, 88, 38);

function mixHex(
  c0: [number, number, number],
  c1: [number, number, number],
  t: number,
): string {
  const r = Math.trunc(c0[0] * (1 - t) + c1[0] * t);
  const g = Math.trunc(c0[1] * (1 - t) + c1[1] * t);
  const b = Math.trunc(c0[2] * (1 - t) + c1[2] * t);
  return `#${r.toString(16).padStart(2, "0")}${g.toString(16).padStart(2, "0")}${b.toString(16).padStart(2, "0")}`;
}

export function getUnitGradientStops(
  fuzzyMatchPercent: number,
  dark = true,
): [string, string] {
  if (fuzzyMatchPercent >= 100) {
    return ["#00d64f", "#048c3b"];
  }
  const t = Math.max(0, Math.min(100, fuzzyMatchPercent)) / 100;
  if (dark) {
    return [
      mixHex(DARK_STOP0_START, DARK_STOP0_END, t),
      mixHex(DARK_STOP1_START, DARK_STOP1_END, t),
    ];
  }
  return [
    mixHex(LIGHT_STOP0_START, LIGHT_STOP0_END, t),
    mixHex(LIGHT_STOP1_START, LIGHT_STOP1_END, t),
  ];
}

function fmtPct(v: number): string {
  return `${Number((v * 100).toFixed(6))}%`;
}

/**
 * Generates the static overview treemap SVG matching the visual style of
 * the existing README progress overview.
 */
export function renderOverviewSvg(
  units: ReadonlyArray<{ size: number; fuzzy: number }>,
  width: number,
  height: number,
): string {
  const laid = layoutTreemap(units, 2.0);
  const gradients: string[] = [];
  const rects: string[] = [];

  for (let i = 0; i < laid.length; i++) {
    const u = laid[i];
    const [stop0, stop1] = getUnitGradientStops(u.fuzzy);
    const cx = u.x + 0.4 * u.w;
    const cy = u.y + 0.4 * u.h;
    const fr = (u.w + u.h) * 0.1;
    const r = (u.w + u.h) * 0.5;
    gradients.push(
      `<radialGradient id="u-${i}" gradientUnits="userSpaceOnUse" cx="${fmtPct(cx)}" cy="${fmtPct(cy)}" fr="${fmtPct(fr)}" r="${fmtPct(r)}"><stop offset="0%" stop-color="${stop0}"/><stop offset="100%" stop-color="${stop1}"/></radialGradient>`,
    );
    rects.push(
      `<rect class="unit" width="${fmtPct(u.w)}" height="${fmtPct(u.h)}" x="${fmtPct(u.x)}" y="${fmtPct(u.y)}" fill="url(#u-${i})"/>`,
    );
  }

  return [
    `<?xml version="1.0" encoding="utf-8"?>`,
    `<svg xmlns="http://www.w3.org/2000/svg" version="1.1" viewBox="0 0 ${width} ${height}" width="${width}" height="${height}">`,
    `<style>.unit{stroke:#0b0f17;stroke-width:0.6}</style>`,
    `<defs>${gradients.join("")}</defs>`,
    `<rect width="${width}" height="${height}" fill="#0f141e"/>`,
    rects.join(""),
    `</svg>`,
  ].join("");
}
