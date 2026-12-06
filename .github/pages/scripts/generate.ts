import { Resvg } from "@resvg/resvg-js";
import { execSync } from "node:child_process";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { renderBadgeSvg } from "../src/lib/badge.ts";
import { formatMeasureBadgeValue, normalizeMeasures } from "../src/lib/format.ts";
import { renderOgCardSvg } from "../src/lib/og.ts";
import { renderOverviewSvg } from "../src/lib/treemap.ts";
import type {
  CategorySummary,
  CommitInfo,
  FunctionTuple,
  HistoryEntry,
  ProjectConfig,
  RawReport,
  SiteManifest,
  UnitEntry,
  UnitFunctionsMap,
  VersionSummary,
} from "../src/lib/types.ts";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const PAGES_ROOT = path.resolve(__dirname, "..");

interface CliArgs {
  reportsDir: string;
  outDir: string;
  commitSha?: string;
  commitMessage?: string;
  commitTimestamp?: string;
  liveBaseUrl?: string;
}

function parseArgs(argv: string[]): CliArgs {
  const args: CliArgs = {
    reportsDir: path.resolve(PAGES_ROOT, "..", "..", "build"),
    outDir: path.resolve(PAGES_ROOT, "public"),
  };

  for (let i = 0; i < argv.length; i++) {
    const flag = argv[i];
    const next = argv[i + 1];
    if (!next) continue;
    switch (flag) {
      case "--reports-dir":
        args.reportsDir = path.resolve(next);
        i++;
        break;
      case "--out-dir":
        args.outDir = path.resolve(next);
        i++;
        break;
      case "--commit-sha":
        args.commitSha = next;
        i++;
        break;
      case "--commit-message":
        args.commitMessage = next;
        i++;
        break;
      case "--commit-timestamp":
        args.commitTimestamp = next;
        i++;
        break;
      case "--live-base-url":
        args.liveBaseUrl = next.replace(/\/+$/, "");
        i++;
        break;
    }
  }
  return args;
}

function gitFallback(cmd: string, fallback: string): string {
  try {
    return execSync(cmd, { cwd: path.resolve(PAGES_ROOT, "..", ".."), encoding: "utf8" }).trim();
  } catch {
    return fallback;
  }
}

function resolveReportPath(
  reportsDir: string,
  versionId: string,
  isDefault: boolean,
): string | null {
  const candidates = [
    path.join(reportsDir, `${versionId}_report`, "report.json"),
    path.join(reportsDir, versionId, "report.json"),
    path.join(reportsDir, `report_${versionId}.json`),
    ...(isDefault ? [path.join(reportsDir, "report.json")] : []),
  ];
  for (const candidate of candidates) {
    if (fs.existsSync(candidate)) return candidate;
  }
  return null;
}

async function fetchRemoteHistory(url: string): Promise<HistoryEntry[]> {
  try {
    const res = await fetch(url, { headers: { Accept: "application/json" } });
    if (!res.ok) return [];
    const parsed = (await res.json()) as unknown;
    if (!Array.isArray(parsed)) return [];
    return (parsed as HistoryEntry[]).map((e) => ({
      timestamp: e.timestamp,
      commit_sha: e.commit_sha,
      commit_message: (e.commit_message || "").split(/\r?\n/)[0].trim(),
      measures: e.measures,
    }));
  } catch {
    return [];
  }
}

async function fetchLiveHistory(
  liveBaseUrl: string | undefined,
  versionId: string,
): Promise<HistoryEntry[]> {
  if (!liveBaseUrl) return [];
  return fetchRemoteHistory(`${liveBaseUrl}/data/${versionId}/history.json`);
}

async function fetchSeedHistory(
  template: string | undefined,
  versionId: string,
): Promise<HistoryEntry[]> {
  if (!template) return [];
  const url = template.replace(/\{version\}/g, encodeURIComponent(versionId));
  console.log(`[generate] Seeding ${versionId} history from ${url}`);
  return fetchRemoteHistory(url);
}

