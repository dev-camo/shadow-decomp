import {
  Check,
  ChevronDown,
  ChevronLeft,
  ChevronRight,
  ChevronUp,
  Code2,
  Copy,
  ExternalLink,
  ListTree,
  Maximize2,
  Minimize2,
  Search,
  WrapText,
} from "lucide-react";
import { useEffect, useMemo, useRef, useState } from "react";
import { formatBytes, formatPercent } from "../lib/format.ts";
import { TOKEN_CLASSES, tokenizeCppLines } from "../lib/highlight.ts";
import { getUnitGradientStops, layoutTreemap } from "../lib/treemap.ts";
import type { FunctionTuple, UnitEntry } from "../lib/types.ts";
import { cn } from "../lib/utils.ts";
import { Badge } from "./ui/badge.tsx";
import { Button, buttonVariants } from "./ui/button.tsx";
import { Input } from "./ui/input.tsx";
import { Sheet, SheetBody, SheetHeader } from "./ui/sheet.tsx";
import { TabsList, TabsTrigger } from "./ui/tabs.tsx";

interface UnitDrawerProps {
  unit: UnitEntry;
  owner: string;
  repo: string;
  repoUrl: string;
  commitSha: string;
  darkMode: boolean;
  functions: FunctionTuple[] | null;
  loadingFunctions: boolean;
  initialFunctionName: string | null;
  onSelectFunctionName: (fnName: string | null) => void;
  hasPrev: boolean;
  hasNext: boolean;
  onPrevUnit: () => void;
  onNextUnit: () => void;
  onClose: () => void;
}

const sourceCache = new Map<string, string>();

function extractShortFnName(fullName: string): string {
  const beforeParen = fullName.split("(")[0].trim();
  const parts = beforeParen.split("::");
  return parts[parts.length - 1] || beforeParen;
}

