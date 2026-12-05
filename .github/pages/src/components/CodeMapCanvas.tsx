import { ArrowDown, ArrowUp, LayoutGrid, Search, Table2 } from "lucide-react";
import { useEffect, useMemo, useRef, useState } from "react";
import { formatBytes, formatPercent } from "../lib/format.ts";
import {
  getUnitGradientStops,
  layoutTreemap,
  type LaidOutItem,
} from "../lib/treemap.ts";
import type { UnitEntry } from "../lib/types.ts";
import { Badge } from "./ui/badge.tsx";
import { Button } from "./ui/button.tsx";
import { Card, CardContent, CardDescription, CardHeader, CardTitle } from "./ui/card.tsx";
import { Input } from "./ui/input.tsx";
import {
  Table,
  TableBody,
  TableCell,
  TableHead,
  TableHeader,
  TableRow,
} from "./ui/table.tsx";
import { TabsList, TabsTrigger } from "./ui/tabs.tsx";

export type ExplorerTab = "map" | "table";

interface CodeMapCanvasProps {
  units: UnitEntry[];
  activeCategoryName: string | null;
  darkMode: boolean;
  activeTab: ExplorerTab;
  onTabChange: (tab: ExplorerTab) => void;
  filterQuery: string;
  onFilterChange: (q: string) => void;
  onSelectUnit: (unit: UnitEntry) => void;
}

const COMPARE_RE = /^(>=|<=|==|!=|>|<|=)(\d+(?:\.\d+)?)(%|b|kb|mb|gb)$/i;

function matchesToken(token: string, unit: UnitEntry): boolean {
  if (!token) return true;
  if (token === "is:linked") return unit.linked;
  if (token === "is:unlinked") return !unit.linked;
  if (token === "is:matched") return unit.fuzzy >= 100;
  if (token === "is:partial") return unit.fuzzy > 0 && unit.fuzzy < 100;

  const m = token.match(COMPARE_RE);
  if (m) {
    const op = m[1];
    let target = Number.parseFloat(m[2]);
    const suffix = m[3].toLowerCase();
    let actual: number;
    if (suffix === "%") {
      actual = unit.fuzzy;
    } else {
      actual = unit.code;
      if (suffix === "kb") target *= 1_000;
      else if (suffix === "mb") target *= 1_000_000;
      else if (suffix === "gb") target *= 1_000_000_000;
    }
    switch (op) {
      case ">":
        return actual > target;
      case "<":
        return actual < target;
      case ">=":
        return actual >= target;
      case "<=":
        return actual <= target;
      case "=":
      case "==":
        return actual === target;
      case "!=":
        return actual !== target;
    }
  }

  return unit.name.toLowerCase().includes(token);
}

type LaidUnit = LaidOutItem<{ size: number; unit: UnitEntry; matched: boolean }>;
type SortKey = "name" | "code" | "fuzzy";