function mergeHistory(
  seed: HistoryEntry[],
  live: HistoryEntry[],
  current: HistoryEntry,
): HistoryEntry[] {
  const bySha = new Map<string, HistoryEntry>();
  for (const entry of seed) {
    if (entry.commit_sha) bySha.set(entry.commit_sha, entry);
  }
  for (const entry of live) {
    if (entry.commit_sha) bySha.set(entry.commit_sha, entry);
  }
  if (current.commit_sha) {
    bySha.set(current.commit_sha, current);
  }
  return Array.from(bySha.values()).sort(
    (a, b) => Date.parse(b.timestamp) - Date.parse(a.timestamp),
  );
}

function writeJson(filePath: string, data: unknown): void {
  fs.mkdirSync(path.dirname(filePath), { recursive: true });
  fs.writeFileSync(filePath, JSON.stringify(data));
}

function writeText(filePath: string, content: string): void {
  fs.mkdirSync(path.dirname(filePath), { recursive: true });
  fs.writeFileSync(filePath, content, "utf8");
}

async function main(): Promise<void> {
  const args = parseArgs(process.argv.slice(2));
  const configPath = path.join(PAGES_ROOT, "project.config.json");
  const config = JSON.parse(fs.readFileSync(configPath, "utf8")) as ProjectConfig;

  const commit: CommitInfo = {
    sha: args.commitSha || gitFallback("git rev-parse HEAD", "0000000"),
    message: (
      args.commitMessage || gitFallback("git log -1 --format=%s", "Manual build")
    )
      .split(/\r?\n/)[0]
      .trim(),
    timestamp:
      args.commitTimestamp ||
      gitFallback("git log -1 --format=%cI", new Date().toISOString()),
  };

  const dataOut = path.join(args.outDir, "data");
  const svgOut = path.join(args.outDir, "svg");
  fs.rmSync(dataOut, { recursive: true, force: true });
  fs.rmSync(svgOut, { recursive: true, force: true });

  const faviconPath = path.join(PAGES_ROOT, "public", "favicon.png");
  const faviconBase64 = fs.existsSync(faviconPath)
    ? fs.readFileSync(faviconPath).toString("base64")
    : null;

  const availableVersions: string[] = [];

  for (const version of config.versions) {
    const isDefault = version.id === config.defaultVersion;
    const reportPath = resolveReportPath(args.reportsDir, version.id, isDefault);
    if (!reportPath) {
      console.warn(`[generate] Skipping ${version.id}: no report.json found in ${args.reportsDir}`);
      continue;
    }

    console.log(`[generate] Processing ${version.id} from ${reportPath}`);
    const raw = JSON.parse(fs.readFileSync(reportPath, "utf8")) as RawReport;

    // Validate report structure
    if (!raw.measures) {
      console.error(`[generate] ${version.id}: report.json is missing 'measures' field`);
      continue;
    }

    const measures = normalizeMeasures(raw.measures);

    // Validate that essential measures exist
    if (measures.total_code <= 0 && measures.total_data <= 0) {
      console.warn(`[generate] ${version.id}: report has no code or data measures (total_code=${measures.total_code}, total_data=${measures.total_data})`);
    }

    const categories: CategorySummary[] = (raw.categories ?? []).map((cat) => ({
      id: cat.id,
      name: cat.name,
      measures: normalizeMeasures(cat.measures),
    }));

    const units: UnitEntry[] = [];
    const functionsMap: UnitFunctionsMap = {};
    const treemapUnits: Array<{ size: number; fuzzy: number }> = [];

    for (const u of raw.units ?? []) {
      const um = normalizeMeasures(u.measures);

      // Skip units with no code or data measures
      if (um.total_code <= 0 && um.total_data <= 0) {
        console.warn(`[generate] ${version.id} - "${u.name}": unit has no code or data measures, skipping`);
        continue;
      }

      // Warn if unit has no measures at all
      if (um.total_code === 0 && um.total_functions === 0) {
        console.warn(`[generate] ${version.id} - "${u.name}": unit has zero code and functions, check report data`);
      }

      const entry: UnitEntry = {
        name: u.name,
        code: um.total_code,
        matchedCode: um.matched_code,
        data: um.total_data,
        matchedData: um.matched_data,
        fuzzy: um.fuzzy_match_percent,
        linked: Boolean(u.metadata?.complete),
        sourcePath: u.metadata?.source_path ?? null,
        categories: u.metadata?.progress_categories ?? [],
        totalFunctions: um.total_functions,
        matchedFunctions: um.matched_functions,
      };
      units.push(entry);
      treemapUnits.push({ size: entry.code, fuzzy: entry.fuzzy });

      if (u.functions && u.functions.length > 0) {
        const tuples: FunctionTuple[] = [];
        for (const fn of u.functions) {
          const size = Number(fn.size ?? 0);
          if (size <= 0) continue;
          tuples.push([
            fn.metadata?.demangled_name || fn.name,
            size,
            Number(fn.fuzzy_match_percent ?? 0),
          ]);
        }
        if (tuples.length > 0) {
          functionsMap[u.name] = tuples;
        }
      }
    }

    const summary: VersionSummary = {
      version,
      commit,
      measures,
      categories,
    };

    const liveHistory = await fetchLiveHistory(args.liveBaseUrl, version.id);
    const seedHistory =
      liveHistory.length === 0
        ? await fetchSeedHistory(config.seedHistoryUrlTemplate, version.id)
        : [];
    const currentHistoryEntry: HistoryEntry = {
      timestamp: commit.timestamp,
      commit_sha: commit.sha,
      commit_message: commit.message,
      measures,
    };
    const mergedHistory = mergeHistory(seedHistory, liveHistory, currentHistoryEntry);

    writeJson(path.join(dataOut, version.id, "summary.json"), summary);
    writeJson(path.join(dataOut, version.id, "units.json"), units);
    writeJson(path.join(dataOut, version.id, "functions.json"), functionsMap);
    writeJson(path.join(dataOut, version.id, "history.json"), mergedHistory);

    const overviewFull = renderOverviewSvg(treemapUnits, 950, 475);
    const overviewReadme = renderOverviewSvg(treemapUnits, 512, 256);
    writeText(path.join(svgOut, version.id, "overview.svg"), overviewFull);
    writeText(path.join(svgOut, version.id, "overview-512x256.svg"), overviewReadme);

    for (const badge of config.badges) {
      // Check if the badge measure is valid; warn if not
      const validMeasures = [
        "code",
        "matched_code_percent",
        "data",
        "matched_data_percent",
        "fuzzy_match_percent",
        "matched_functions_percent",
        "complete_code_percent",
        "complete_data_percent",
        "complete_units_percent",
        "matched_code_bytes",
        "matched_code_size",
        "matched_data_bytes",
        "matched_data_size",
        "complete_code_bytes",
        "complete_code_size",
        "complete_data_bytes",
        "complete_data_size",
        "matched_functions",
        "complete_units",
      ];
      if (!validMeasures.includes(badge.measure)) {
        console.warn(`[generate] ${version.id}: unknown badge measure "${badge.measure}", using fallback`);
      }
      const svg = renderBadgeSvg({
        label: badge.label,
        value: formatMeasureBadgeValue(measures, badge.measure),
        color: badge.color,
        labelColor: badge.labelColor,
      });
      writeText(path.join(svgOut, version.id, "badges", `${badge.slug}.svg`), svg);
      if (isDefault) {
        writeText(path.join(svgOut, "badges", `${badge.slug}.svg`), svg);
      }
    }

    if (isDefault) {
      writeText(path.join(svgOut, "overview.svg"), overviewFull);
      writeText(path.join(svgOut, "overview-512x256.svg"), overviewReadme);

      const ogSvg = renderOgCardSvg({
        projectName: config.name,
        repoLabel: `${config.owner}/${config.repo}`,
        versionLabel: version.label,
        measures,
        units: treemapUnits,
        faviconBase64,
      });
      const resvg = new Resvg(ogSvg, {
        fitTo: { mode: "width", value: 1200 },
        font: { loadSystemFonts: true },
      });
      const pngBuffer = resvg.render().asPng();
      fs.writeFileSync(path.join(args.outDir, "og.png"), pngBuffer);
    }

    availableVersions.push(version.id);
  }

  if (availableVersions.length === 0) {
    throw new Error(`No report.json files found in ${args.reportsDir}`);
  }

  const manifest: SiteManifest = {
    project: config,
    generatedAt: new Date().toISOString(),
    availableVersions,
    commit,
  };
  writeJson(path.join(dataOut, "manifest.json"), manifest);
  console.log(
    `[generate] Done. Generated data + SVGs for ${availableVersions.join(", ")} -> ${args.outDir}`,
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
