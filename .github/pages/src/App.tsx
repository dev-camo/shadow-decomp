import { GitCommitHorizontal } from "lucide-react";
import { useCallback, useEffect, useMemo, useState } from "react";
import projectConfig from "../project.config.json";
import { CategoryPanel } from "./components/CategoryPanel.tsx";
import { CodeMapCanvas, type ExplorerTab } from "./components/CodeMapCanvas.tsx";
import { Header } from "./components/Header.tsx";
import { CompactHistoryCard, MetricCards } from "./components/MetricCards.tsx";
import { UnitDrawer } from "./components/UnitDrawer.tsx";
import { Badge } from "./components/ui/badge.tsx";
import { Card } from "./components/ui/card.tsx";
import { formatDateTime, formatPercent } from "./lib/format.ts";
import type {
  HistoryEntry,
  SiteManifest,
  UnitEntry,
  UnitFunctionsMap,
  VersionSummary,
} from "./lib/types.ts";

const DATA_BASE_URL = (
  import.meta.env.VITE_DATA_BASE_URL ??
  projectConfig.dataBaseUrl ??
  "."
).replace(/\/+$/, "");

function getParam(key: string): string | null {
  return new URLSearchParams(window.location.search).get(key);
}

function updateUrlParams(updates: Record<string, string | null>): void {
  const url = new URL(window.location.href);
  for (const [k, v] of Object.entries(updates)) {
    if (v) url.searchParams.set(k, v);
    else url.searchParams.delete(k);
  }
  window.history.replaceState({}, "", url);
}