export function CodeMapCanvas({
  units,
  activeCategoryName,
  darkMode,
  activeTab,
  onTabChange,
  filterQuery,
  onFilterChange,
  onSelectUnit,
}: CodeMapCanvasProps) {
  const displayMode = activeTab;
  const [mapOrder, setMapOrder] = useState<"address" | "size">("address");
  const [hovered, setHovered] = useState<LaidUnit | null>(null);
  const [pointerPos, setPointerPos] = useState<{ x: number; y: number } | null>(null);
  const [sortKey, setSortKey] = useState<SortKey>("code");
  const [sortAsc, setSortAsc] = useState(false);
  const [tableLimit, setTableLimit] = useState(100);

  const canvasRef = useRef<HTMLCanvasElement | null>(null);
  const offscreenRef = useRef<HTMLCanvasElement | null>(null);
  const [canvasSize, setCanvasSize] = useState({ w: 0, h: 0, dpr: 1 });

  const tokens = useMemo(
    () =>
      filterQuery
        .trim()
        .toLowerCase()
        .split(/\s+/)
        .filter(Boolean),
    [filterQuery],
  );

  const layoutAspect =
    canvasSize.w > 0 && canvasSize.h > 0 ? canvasSize.w / canvasSize.h : 2.0;

  const laidOut = useMemo<LaidUnit[]>(() => {
    const ordered =
      mapOrder === "size" ? [...units].sort((a, b) => b.code - a.code) : units;
    const items = ordered.map((unit) => ({
      size: unit.code,
      unit,
      matched: tokens.length === 0 || tokens.every((t) => matchesToken(t, unit)),
    }));
    return layoutTreemap(items, layoutAspect);
  }, [units, tokens, mapOrder, layoutAspect]);

  const { matchedCount, matchedBytes } = useMemo(() => {
    let count = 0;
    let bytes = 0;
    for (const item of laidOut) {
      if (item.matched) {
        count += 1;
        bytes += item.unit.code;
      }
    }
    return { matchedCount: count, matchedBytes: bytes };
  }, [laidOut]);

  useEffect(() => {
    const canvas = canvasRef.current;
    if (!canvas || displayMode !== "map") return;
    const update = () => {
      const rect = canvas.getBoundingClientRect();
      setCanvasSize({
        w: Math.max(1, Math.round(rect.width)),
        h: Math.max(1, Math.round(rect.height)),
        dpr: window.devicePixelRatio || 1,
      });
    };
    update();
    const ro = new ResizeObserver(update);
    ro.observe(canvas);
    return () => ro.disconnect();
  }, [displayMode]);

  // Render flat-fill treemap + landmark labels on large tiles to offscreen canvas
  useEffect(() => {
    if (displayMode !== "map" || canvasSize.w === 0 || canvasSize.h === 0) return;
    if (!offscreenRef.current) {
      offscreenRef.current = document.createElement("canvas");
    }
    const off = offscreenRef.current;
    const { w, h, dpr } = canvasSize;
    off.width = Math.round(w * dpr);
    off.height = Math.round(h * dpr);

    const ctx = off.getContext("2d");
    if (!ctx) return;

    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.fillStyle = darkMode ? "#0f141e" : "#f8fafc";
    ctx.fillRect(0, 0, w, h);
    ctx.lineWidth = 1;
    ctx.strokeStyle = darkMode ? "#0b0f17" : "#ffffff";

    for (const item of laidOut) {
      const rx = item.x * w;
      const ry = item.y * h;
      const rw = item.w * w;
      const rh = item.h * h;

      const [stop0, stop1] = getUnitGradientStops(item.unit.fuzzy, darkMode);
      const cx = rx + 0.4 * rw;
      const cy = ry + 0.4 * rh;
      const fr = (rw + rh) * 0.1;
      const r = Math.max(0.5, (rw + rh) * 0.5);
      const grad = ctx.createRadialGradient(cx, cy, fr, cx, cy, r);
      grad.addColorStop(0, stop0);
      grad.addColorStop(1, stop1);

      ctx.fillStyle = grad;
      ctx.beginPath();
      ctx.rect(rx, ry, rw, rh);
      ctx.save();
      if (!item.matched) {
        ctx.globalAlpha = 0.14;
      }
      ctx.fill();
      ctx.restore();
      ctx.stroke();
    }
  }, [laidOut, canvasSize, displayMode, darkMode]);

  useEffect(() => {
    const canvas = canvasRef.current;
    const off = offscreenRef.current;
    if (
      displayMode !== "map" ||
      !canvas ||
      !off ||
      canvasSize.w === 0 ||
      canvasSize.h === 0
    ) {
      return;
    }

    const { w, h, dpr } = canvasSize;
    const pw = Math.round(w * dpr);
    const ph = Math.round(h * dpr);
    if (canvas.width !== pw || canvas.height !== ph) {
      canvas.width = pw;
      canvas.height = ph;
    }

    const ctx = canvas.getContext("2d");
    if (!ctx) return;

    ctx.setTransform(1, 0, 0, 1, 0, 0);
    ctx.clearRect(0, 0, pw, ph);
    ctx.drawImage(off, 0, 0);

    if (hovered) {
      ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
      const rx = hovered.x * w;
      const ry = hovered.y * h;
      const rw = hovered.w * w;
      const rh = hovered.h * h;
      ctx.lineWidth = 2;
      ctx.strokeStyle = darkMode ? "#ffffff" : "#0f172a";
      ctx.strokeRect(
        rx + 0.5,
        ry + 0.5,
        Math.max(1, rw - 1),
        Math.max(1, rh - 1),
      );
    }
  }, [hovered, canvasSize, laidOut, displayMode, darkMode]);

  const hitTest = (clientX: number, clientY: number): LaidUnit | null => {
    const canvas = canvasRef.current;
    if (!canvas) return null;
    const rect = canvas.getBoundingClientRect();
    const px = clientX - rect.left;
    const py = clientY - rect.top;
    let near: LaidUnit | null = null;
    for (const item of laidOut) {
      if (!item.matched) continue;
      const rx = item.x * rect.width;
      const ry = item.y * rect.height;
      const rw = item.w * rect.width;
      const rh = item.h * rect.height;
      if (px >= rx && px <= rx + rw && py >= ry && py <= ry + rh) {
        return item;
      }
      if (
        !near &&
        px >= rx - 3 &&
        px <= rx + rw + 3 &&
        py >= ry - 3 &&
        py <= ry + rh + 3
      ) {
        near = item;
      }
    }
    return near;
  };

  const sortedFilteredUnits = useMemo(() => {
    const list = laidOut.filter((x) => x.matched).map((x) => x.unit);
    list.sort((a, b) => {
      let cmp = 0;
      if (sortKey === "name") cmp = a.name.localeCompare(b.name);
      else if (sortKey === "code") cmp = a.code - b.code;
      else cmp = a.fuzzy - b.fuzzy;
      return sortAsc ? cmp : -cmp;
    });
    return list;
  }, [laidOut, sortKey, sortAsc]);

  const toggleSort = (key: SortKey) => {
    if (sortKey === key) setSortAsc((v) => !v);
    else {
      setSortKey(key);
      setSortAsc(key === "name");
    }
  };

  const SortIcon = ({ col }: { col: SortKey }) => {
    if (sortKey !== col) return null;
    return sortAsc ? (
      <ArrowUp className="inline h-3 w-3" />
    ) : (
      <ArrowDown className="inline h-3 w-3" />
    );
  };

  return (
    <Card>
      <CardHeader className="flex-row flex-wrap items-center justify-between gap-3 space-y-0">
        <div className="space-y-1">
          <div className="flex flex-wrap items-center gap-2">
            <CardTitle>Translation Units</CardTitle>
            {activeCategoryName && (
              <Badge variant="emerald">{activeCategoryName}</Badge>
            )}
          </div>
          <CardDescription>
            {matchedCount.toLocaleString()} of {units.length.toLocaleString()} code units (
            {formatBytes(matchedBytes)}) · Select any unit to inspect functions and source
          </CardDescription>
        </div>

        <TabsList aria-label="Explorer view">
          <TabsTrigger
            active={displayMode === "map"}
            onClick={() => onTabChange("map")}
          >
            <LayoutGrid className="h-3.5 w-3.5" />
            Code Map
          </TabsTrigger>
          <TabsTrigger
            active={displayMode === "table"}
            onClick={() => onTabChange("table")}
          >
            <Table2 className="h-3.5 w-3.5" />
            Table
          </TabsTrigger>
        </TabsList>
      </CardHeader>

      <CardContent className="space-y-3">
        <div className="flex flex-wrap items-center gap-2">
              <div className="relative min-w-[220px] flex-1">
                <Search className="pointer-events-none absolute top-1/2 left-2.5 h-3.5 w-3.5 -translate-y-1/2 text-muted-foreground" />
                <Input
                  type="search"
                  value={filterQuery}
                  onChange={(e) => {
                    onFilterChange(e.target.value);
                    setTableLimit(100);
                  }}
                  placeholder="Filter units (e.g. player <80% >5kb is:unlinked)"
                  className="pl-8"
                />
              </div>
              <div className="flex flex-wrap items-center gap-1.5">
                {[
                  { label: "All", q: "" },
                  { label: "Linked", q: "is:linked" },
                  { label: "Unlinked", q: "is:unlinked" },
                  { label: "Partial", q: "is:partial" },
                ].map((preset) => (
                  <Button
                    key={preset.label}
                    variant={filterQuery.trim() === preset.q ? "secondary" : "outline"}
                    size="sm"
                    onClick={() => onFilterChange(preset.q)}
                  >
                    {preset.label}
                  </Button>
                ))}
                {displayMode === "map" && (
                  <TabsList aria-label="Treemap order" className="ml-1 h-7">
                    <TabsTrigger
                      active={mapOrder === "address"}
                      onClick={() => setMapOrder("address")}
                      className="px-2 text-xs"
                    >
                      Ordered
                    </TabsTrigger>
                    <TabsTrigger
                      active={mapOrder === "size"}
                      onClick={() => setMapOrder("size")}
                      className="px-2 text-xs"
                    >
                      By Size
                    </TabsTrigger>
                  </TabsList>
                )}
              </div>
            </div>

            {matchedCount === 0 ? (
              <div className="flex flex-col items-center justify-center gap-2 rounded-lg border border-dashed border-border py-12 text-center">
                <p className="text-sm font-medium text-foreground">
                  No units match &ldquo;{filterQuery}&rdquo;
                </p>
                <p className="text-xs text-muted-foreground">
                  Try clearing the search query or switching categories.
                </p>
                {filterQuery && (
                  <Button
                    variant="outline"
                    size="sm"
                    onClick={() => onFilterChange("")}
                    className="mt-1"
                  >
                    Clear filter
                  </Button>
                )}
              </div>
            ) : displayMode === "map" ? (
              <div className="space-y-2">
                <div className="flex flex-wrap items-center justify-between gap-2 text-xs text-muted-foreground">
                  <div className="flex flex-wrap items-center gap-3">
                    <span className="inline-flex items-center gap-1.5">
                      <span className="h-2.5 w-2.5 rounded-xs bg-[#00d64f]" />
                      100% matched
                    </span>
                    <span className="inline-flex items-center gap-1.5">
                      <span className="h-2.5 w-6 rounded-xs bg-gradient-to-r from-[#353c46] to-[#07a8f2]" />
                      1–99% fuzzy ramp
                    </span>
                    <span className="inline-flex items-center gap-1.5">
                      <span
                        className={`h-2.5 w-2.5 rounded-xs border border-border ${
                          darkMode ? "bg-[#353c46]" : "bg-[#dbe3ee]"
                        }`}
                      />
                      Not started
                    </span>
                  </div>
                  <span>Tile area = code size · Click any tile to inspect</span>
                </div>

                <div className="relative overflow-hidden rounded-lg border border-border">
                  <canvas
                    ref={canvasRef}
                    role="img"
                    aria-label={`Code treemap of ${matchedCount} translation units`}
                    className={`block aspect-[3/4] w-full touch-none sm:aspect-[2/1] ${
                      hovered ? "cursor-pointer" : "cursor-default"
                    }`}
                    onMouseMove={(e) => {
                      const rect = e.currentTarget.getBoundingClientRect();
                      setPointerPos({
                        x: e.clientX - rect.left,
                        y: e.clientY - rect.top,
                      });
                      setHovered(hitTest(e.clientX, e.clientY));
                    }}
                    onMouseLeave={() => {
                      setHovered(null);
                      setPointerPos(null);
                    }}
                    onClick={(e) => {
                      const hit = hitTest(e.clientX, e.clientY);
                      if (hit) onSelectUnit(hit.unit);
                    }}
                  />

                  {/* Cursor-anchored floating tooltip */}
                  {hovered && pointerPos && (
                    <div
                      className="pointer-events-none absolute z-20 max-w-[300px] rounded-lg border border-border bg-popover/95 px-3 py-2 text-xs text-popover-foreground shadow-lg backdrop-blur-xs"
                      style={{
                        left: `${Math.min(
                          Math.max(8, pointerPos.x + 14),
                          Math.max(8, canvasSize.w - 308),
                        )}px`,
                        top: `${
                          pointerPos.y > canvasSize.h - 90
                            ? Math.max(8, pointerPos.y - 74)
                            : pointerPos.y + 14
                        }px`,
                      }}
                    >
                      <div className="truncate font-mono font-semibold text-foreground">
                        {hovered.unit.name}
                      </div>
                      <div className="mt-1 flex items-center gap-2 font-mono text-xs">
                        <span className="text-muted-foreground">
                          {formatBytes(hovered.unit.code)}
                        </span>
                        <span
                          className={
                            hovered.unit.fuzzy >= 100
                              ? "font-semibold text-[#10b981]"
                              : hovered.unit.fuzzy > 0
                                ? "font-semibold text-[#0ea5e9]"
                                : "text-muted-foreground"
                          }
                        >
                          {formatPercent(hovered.unit.fuzzy)}
                        </span>
                        <Badge variant={hovered.unit.linked ? "emerald" : "secondary"}>
                          {hovered.unit.linked ? "linked" : "unlinked"}
                        </Badge>
                      </div>
                    </div>
                  )}
                </div>
              </div>
            ) : (
              <div className="space-y-3">
                {/* Mobile 2-line unit list (390px friendly) */}
                <div className="divide-y divide-border rounded-lg border border-border sm:hidden">
                  {sortedFilteredUnits.slice(0, tableLimit).map((u) => (
                    <button
                      key={u.name}
                      type="button"
                      onClick={() => onSelectUnit(u)}
                      className="flex w-full cursor-pointer flex-col gap-1.5 px-3 py-2.5 text-left transition-colors hover:bg-muted/60 focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring"
                    >
                      <span className="truncate font-mono text-xs font-medium text-foreground">
                        {u.name}
                      </span>
                      <div className="flex items-center justify-between gap-2 text-xs">
                        <div className="flex items-center gap-2 font-mono">
                          <span className="text-muted-foreground">
                            {formatBytes(u.code)}
                          </span>
                          <span
                            className={
                              u.fuzzy >= 100
                                ? "font-semibold text-[#10b981]"
                                : u.fuzzy > 0
                                  ? "font-semibold text-[#0ea5e9]"
                                  : "text-muted-foreground"
                            }
                          >
                            {formatPercent(u.fuzzy)}
                          </span>
                        </div>
                        <Badge variant={u.linked ? "emerald" : "secondary"}>
                          {u.linked ? "Linked" : "Unlinked"}
                        </Badge>
                      </div>
                      <div className="h-1 w-full overflow-hidden rounded-full bg-secondary">
                        <div
                          className={`h-full ${
                            u.fuzzy >= 100 ? "bg-[#10b981]" : "bg-[#0ea5e9]"
                          }`}
                          style={{ width: `${Math.min(100, Math.max(0, u.fuzzy))}%` }}
                        />
                      </div>
                    </button>
                  ))}
                </div>

                {/* Desktop table with sticky header, inline bars, and keyboard-focusable buttons */}
                <div className="hidden max-h-[560px] overflow-y-auto rounded-lg border border-border sm:block">
                  <Table>
                    <TableHeader className="sticky top-0 z-10 bg-card shadow-2xs">
                      <TableRow className="hover:bg-transparent">
                        <TableHead>
                          <button
                            type="button"
                            onClick={() => toggleSort("name")}
                            className="inline-flex cursor-pointer items-center gap-1 hover:text-foreground"
                          >
                            Unit <SortIcon col="name" />
                          </button>
                        </TableHead>
                        <TableHead className="w-28 text-right">
                          <button
                            type="button"
                            onClick={() => toggleSort("code")}
                            className="inline-flex cursor-pointer items-center gap-1 hover:text-foreground"
                          >
                            Code Size <SortIcon col="code" />
                          </button>
                        </TableHead>
                        <TableHead className="w-40 text-right">
                          <button
                            type="button"
                            onClick={() => toggleSort("fuzzy")}
                            className="inline-flex cursor-pointer items-center gap-1 hover:text-foreground"
                          >
                            Fuzzy Match <SortIcon col="fuzzy" />
                          </button>
                        </TableHead>
                        <TableHead className="w-28 text-right">Status</TableHead>
                      </TableRow>
                    </TableHeader>
                    <TableBody>
                      {sortedFilteredUnits.slice(0, tableLimit).map((u) => (
                        <TableRow key={u.name}>
                          <TableCell className="max-w-md py-1.5">
                            <button
                              type="button"
                              onClick={() => onSelectUnit(u)}
                              className="block w-full cursor-pointer truncate rounded px-1 py-0.5 text-left font-mono text-foreground hover:text-primary hover:underline focus-visible:outline-none focus-visible:ring-2 focus-visible:ring-ring"
                            >
                              {u.name}
                            </button>
                          </TableCell>
                          <TableCell className="text-right font-mono text-muted-foreground">
                            {formatBytes(u.code)}
                          </TableCell>
                          <TableCell className="text-right font-mono">
                            <div className="flex items-center justify-end gap-2">
                              <div className="h-1.5 w-14 overflow-hidden rounded-full bg-secondary">
                                <div
                                  className={`h-full ${
                                    u.fuzzy >= 100 ? "bg-[#10b981]" : "bg-[#0ea5e9]"
                                  }`}
                                  style={{
                                    width: `${Math.min(100, Math.max(0, u.fuzzy))}%`,
                                  }}
                                />
                              </div>
                              <span
                                className={`w-14 text-right ${
                                  u.fuzzy >= 100
                                    ? "font-semibold text-[#10b981]"
                                    : u.fuzzy > 0
                                      ? "text-[#0ea5e9]"
                                      : "text-muted-foreground"
                                }`}
                              >
                                {formatPercent(u.fuzzy)}
                              </span>
                            </div>
                          </TableCell>
                          <TableCell className="text-right">
                            <Badge
                              variant={u.linked ? "emerald" : "secondary"}
                              title={
                                !u.linked && u.fuzzy >= 100
                                  ? "Code matches 100%, but unit is not yet marked linked in configure.py"
                                  : undefined
                              }
                            >
                              {u.linked ? "Linked" : "Unlinked"}
                            </Badge>
                          </TableCell>
                        </TableRow>
                      ))}
                    </TableBody>
                  </Table>
                </div>

                {sortedFilteredUnits.length > tableLimit && (
                  <div className="text-center">
                    <Button
                      variant="outline"
                      size="sm"
                      onClick={() => setTableLimit((n) => n + 150)}
                    >
                      Show more ({sortedFilteredUnits.length - tableLimit} remaining)
                    </Button>
                  </div>
                )}
              </div>
            )}
      </CardContent>
    </Card>
  );
}
