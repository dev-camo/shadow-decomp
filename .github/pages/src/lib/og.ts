import { formatPercent } from "./format.ts";
import { getUnitGradientStops, layoutTreemap } from "./treemap.ts";
import type { Measures } from "./types.ts";

function escapeXml(text: string): string {
  return text
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#39;");
}

export interface OgCardOptions {
  projectName: string;
  repoLabel: string;
  versionLabel: string;
  measures: Measures;
  units: ReadonlyArray<{ size: number; fuzzy: number }>;
  faviconBase64?: string | null;
}

/**
 * Generates a 1200x630 OpenGraph SVG card matching the dashboard's
 * headline-first hierarchy, unified bold palette, and treemap style.
 */
export function renderOgCardSvg({
  projectName,
  repoLabel,
  versionLabel,
  measures,
  units,
  faviconBase64,
}: OgCardOptions): string {
  const W = 1200;
  const H = 630;

  const mapX = 48;
  const mapY = 178;
  const mapW = 1104;
  const mapH = 404;

  const laid = layoutTreemap(units, 2.0);
  const gradients: string[] = [];
  const rects: string[] = [];

  for (let i = 0; i < laid.length; i++) {
    const u = laid[i];
    const [s0, s1] = getUnitGradientStops(u.fuzzy, true);
    const rx = mapX + u.x * mapW;
    const ry = mapY + u.y * mapH;
    const rw = u.w * mapW;
    const rh = u.h * mapH;
    const cx = rx + 0.4 * rw;
    const cy = ry + 0.4 * rh;
    const fr = (rw + rh) * 0.1;
    const r = Math.max(0.5, (rw + rh) * 0.5);
    gradients.push(
      `<radialGradient id="og-u-${i}" gradientUnits="userSpaceOnUse" cx="${cx.toFixed(2)}" cy="${cy.toFixed(2)}" fr="${fr.toFixed(2)}" r="${r.toFixed(2)}"><stop offset="0%" stop-color="${s0}"/><stop offset="100%" stop-color="${s1}"/></radialGradient>`,
    );
    rects.push(
      `<rect x="${rx.toFixed(2)}" y="${ry.toFixed(2)}" width="${rw.toFixed(2)}" height="${rh.toFixed(2)}" fill="url(#og-u-${i})" stroke="#0b0f17" stroke-width="0.65"/>`,
    );
  }

  const matchedCode = formatPercent(measures.matched_code_percent);
  const linkedCode = formatPercent(measures.complete_code_percent);
  const matchedData = formatPercent(measures.matched_data_percent);
  const matchedFns = formatPercent(measures.matched_functions_percent);

  const fontSans = "DejaVu Sans,Liberation Sans,Noto Sans,sans-serif";
  const fontMono = "DejaVu Sans Mono,Liberation Mono,monospace";

  return [
    `<?xml version="1.0" encoding="utf-8"?>`,
    `<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" viewBox="0 0 ${W} ${H}">`,
    `<defs>`,
    `<linearGradient id="og-bg" x1="0" y1="0" x2="1" y2="1"><stop offset="0%" stop-color="#0b0f17"/><stop offset="100%" stop-color="#111827"/></linearGradient>`,
    `<clipPath id="icon-clip"><rect x="48" y="42" width="84" height="84" rx="16"/></clipPath>`,
    `<clipPath id="map-clip"><rect x="${mapX}" y="${mapY}" width="${mapW}" height="${mapH}" rx="12"/></clipPath>`,
    ...gradients,
    `</defs>`,
    `<rect width="${W}" height="${H}" fill="url(#og-bg)"/>`,
    `<rect x="16" y="16" width="${W - 32}" height="${H - 32}" rx="20" fill="none" stroke="#1e293b" stroke-width="2"/>`,
    faviconBase64
      ? `<image x="48" y="42" width="84" height="84" href="data:image/png;base64,${faviconBase64}" clip-path="url(#icon-clip)"/>`
      : "",
    `<text x="152" y="76" fill="#f8fafc" font-family="${fontSans}" font-size="33" font-weight="700">${escapeXml(projectName)}</text>`,
    `<text x="152" y="108" fill="#10b981" font-family="${fontMono}" font-size="19" font-weight="700">${escapeXml(matchedCode)}<tspan dx="6" fill="#cbd5e1" font-family="${fontSans}" font-weight="400">matched  ·  </tspan><tspan fill="#f8fafc" font-family="${fontMono}" font-weight="700">${escapeXml(linkedCode)}</tspan><tspan dx="6" fill="#94a3b8" font-family="${fontSans}" font-weight="400">linked</tspan></text>`,
    `<text x="152" y="135" fill="#94a3b8" font-family="${fontMono}" font-size="14">${escapeXml(repoLabel)} · GameCube · ${escapeXml(versionLabel)}</text>`,

    // Right-aligned stat pills matching unified palette
    `<rect x="706" y="44" width="142" height="84" rx="12" fill="#121824" stroke="#1e293b" stroke-width="1.5"/>`,
    `<text x="722" y="71" fill="#94a3b8" font-family="${fontSans}" font-size="12" font-weight="600">MATCHED CODE</text>`,
    `<text x="722" y="109" fill="#10b981" font-family="${fontMono}" font-size="25" font-weight="700">${escapeXml(matchedCode)}</text>`,

    `<rect x="860" y="44" width="140" height="84" rx="12" fill="#121824" stroke="#1e293b" stroke-width="1.5"/>`,
    `<text x="876" y="71" fill="#94a3b8" font-family="${fontSans}" font-size="12" font-weight="600">MATCHED DATA</text>`,
    `<text x="876" y="109" fill="#0ea5e9" font-family="${fontMono}" font-size="25" font-weight="700">${escapeXml(matchedData)}</text>`,

    `<rect x="1012" y="44" width="140" height="84" rx="12" fill="#121824" stroke="#1e293b" stroke-width="1.5"/>`,
    `<text x="1028" y="71" fill="#94a3b8" font-family="${fontSans}" font-size="12" font-weight="600">FUNCTIONS</text>`,
    `<text x="1028" y="109" fill="#8b5cf6" font-family="${fontMono}" font-size="25" font-weight="700">${escapeXml(matchedFns)}</text>`,

    // Treemap frame
    `<rect x="${mapX}" y="${mapY}" width="${mapW}" height="${mapH}" rx="12" fill="#0f141e" stroke="#334155" stroke-width="1.5"/>`,
    `<g clip-path="url(#map-clip)">`,
    ...rects,
    `</g>`,
    `<rect x="${mapX}" y="${mapY}" width="${mapW}" height="${mapH}" rx="12" fill="none" stroke="#334155" stroke-width="1.5"/>`,
    `</svg>`,
  ].join("");
}