export function UnitDrawer({
  unit,
  owner,
  repo,
  repoUrl,
  commitSha,
  darkMode,
  functions,
  loadingFunctions,
  initialFunctionName,
  onSelectFunctionName,
  hasPrev,
  hasNext,
  onPrevUnit,
  onNextUnit,
  onClose,
}: UnitDrawerProps) {
  const hasSource = Boolean(unit.sourcePath);
  const [tab, setTab] = useState<"functions" | "source">(() =>
    initialFunctionName && hasSource ? "source" : "functions",
  );
  const [search, setSearch] = useState("");
  const [fnFilter, setFnFilter] = useState<"all" | "unmatched" | "matched">("all");
  const [showMap, setShowMap] = useState(true);
  const [hoveredIdx, setHoveredIdx] = useState<number | null>(null);
  const [selectedFnName, setSelectedFnName] = useState<string | null>(
    initialFunctionName,
  );
  const [wrapLines, setWrapLines] = useState(false);
  const [expanded, setExpanded] = useState(false);

  const [sourceText, setSourceText] = useState<string | null>(null);
  const [loadingSource, setLoadingSource] = useState(false);
  const [sourceError, setSourceError] = useState<string | null>(null);
  const [copied, setCopied] = useState(false);
  const [highlightLine, setHighlightLine] = useState<number | null>(null);
  const [pendingJumpFn, setPendingJumpFn] = useState<string | null>(
    initialFunctionName,
  );

  const lineRefs = useRef<Map<number, HTMLTableRowElement>>(new Map());

  const rawSourceUrl = unit.sourcePath
    ? `https://raw.githubusercontent.com/${owner}/${repo}/${commitSha}/${unit.sourcePath}`
    : null;
  const sourceUrl = unit.sourcePath
    ? `${repoUrl}/blob/${commitSha}/${unit.sourcePath}`
    : null;

  useEffect(() => {
    setTab(initialFunctionName && hasSource ? "source" : "functions");
    setSearch("");
    setFnFilter("all");
    setHoveredIdx(null);
    setHighlightLine(null);
    setSelectedFnName(initialFunctionName);
    setPendingJumpFn(initialFunctionName);
    setSourceError(null);
    setSourceText(rawSourceUrl ? (sourceCache.get(rawSourceUrl) ?? null) : null);
  }, [unit.name, rawSourceUrl, hasSource, initialFunctionName]);

  useEffect(() => {
    if (tab !== "source" || !rawSourceUrl) return;
    const cached = sourceCache.get(rawSourceUrl);
    if (cached !== undefined) {
      setSourceText(cached);
      return;
    }

    let cancelled = false;
    setLoadingSource(true);
    setSourceError(null);
    const fallbackUrl = `https://raw.githubusercontent.com/${owner}/${repo}/HEAD/${unit.sourcePath}`;
    fetch(rawSourceUrl)
      .then((res) => {
        if (res.ok) return res.text();
        if (res.status === 404) {
          return fetch(fallbackUrl).then((fb) => {
            if (!fb.ok) throw new Error(`HTTP ${fb.status}`);
            return fb.text();
          });
        }
        throw new Error(`HTTP ${res.status}`);
      })
      .then((text) => {
        if (cancelled) return;
        sourceCache.set(rawSourceUrl, text);
        setSourceText(text);
        setLoadingSource(false);
      })
      .catch((err) => {
        if (cancelled) return;
        setSourceError(`Could not load source file (${String(err)})`);
        setLoadingSource(false);
      });
    return () => {
      cancelled = true;
    };
  }, [tab, rawSourceUrl, owner, repo, unit.sourcePath]);

  const tokenizedLines = useMemo(
    () => (sourceText !== null ? tokenizeCppLines(sourceText) : []),
    [sourceText],
  );

  useEffect(() => {
    if (!pendingJumpFn || sourceText === null) return;
    const shortName = extractShortFnName(pendingJumpFn);
    const lines = sourceText.replace(/\r\n/g, "\n").split("\n");
    const escaped = shortName.replace(/[.*+?^${}()|[\]\\]/g, "\\$&");
    const defRe = new RegExp(`\\b${escaped}\\s*\\(`);
    let foundIdx = lines.findIndex((l) => defRe.test(l) && !/^\s*(\/\/|\*)/.test(l));
    if (foundIdx === -1) {
      foundIdx = lines.findIndex((l) => l.includes(shortName));
    }
    if (foundIdx !== -1) {
      const lineNo = foundIdx + 1;
      setHighlightLine(lineNo);
      requestAnimationFrame(() => {
        const row = lineRefs.current.get(lineNo);
        row?.scrollIntoView({ behavior: "smooth", block: "center" });
      });
    }
    setPendingJumpFn(null);
  }, [pendingJumpFn, sourceText]);

  const filteredFunctions = useMemo(() => {
    if (!functions) return [];
    const q = search.trim().toLowerCase();
    return functions.filter(([name, _size, fuzzy]) => {
      if (fnFilter === "unmatched" && fuzzy >= 100) return false;
      if (fnFilter === "matched" && fuzzy < 100) return false;
      if (q && !name.toLowerCase().includes(q)) return false;
      return true;
    });
  }, [functions, search, fnFilter]);

  const unmatchedCount = useMemo(
    () => (functions ? functions.filter(([, , f]) => f < 100).length : 0),
    [functions],
  );

  const laidOut = useMemo(() => {
    if (!showMap || filteredFunctions.length === 0) return [];
    return layoutTreemap(
      filteredFunctions.map(([name, size, fuzzy], idx) => ({ name, size, fuzzy, idx })),
      2.4,
    );
  }, [filteredFunctions, showMap]);

  const hoveredFn =
    hoveredIdx !== null && filteredFunctions[hoveredIdx]
      ? filteredFunctions[hoveredIdx]
      : null;

  const handleJumpToFunction = (fnName: string) => {
    setSelectedFnName(fnName);
    onSelectFunctionName(fnName);
    if (!hasSource) return;
    setPendingJumpFn(fnName);
    setTab("source");
  };

  const handleCopySource = () => {
    if (!sourceText) return;
    navigator.clipboard
      .writeText(sourceText)
      .then(() => {
        setCopied(true);
        setTimeout(() => setCopied(false), 1800);
      })
      .catch(() => {});
  };

  const fuzzyColorClass =
    unit.fuzzy >= 100
      ? "text-[#10b981]"
      : unit.fuzzy > 0
        ? "text-[#0ea5e9]"
        : "text-muted-foreground";

  return (
    <Sheet
      open
      expanded={expanded}
      onClose={onClose}
      ariaLabel={`Unit details for ${unit.name}`}
    >
      <SheetHeader
        onClose={onClose}
        actions={
          <>
            <div className="hidden items-center gap-1 sm:flex">
              <Button
                variant="outline"
                size="icon"
                disabled={!hasPrev}
                onClick={onPrevUnit}
                title="Previous unit"
                aria-label="Previous unit"
              >
                <ChevronLeft className="h-4 w-4" />
              </Button>
              <Button
                variant="outline"
                size="icon"
                disabled={!hasNext}
                onClick={onNextUnit}
                title="Next unit"
                aria-label="Next unit"
              >
                <ChevronRight className="h-4 w-4" />
              </Button>
            </div>
            {tab === "source" && (
              <Button
                variant="outline"
                size="icon"
                onClick={() => setExpanded((v) => !v)}
                title={expanded ? "Restore drawer width" : "Expand drawer"}
                aria-label={expanded ? "Restore drawer width" : "Expand drawer"}
                className="hidden sm:inline-flex"
              >
                {expanded ? (
                  <Minimize2 className="h-3.5 w-3.5" />
                ) : (
                  <Maximize2 className="h-3.5 w-3.5" />
                )}
              </Button>
            )}
            {sourceUrl && (
              <a
                href={sourceUrl}
                target="_blank"
                rel="noreferrer"
                className={buttonVariants({ variant: "outline", size: "sm" })}
              >
                GitHub
                <ExternalLink className="h-3 w-3" />
              </a>
            )}
          </>
        }
      >
        <div className="flex flex-wrap items-center gap-2">
          <Badge variant={unit.linked ? "emerald" : "secondary"}>
            {unit.linked ? "Linked" : "Unlinked"}
          </Badge>
          <span className={`font-mono text-xs font-semibold ${fuzzyColorClass}`}>
            {formatPercent(unit.fuzzy)} fuzzy
          </span>
        </div>
        <h3 className="mt-1 truncate font-mono text-sm font-semibold text-foreground">
          {unit.name}
        </h3>
        <div
          className={cn(
            "mt-1 flex flex-wrap items-center gap-3 text-xs text-muted-foreground",
            tab === "source" && "hidden sm:flex",
          )}
        >
          <span>
            Code: {formatBytes(unit.matchedCode)} / {formatBytes(unit.code)}
          </span>
          {unit.data > 0 && (
            <span>
              Data: {formatBytes(unit.matchedData)} / {formatBytes(unit.data)}
            </span>
          )}
          <span>
            Functions: {unit.matchedFunctions} / {unit.totalFunctions}
          </span>
        </div>

        <div className="mt-2.5 flex flex-wrap items-center gap-2">
          {hasSource ? (
            <TabsList aria-label="Unit view">
              <TabsTrigger
                active={tab === "functions"}
                onClick={() => setTab("functions")}
              >
                <ListTree className="h-3.5 w-3.5" />
                Functions
              </TabsTrigger>
              <TabsTrigger
                active={tab === "source"}
                onClick={() => setTab("source")}
              >
                <Code2 className="h-3.5 w-3.5" />
                Source Code
              </TabsTrigger>
            </TabsList>
          ) : (
            <span className="text-xs text-muted-foreground">
              Source unavailable — this unit has not been split into a C/C++ file yet.
            </span>
          )}
        </div>
      </SheetHeader>

      <SheetBody className={tab === "source" ? "p-0" : undefined}>
        {tab === "source" && hasSource ? (
          <div className="flex h-full flex-col">
            {/* Sticky source toolbar */}
            <div className="sticky top-0 z-10 flex flex-wrap items-center justify-between gap-2 border-b border-border bg-card/95 px-4 py-2 text-xs backdrop-blur-xs sm:px-5">
              <div className="flex min-w-0 flex-wrap items-center gap-2">
                <span className="truncate font-mono text-muted-foreground">
                  {unit.sourcePath}
                </span>
                {selectedFnName && (
                  <Badge variant="emerald" className="max-w-[240px] truncate font-mono">
                    {extractShortFnName(selectedFnName)}
                    {highlightLine ? ` · L${highlightLine}` : ""}
                  </Badge>
                )}
              </div>
              <div className="flex shrink-0 items-center gap-1.5">
                <Button
                  variant={wrapLines ? "secondary" : "outline"}
                  size="sm"
                  onClick={() => setWrapLines((v) => !v)}
                  title="Toggle line wrapping"
                >
                  <WrapText className="h-3 w-3" />
                  Wrap
                </Button>
                {sourceText !== null && (
                  <Button variant="outline" size="sm" onClick={handleCopySource}>
                    {copied ? (
                      <>
                        <Check className="h-3 w-3 text-[#10b981]" />
                        Copied
                      </>
                    ) : (
                      <>
                        <Copy className="h-3 w-3" />
                        Copy
                      </>
                    )}
                  </Button>
                )}
              </div>
            </div>

            <div className="flex-1 overflow-auto">
              {loadingSource ? (
                <p className="py-12 text-center text-xs text-muted-foreground">
                  Loading source file from GitHub…
                </p>
              ) : sourceError ? (
                <div className="m-4 rounded-lg border border-destructive/40 bg-destructive/10 p-4 text-xs text-destructive">
                  {sourceError}
                </div>
              ) : (
                <table className="w-full border-collapse font-mono text-xs leading-5">
                  <tbody>
                    {tokenizedLines.map((tokens, idx) => {
                      const lineNo = idx + 1;
                      const isHighlighted = highlightLine === lineNo;
                      return (
                        <tr
                          key={lineNo}
                          ref={(el) => {
                            if (el) lineRefs.current.set(lineNo, el);
                            else lineRefs.current.delete(lineNo);
                          }}
                          className={
                            isHighlighted
                              ? "bg-emerald-500/18"
                              : "hover:bg-muted/50"
                          }
                        >
                          <td className="w-11 select-none border-r border-border/60 p-0 text-right align-top">
                            <button
                              type="button"
                              onClick={() => setHighlightLine(lineNo)}
                              className="w-full cursor-pointer px-2.5 text-right text-muted-foreground/75 hover:text-foreground"
                            >
                              {lineNo}
                            </button>
                          </td>
                          <td
                            className={cn(
                              "px-3 align-top",
                              wrapLines ? "whitespace-pre-wrap break-words" : "whitespace-pre",
                            )}
                          >
                            {tokens.length === 0
                              ? " "
                              : tokens.map((tok, ti) => (
                                  <span
                                    key={ti}
                                    className={TOKEN_CLASSES[tok.kind]}
                                  >
                                    {tok.text}
                                  </span>
                                ))}
                          </td>
                        </tr>
                      );
                    })}
                  </tbody>
                </table>
              )}
            </div>
          </div>
        ) : loadingFunctions ? (
          <p className="py-12 text-center text-xs text-muted-foreground">
            Loading function breakdown…
          </p>
        ) : !functions || functions.length === 0 ? (
          <p className="py-12 text-center text-xs text-muted-foreground">
            No individual function breakdown available for this unit.
          </p>
        ) : (
          <div className="space-y-3">
            {/* Search + Unmatched filter immediately below tabs */}
            <div className="flex flex-wrap items-center gap-2">
              <div className="relative min-w-[180px] flex-1">
                <Search className="pointer-events-none absolute top-1/2 left-2.5 h-3.5 w-3.5 -translate-y-1/2 text-muted-foreground" />
                <Input
                  type="search"
                  value={search}
                  onChange={(e) => setSearch(e.target.value)}
                  placeholder="Filter functions by symbol name…"
                  className="pl-8"
                />
              </div>
              <TabsList aria-label="Function match filter" className="h-8">
                <TabsTrigger
                  active={fnFilter === "all"}
                  onClick={() => setFnFilter("all")}
                >
                  All ({functions.length})
                </TabsTrigger>
                <TabsTrigger
                  active={fnFilter === "unmatched"}
                  onClick={() => setFnFilter("unmatched")}
                >
                  Unmatched ({unmatchedCount})
                </TabsTrigger>
                <TabsTrigger
                  active={fnFilter === "matched"}
                  onClick={() => setFnFilter("matched")}
                >
                  Matched ({functions.length - unmatchedCount})
                </TabsTrigger>
              </TabsList>
            </div>

            {/* Collapsible Function Map */}
            <div className="rounded-lg border border-border">
              <button
                type="button"
                onClick={() => setShowMap((v) => !v)}
                className="flex w-full cursor-pointer items-center justify-between px-3 py-2 text-xs font-medium text-muted-foreground hover:bg-muted/50 hover:text-foreground"
              >
                <span>
                  Function Map ({filteredFunctions.length} shown)
                </span>
                {showMap ? (
                  <ChevronUp className="h-3.5 w-3.5" />
                ) : (
                  <ChevronDown className="h-3.5 w-3.5" />
                )}
              </button>
              {showMap && filteredFunctions.length > 0 && (
                <div className="space-y-1.5 border-t border-border p-2.5">
                  {hoveredFn && (
                    <div className="truncate font-mono text-xs text-muted-foreground">
                      {hoveredFn[0]} · {formatBytes(hoveredFn[1])} ·{" "}
                      {formatPercent(hoveredFn[2])}
                    </div>
                  )}
                  <div
                    className={`overflow-hidden rounded-md border border-border ${
                      darkMode ? "bg-[#0f141e]" : "bg-[#f8fafc]"
                    }`}
                  >
                    <svg
                      viewBox="0 0 600 250"
                      className="block aspect-[12/5] w-full"
                      onMouseLeave={() => setHoveredIdx(null)}
                    >
                      <defs>
                        {laidOut.map((fn) => {
                          const [s0, s1] = getUnitGradientStops(fn.fuzzy, darkMode);
                          return (
                            <radialGradient
                              key={fn.idx}
                              id={`fn-grad-${fn.idx}`}
                              gradientUnits="userSpaceOnUse"
                              cx={`${(fn.x + 0.4 * fn.w) * 100}%`}
                              cy={`${(fn.y + 0.4 * fn.h) * 100}%`}
                              fr={`${(fn.w + fn.h) * 10}%`}
                              r={`${(fn.w + fn.h) * 50}%`}
                            >
                              <stop offset="0%" stopColor={s0} />
                              <stop offset="100%" stopColor={s1} />
                            </radialGradient>
                          );
                        })}
                      </defs>
                      {laidOut.map((fn) => (
                        <rect
                          key={fn.idx}
                          x={`${fn.x * 100}%`}
                          y={`${fn.y * 100}%`}
                          width={`${fn.w * 100}%`}
                          height={`${fn.h * 100}%`}
                          fill={`url(#fn-grad-${fn.idx})`}
                          stroke={
                            hoveredIdx === fn.idx
                              ? darkMode
                                ? "#fff"
                                : "#0f172a"
                              : darkMode
                                ? "#0b0f17"
                                : "#ffffff"
                          }
                          strokeWidth={hoveredIdx === fn.idx ? 1.5 : 0.75}
                          className={hasSource ? "cursor-pointer" : undefined}
                          onMouseEnter={() => setHoveredIdx(fn.idx)}
                          onClick={() => handleJumpToFunction(fn.name)}
                        />
                      ))}
                    </svg>
                  </div>
                </div>
              )}
            </div>

            {/* Function List with column headers + empty state */}
            {filteredFunctions.length === 0 ? (
              <div className="rounded-lg border border-dashed border-border py-8 text-center text-xs text-muted-foreground">
                No functions match the current filter.
              </div>
            ) : (
              <div className="overflow-hidden rounded-lg border border-border">
                <div className="grid grid-cols-[minmax(0,1fr)_4.5rem_4.5rem] items-center gap-2 border-b border-border bg-muted/50 px-3 py-1.5 text-xs font-medium text-muted-foreground">
                  <span>Function ({filteredFunctions.length})</span>
                  <span className="text-right">Size</span>
                  <span className="text-right">Match</span>
                </div>
                <div className="divide-y divide-border/70">
                  {filteredFunctions.map(([name, size, fuzzy], i) => {
                    const isSelected = selectedFnName === name;
                    return (
                      <button
                        key={`${name}-${i}`}
                        type="button"
                        disabled={!hasSource}
                        title={name}
                        onClick={() => handleJumpToFunction(name)}
                        className={cn(
                          "grid w-full grid-cols-[minmax(0,1fr)_4.5rem_4.5rem] items-center gap-2 px-3 py-2 text-left text-xs transition-colors focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-inset focus-visible:ring-ring",
                          hasSource ? "cursor-pointer hover:bg-muted/60" : "cursor-default",
                          isSelected && "bg-primary/12",
                        )}
                      >
                        <span className="min-w-0 truncate font-mono text-foreground">
                          {name}
                        </span>
                        <span className="text-right font-mono text-muted-foreground">
                          {formatBytes(size)}
                        </span>
                        <span
                          className={`text-right font-mono font-semibold ${
                            fuzzy >= 100
                              ? "text-[#10b981]"
                              : fuzzy > 0
                                ? "text-[#0ea5e9]"
                                : "text-muted-foreground"
                          }`}
                        >
                          {formatPercent(fuzzy)}
                        </span>
                      </button>
                    );
                  })}
                </div>
              </div>
            )}
          </div>
        )}
      </SheetBody>
    </Sheet>
  );
}
