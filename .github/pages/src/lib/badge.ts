/**
 * Pure-TypeScript SVG status badge generator (zero native font dependencies).
 * Uses Verdana 11px glyph advance widths for crisp README badges.
 */

const VERDANA_11_WIDTHS: Record<string, number> = {
  " ": 3.9,
  "!": 4.3,
  '"': 5.1,
  "#": 9.0,
  $: 7.0,
  "%": 11.8,
  "&": 8.0,
  "'": 3.0,
  "(": 5.0,
  ")": 5.0,
  "*": 7.0,
  "+": 9.0,
  ",": 4.0,
  "-": 5.0,
  ".": 4.0,
  "/": 5.0,
  "0": 7.0,
  "1": 7.0,
  "2": 7.0,
  "3": 7.0,
  "4": 7.0,
  "5": 7.0,
  "6": 7.0,
  "7": 7.0,
  "8": 7.0,
  "9": 7.0,
  ":": 5.0,
  ";": 5.0,
  "<": 9.0,
  "=": 9.0,
  ">": 9.0,
  "?": 6.0,
  "@": 11.0,
  A: 7.5,
  B: 7.5,
  C: 7.7,
  D: 8.5,
  E: 7.0,
  F: 6.3,
  G: 8.5,
  H: 8.3,
  I: 4.6,
  J: 5.0,
  K: 7.6,
  L: 6.1,
  M: 9.3,
  N: 8.2,
  O: 8.6,
  P: 6.6,
  Q: 8.6,
  R: 7.6,
  S: 7.5,
  T: 6.8,
  U: 8.0,
  V: 7.5,
  W: 10.9,
  X: 7.5,
  Y: 6.8,
  Z: 7.5,
  a: 6.6,
  b: 6.8,
  c: 5.7,
  d: 6.8,
  e: 6.5,
  f: 3.9,
  g: 6.8,
  h: 7.0,
  i: 3.0,
  j: 3.8,
  k: 6.5,
  l: 3.0,
  m: 10.7,
  n: 7.0,
  o: 6.7,
  p: 6.8,
  q: 6.8,
  r: 4.7,
  s: 5.7,
  t: 4.3,
  u: 7.0,
  v: 6.5,
  w: 9.0,
  x: 6.5,
  y: 6.5,
  z: 5.8,
};

function measureTextWidth(text: string): number {
  let width = 0;
  for (const ch of text) {
    width += VERDANA_11_WIDTHS[ch] ?? 6.8;
  }
  return Math.ceil(width);
}

function escapeXml(text: string): string {
  return text
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#39;");
}

export interface BadgeOptions {
  label: string;
  value: string;
  color: string;
  labelColor?: string;
}

export function renderBadgeSvg({
  label,
  value,
  color,
  labelColor = "#334155",
}: BadgeOptions): string {
  const padX = 12;
  const labelTextW = measureTextWidth(label);
  const valueTextW = measureTextWidth(value);
  const leftW = labelTextW + padX;
  const rightW = valueTextW + padX;
  const totalW = leftW + rightW;

  const escLabel = escapeXml(label);
  const escValue = escapeXml(value);
  const aria = `${escLabel}: ${escValue}`;

  const leftCenter = Math.round((leftW / 2) * 10);
  const rightCenter = Math.round((leftW + rightW / 2) * 10);

  return [
    `<svg xmlns="http://www.w3.org/2000/svg" width="${totalW}" height="20" role="img" aria-label="${aria}">`,
    `<title>${aria}</title>`,
    `<linearGradient id="bg" x2="0" y2="100%"><stop offset="0" stop-color="#fff" stop-opacity=".08"/><stop offset="1" stop-opacity=".12"/></linearGradient>`,
    `<clipPath id="clip"><rect width="${totalW}" height="20" rx="4" fill="#fff"/></clipPath>`,
    `<g clip-path="url(#clip)">`,
    `<rect width="${leftW}" height="20" fill="${escapeXml(labelColor)}"/>`,
    `<rect x="${leftW}" width="${rightW}" height="20" fill="${escapeXml(color)}"/>`,
    `<rect width="${totalW}" height="20" fill="url(#bg)"/>`,
    `</g>`,
    `<g fill="#fff" text-anchor="middle" font-family="Verdana,Geneva,DejaVu Sans,sans-serif" text-rendering="geometricPrecision" font-size="110">`,
    `<text aria-hidden="true" x="${leftCenter}" y="150" fill="#010101" fill-opacity=".3" transform="scale(.1)" textLength="${labelTextW * 10}">${escLabel}</text>`,
    `<text x="${leftCenter}" y="140" transform="scale(.1)" fill="#fff" textLength="${labelTextW * 10}">${escLabel}</text>`,
    `<text aria-hidden="true" x="${rightCenter}" y="150" fill="#010101" fill-opacity=".3" transform="scale(.1)" textLength="${valueTextW * 10}">${escValue}</text>`,
    `<text x="${rightCenter}" y="140" transform="scale(.1)" fill="#fff" textLength="${valueTextW * 10}">${escValue}</text>`,
    `</g>`,
    `</svg>`,
  ].join("");
}
