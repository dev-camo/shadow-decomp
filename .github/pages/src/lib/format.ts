import type { Measures, RawMeasures } from "./types.ts";

const BYTE_UNITS = ["B", "kB", "MB", "GB", "TB"] as const;

export function formatPercent(value: number): string {
  if (!Number.isFinite(value) || value <= 0) return "0.00%";
  if (value >= 100) return "100.00%";
  const clamped = Math.min(Math.max(value, 0.01), 99.99);
  return `${clamped.toFixed(2)}%`;
}

export function formatBytes(bytes: number): string {
  if (!Number.isFinite(bytes) || bytes <= 0) return "0 B";
  let value = bytes;
  let unitIdx = 0;
  while (value >= 1000 && unitIdx < BYTE_UNITS.length - 1) {
    value /= 1000;
    unitIdx += 1;
  }
  return unitIdx === 0
    ? `${Math.round(value)} B`
    : `${value.toFixed(2)} ${BYTE_UNITS[unitIdx]}`;
}

export function formatInt(value: number): string {
  return Math.round(value).toLocaleString("en-US");
}

export function formatShortDate(iso: string): string {
  const d = new Date(iso);
  if (Number.isNaN(d.getTime())) return iso;
  return d.toLocaleDateString("en-US", {
    year: "numeric",
    month: "short",
    day: "numeric",
  });
}

export function formatDateTime(iso: string): string {
  const d = new Date(iso);
  if (Number.isNaN(d.getTime())) return iso;
  return d.toLocaleString("en-US", {
    year: "numeric",
    month: "short",
    day: "numeric",
    hour: "2-digit",
    minute: "2-digit",
    timeZoneName: "short",
  });
}

export function normalizeMeasures(raw?: RawMeasures): Measures {
  const totalUnits = Number(raw?.total_units ?? 0);
  const completeUnits = Number(raw?.complete_units ?? 0);
  return {
    fuzzy_match_percent: Number(raw?.fuzzy_match_percent ?? 0),
    total_code: Number(raw?.total_code ?? 0),
    matched_code: Number(raw?.matched_code ?? 0),
    matched_code_percent: Number(raw?.matched_code_percent ?? 0),
    total_data: Number(raw?.total_data ?? 0),
    matched_data: Number(raw?.matched_data ?? 0),
    matched_data_percent: Number(raw?.matched_data_percent ?? 0),
    total_functions: Number(raw?.total_functions ?? 0),
    matched_functions: Number(raw?.matched_functions ?? 0),
    matched_functions_percent: Number(raw?.matched_functions_percent ?? 0),
    complete_code: Number(raw?.complete_code ?? 0),
    complete_code_percent: Number(raw?.complete_code_percent ?? 0),
    complete_data: Number(raw?.complete_data ?? 0),
    complete_data_percent: Number(raw?.complete_data_percent ?? 0),
    total_units: totalUnits,
    complete_units: completeUnits,
    complete_units_percent:
      totalUnits > 0 ? (completeUnits / totalUnits) * 100 : 0,
  };
}

/**
 * Safely gets a measure value, returning default if the measure is not found
 * or the value is not a valid number.
 */
function safeGetValue<T>(obj: T, key: keyof T, defaultValue: T): T {
  const value = (obj as any)[key];
  return value !== undefined && value !== null ? value : defaultValue;
}

export function formatMeasureBadgeValue(measures: Measures, measure: string): string {
  switch (measure) {
    case "code":
    case "matched_code_percent":
      return formatPercent(measures.matched_code_percent);
    case "data":
    case "matched_data_percent":
      return formatPercent(measures.matched_data_percent);
    case "fuzzy_match_percent":
      return formatPercent(measures.fuzzy_match_percent);
    case "matched_functions_percent":
      return formatPercent(measures.matched_functions_percent);
    case "complete_code_percent":
      return formatPercent(measures.complete_code_percent);
    case "complete_data_percent":
      return formatPercent(measures.complete_data_percent);
    case "complete_units_percent":
      return formatPercent(measures.complete_units_percent);
    case "matched_code_bytes":
      return `${measures.matched_code} B`;
    case "matched_code_size":
      return formatBytes(measures.matched_code);
    case "matched_data_bytes":
      return `${measures.matched_data} B`;
    case "matched_data_size":
      return formatBytes(measures.matched_data);
    case "complete_code_bytes":
      return `${measures.complete_code} B`;
    case "complete_code_size":
      return formatBytes(measures.complete_code);
    case "complete_data_bytes":
      return `${measures.complete_data} B`;
    case "complete_data_size":
      return formatBytes(measures.complete_data);
    case "matched_functions":
      return `${measures.matched_functions}`;
    case "complete_units":
      return `${measures.complete_units}`;
    case "undefined_measure":
      return "0.00%";
    default:
      // Fallback to code percent if the measure is unknown
      // This prevents silent failures when new badge measures are added
      return formatPercent(measures.matched_code_percent);
  }
}