export function App() {
  const [darkMode, setDarkMode] = useState<boolean>(() =>
    document.documentElement.classList.contains("dark"),
  );
  const [manifest, setManifest] = useState<SiteManifest | null>(null);
  const [error, setError] = useState<string | null>(null);

  const [activeVersion, setActiveVersion] = useState<string>(
    () => getParam("v") ?? "",
  );
  const [activeTab, setActiveTab] = useState<ExplorerTab>(() =>
    getParam("view") === "table" ? "table" : "map",
  );
  const [activeCategory, setActiveCategory] = useState<string | null>(() =>
    getParam("cat"),
  );
  const [filterQuery, setFilterQuery] = useState<string>(
    () => getParam("q") ?? "",
  );
  const [selectedUnitName, setSelectedUnitName] = useState<string | null>(() =>
    getParam("unit"),
  );
  const [selectedFnName, setSelectedFnName] = useState<string | null>(() =>
    getParam("fn"),
  );

  const [summary, setSummary] = useState<VersionSummary | null>(null);
  const [units, setUnits] = useState<UnitEntry[]>([]);
  const [history, setHistory] = useState<HistoryEntry[]>([]);
  const [functionsMap, setFunctionsMap] = useState<UnitFunctionsMap | null>(null);
  const [loadingFunctions, setLoadingFunctions] = useState(false);

  const toggleTheme = useCallback(() => {
    setDarkMode((prev) => {
      const next = !prev;
      document.documentElement.classList.toggle("dark", next);
      try {
        localStorage.setItem("status-theme", next ? "dark" : "light");
      } catch {
        // ignore storage errors
      }
      return next;
    });
  }, []);

  useEffect(() => {
    let cancelled = false;
    fetch(`${DATA_BASE_URL}/data/manifest.json`)
      .then((res) => {
        if (!res.ok) throw new Error(`HTTP ${res.status}`);
        return res.json() as Promise<SiteManifest>;
      })
      .then((data) => {
        if (cancelled) return;
        setManifest(data);
        setActiveVersion((prev) => {
          if (prev && data.availableVersions.includes(prev)) return prev;
          return data.availableVersions.includes(data.project.defaultVersion)
            ? data.project.defaultVersion
            : data.availableVersions[0];
        });
      })
      .catch((err) => {
        if (!cancelled) setError(`Failed to load status manifest: ${String(err)}`);
      });
    return () => {
      cancelled = true;
    };
  }, []);

  useEffect(() => {
    if (!activeVersion) return;
    let cancelled = false;
    setFunctionsMap(null);

    Promise.all([
      fetch(`${DATA_BASE_URL}/data/${activeVersion}/summary.json`).then(
        (r) => r.json() as Promise<VersionSummary>,
      ),
      fetch(`${DATA_BASE_URL}/data/${activeVersion}/units.json`).then(
        (r) => r.json() as Promise<UnitEntry[]>,
      ),
      fetch(`${DATA_BASE_URL}/data/${activeVersion}/history.json`).then(
        (r) => r.json() as Promise<HistoryEntry[]>,
      ),
    ])
      .then(([sum, unitList, hist]) => {
        if (cancelled) return;
        setSummary(sum);
        setUnits(unitList);
        setHistory(hist);
      })
      .catch((err) => {
        if (!cancelled)
          setError(`Failed to load ${activeVersion} data: ${String(err)}`);
      });

    return () => {
      cancelled = true;
    };
  }, [activeVersion]);

  useEffect(() => {
    if (!selectedUnitName || !activeVersion || functionsMap !== null) return;
    let cancelled = false;
    setLoadingFunctions(true);
    fetch(`${DATA_BASE_URL}/data/${activeVersion}/functions.json`)
      .then((r) => r.json() as Promise<UnitFunctionsMap>)
      .then((data) => {
        if (!cancelled) {
          setFunctionsMap(data);
          setLoadingFunctions(false);
        }
      })
      .catch(() => {
        if (!cancelled) {
          setFunctionsMap({});
          setLoadingFunctions(false);
        }
      });
    return () => {
      cancelled = true;
    };
  }, [selectedUnitName, activeVersion, functionsMap]);

  const handleSelectVersion = (ver: string) => {
    setActiveVersion(ver);
    setSelectedUnitName(null);
    updateUrlParams({ v: ver, unit: null });
  };

  const handleSelectTab = (tab: ExplorerTab) => {
    setActiveTab(tab);
    updateUrlParams({ view: tab === "map" ? null : tab });
  };

  const handleSelectCategory = (cat: string | null) => {
    setActiveCategory(cat);
    updateUrlParams({ cat });
  };

  const handleFilterChange = (q: string) => {
    setFilterQuery(q);
    updateUrlParams({ q: q || null });
  };

  const handleSelectUnit = (unit: UnitEntry | null) => {
    const name = unit?.name ?? null;
    setSelectedUnitName(name);
    setSelectedFnName(null);
    updateUrlParams({ unit: name, fn: null });
  };

  const handleSelectFn = (fnName: string | null) => {
    setSelectedFnName(fnName);
    updateUrlParams({ fn: fnName });
  };

  const activeCategoryObj = useMemo(
    () => summary?.categories.find((c) => c.id === activeCategory) ?? null,
    [summary, activeCategory],
  );

  const visibleUnits = useMemo(() => {
    if (!activeCategory) return units;
    return units.filter((u) => u.categories.includes(activeCategory));
  }, [units, activeCategory]);

  const selectedUnitIdx = useMemo(
    () =>
      selectedUnitName
        ? visibleUnits.findIndex((u) => u.name === selectedUnitName)
        : -1,
    [visibleUnits, selectedUnitName],
  );

  const selectedUnit = useMemo(
    () => units.find((u) => u.name === selectedUnitName) ?? null,
    [units, selectedUnitName],
  );

  const missingUnitNotice =
    selectedUnitName !== null && units.length > 0 && selectedUnit === null;

  const latestProgressCommit = useMemo(() => {
    if (history.length < 2) return null;
    for (let i = 0; i < history.length - 1; i++) {
      const cur = Number(history[i].measures.matched_code_percent ?? 0);
      const prev = Number(history[i + 1].measures.matched_code_percent ?? 0);
      const delta = cur - prev;
      if (Math.abs(delta) >= 0.0001) {
        return { entry: history[i], delta };
      }
    }
    return null;
  }, [history]);

  if (error) {
    return (
      <div className="flex min-h-screen items-center justify-center p-6">
        <Card className="max-w-md border-destructive/40 bg-destructive/10 p-5 text-sm text-destructive">
          {error}
        </Card>
      </div>
    );
  }

  if (!manifest || !summary) {
    return (
      <div className="flex min-h-screen items-center justify-center text-sm text-muted-foreground">
        Loading progress telemetry…
      </div>
    );
  }

  const activeMeasures = activeCategoryObj ? activeCategoryObj.measures : summary.measures;

  const displayedCommit = latestProgressCommit
    ? {
        sha: latestProgressCommit.entry.commit_sha,
        message: latestProgressCommit.entry.commit_message,
        timestamp: latestProgressCommit.entry.timestamp,
        delta: latestProgressCommit.delta,
      }
    : {
        sha: summary.commit.sha,
        message: summary.commit.message,
        timestamp: summary.commit.timestamp,
        delta: null as number | null,
      };

  return (
    <div className="flex min-h-screen flex-col bg-background text-foreground">
      <Header
        project={manifest.project}
        availableVersions={manifest.availableVersions}
        activeVersion={activeVersion}
        darkMode={darkMode}
        onSelectVersion={handleSelectVersion}
        onToggleTheme={toggleTheme}
      />

      <main className="mx-auto w-full max-w-7xl flex-1 space-y-4 px-4 py-5 pb-12 sm:px-6">
        {/* Missing deep-linked unit notice */}
        {missingUnitNotice && (
          <Card className="flex items-center justify-between gap-3 border-amber-500/40 bg-amber-500/10 px-4 py-2.5 text-xs text-amber-700 dark:text-amber-300">
            <span>
              Unit <code className="font-mono font-semibold">{selectedUnitName}</code> was not found in {activeVersion}.
            </span>
            <button
              type="button"
              onClick={() => handleSelectUnit(null)}
              className="cursor-pointer font-medium underline"
            >
              Dismiss
            </button>
          </Card>
        )}

        {/* Leading Headline + Subtle Commit Strip */}
        <section aria-label="Progress headline" className="space-y-1.5">
          <div className="flex flex-wrap items-baseline justify-between gap-2">
            <h2 className="text-lg font-semibold tracking-tight text-foreground sm:text-xl">
              <span className="font-mono font-bold text-[#10b981]">
                {formatPercent(activeMeasures.matched_code_percent)}
              </span>{" "}
              of{" "}
              {activeCategoryObj
                ? activeCategoryObj.name.replace(/\s*\([^)]*\)\s*$/, "").toLowerCase()
                : "game code"}{" "}
              matched
              <span className="mx-2 text-muted-foreground/60">·</span>
              <span className="whitespace-nowrap">
                <span className="font-mono text-base font-semibold text-foreground/90 sm:text-lg">
                  {formatPercent(activeMeasures.complete_code_percent)}
                </span>{" "}
                <span className="text-sm font-normal text-muted-foreground sm:text-base">
                  fully linked
                </span>
              </span>
            </h2>
            <div className="flex items-center gap-2">
              <Badge variant="outline" className="font-mono text-xs">
                GameCube · {summary.version.region}
              </Badge>
              {activeCategoryObj && (
                <button
                  type="button"
                  onClick={() => handleSelectCategory(null)}
                  className="cursor-pointer text-xs font-medium text-primary hover:underline"
                >
                  Show all
                </button>
              )}
            </div>
          </div>

          <div className="flex flex-wrap items-center justify-between gap-2 text-xs text-muted-foreground">
            <div className="flex min-w-0 items-center gap-2">
              <GitCommitHorizontal className="h-3.5 w-3.5 shrink-0 text-[#10b981]" />
              <a
                href={`${manifest.project.repoUrl}/commit/${displayedCommit.sha}`}
                target="_blank"
                rel="noreferrer"
                className="shrink-0 rounded border border-border bg-secondary/70 px-1.5 py-0.5 font-mono text-xs font-semibold text-foreground transition-colors hover:bg-accent"
              >
                {displayedCommit.sha.slice(0, 7)}
              </a>
              {displayedCommit.delta !== null && (
                <span
                  title="Matched code change vs. previous recorded commit (percentage points)"
                  className={`shrink-0 font-mono text-xs font-semibold ${
                    displayedCommit.delta > 0 ? "text-[#10b981]" : "text-rose-400"
                  }`}
                >
                  {displayedCommit.delta > 0 ? "+" : ""}
                  {displayedCommit.delta.toFixed(2)} pp code
                </span>
              )}
              <span className="truncate" title={displayedCommit.message}>
                {displayedCommit.message}
              </span>
            </div>
            <span className="shrink-0 font-mono text-xs">
              {formatDateTime(displayedCommit.timestamp)}
            </span>
          </div>
        </section>

        <MetricCards measures={activeMeasures} codeUnitsCount={visibleUnits.length} />

        <div className="grid grid-cols-1 gap-4 lg:grid-cols-3">
          <div className="min-w-0 lg:col-span-2">
            <CompactHistoryCard
              entries={history}
              versionLabel={`${summary.version.label} (${summary.version.region})`}
            />
          </div>
          <div className="min-w-0 lg:col-span-1">
            <CategoryPanel
              overall={summary.measures}
              categories={summary.categories}
              activeCategory={activeCategory}
              onSelectCategory={handleSelectCategory}
            />
          </div>
        </div>

        <CodeMapCanvas
          units={visibleUnits}
          activeCategoryName={
            activeCategoryObj
              ? activeCategoryObj.name.replace(/\s*\([^)]*\)\s*$/, "")
              : null
          }
          darkMode={darkMode}
          activeTab={activeTab}
          onTabChange={handleSelectTab}
          filterQuery={filterQuery}
          onFilterChange={handleFilterChange}
          onSelectUnit={(u) => handleSelectUnit(u)}
        />
      </main>

      {selectedUnit && (
        <UnitDrawer
          unit={selectedUnit}
          owner={manifest.project.owner}
          repo={manifest.project.repo}
          repoUrl={manifest.project.repoUrl}
          commitSha={summary.commit.sha}
          darkMode={darkMode}
          functions={functionsMap ? (functionsMap[selectedUnit.name] ?? []) : null}
          loadingFunctions={loadingFunctions}
          initialFunctionName={selectedFnName}
          onSelectFunctionName={handleSelectFn}
          hasPrev={selectedUnitIdx > 0}
          hasNext={selectedUnitIdx >= 0 && selectedUnitIdx < visibleUnits.length - 1}
          onPrevUnit={() => {
            if (selectedUnitIdx > 0) handleSelectUnit(visibleUnits[selectedUnitIdx - 1]);
          }}
          onNextUnit={() => {
            if (selectedUnitIdx >= 0 && selectedUnitIdx < visibleUnits.length - 1) {
              handleSelectUnit(visibleUnits[selectedUnitIdx + 1]);
            }
          }}
          onClose={() => handleSelectUnit(null)}
        />
      )}
    </div>
  );
}
