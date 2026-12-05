import { useMemo, useState } from "react";
import { CartesianGrid, Line, LineChart, XAxis, YAxis } from "recharts";
import {
  formatBytes,
  formatInt,
  formatPercent,
  formatShortDate,
} from "../lib/format.ts";
import type { HistoryEntry, Measures } from "../lib/types.ts";
import {
  Card,
  CardContent,
  CardDescription,
  CardHeader,
  CardTitle,
} from "./ui/card.tsx";
import {
  ChartContainer,
  ChartTooltip,
  ChartTooltipContent,
  type ChartConfig,
} from "./ui/chart.tsx";
import { TabsList, TabsTrigger } from "./ui/tabs.tsx";

interface MetricCardsProps {
  measures: Measures;
  codeUnitsCount: number;
}

export function MetricCards({ measures, codeUnitsCount }: MetricCardsProps) {
  const linkedCodeW = Math.min(100, Math.max(0, measures.complete_code_percent));
  const matchedOnlyCodeW = Math.min(
    100 - linkedCodeW,
    Math.max(0, measures.matched_code_percent - measures.complete_code_percent),
  );
  const fuzzyOnlyCodeW = Math.min(
    100 - linkedCodeW - matchedOnlyCodeW,
    Math.max(0, measures.fuzzy_match_percent - measures.matched_code_percent),
  );

  const linkedDataW = Math.min(100, Math.max(0, measures.complete_data_percent));
  const matchedOnlyDataW = Math.min(
    100 - linkedDataW,
    Math.max(0, measures.matched_data_percent - measures.complete_data_percent),
  );

  const dataOnlyUnits = Math.max(0, measures.total_units - codeUnitsCount);

  return (
    <section
      aria-label="Key metrics"
      className="grid grid-cols-2 gap-2.5 sm:gap-3 lg:grid-cols-4"
    >
      {/* Matched Code */}
      <Card>
        <CardContent className="p-3 sm:p-4">
          <div className="flex flex-wrap items-baseline justify-between gap-1">
            <span
              className="text-xs font-medium text-muted-foreground"
              title="Machine code bytes that match the original binary 100%"
            >
              Matched Code
            </span>
            <span className="font-mono text-xs text-muted-foreground">
              {formatBytes(measures.matched_code)} / {formatBytes(measures.total_code)}
            </span>
          </div>
          <div className="mt-1 font-mono text-xl font-bold tracking-tight text-[#10b981] sm:text-2xl">
            {formatPercent(measures.matched_code_percent)}
          </div>
          <div
            className="mt-2 flex h-2 w-full overflow-hidden rounded-full bg-secondary"
            title={`Linked: ${formatPercent(measures.complete_code_percent)} · Matched: ${formatPercent(measures.matched_code_percent)} · Fuzzy: ${formatPercent(measures.fuzzy_match_percent)}`}
          >
            <div className="h-full bg-[#10b981]" style={{ width: `${linkedCodeW}%` }} />
            <div
              className="h-full bg-[#10b981]/55"
              style={{ width: `${matchedOnlyCodeW}%` }}
            />
            <div
              className="h-full bg-[#10b981]/22"
              style={{ width: `${fuzzyOnlyCodeW}%` }}
            />
          </div>
          <div className="mt-2 hidden flex-wrap items-center gap-x-2.5 gap-y-0.5 text-xs text-muted-foreground sm:flex">
            <span className="inline-flex items-center gap-1">
              <span className="h-1.5 w-1.5 rounded-full bg-[#10b981]" />
              {formatPercent(measures.complete_code_percent)} linked
            </span>
            <span className="inline-flex items-center gap-1">
              <span className="h-1.5 w-1.5 rounded-full bg-[#10b981]/55" />
              {formatPercent(measures.matched_code_percent)} matched
            </span>
            <span className="inline-flex items-center gap-1">
              <span className="h-1.5 w-1.5 rounded-full bg-[#10b981]/30" />
              {formatPercent(measures.fuzzy_match_percent)} fuzzy
            </span>
          </div>
        </CardContent>
      </Card>

      {/* Linked Code */}
      <Card>
        <CardContent className="p-3 sm:p-4">
          <div className="flex flex-wrap items-baseline justify-between gap-1">
            <span
              className="text-xs font-medium text-muted-foreground"
              title="Units fully matched and linked directly into the rebuilt executable"
            >
              Linked Code
            </span>
            <span className="font-mono text-xs text-muted-foreground">
              {formatBytes(measures.complete_code)} / {formatBytes(measures.total_code)}
            </span>
          </div>
          <div className="mt-1 font-mono text-xl font-bold tracking-tight text-[#10b981] sm:text-2xl">
            {formatPercent(measures.complete_code_percent)}
          </div>
          <div className="mt-2 flex h-2 w-full overflow-hidden rounded-full bg-secondary">
            <div className="h-full bg-[#10b981]" style={{ width: `${linkedCodeW}%` }} />
          </div>
          <p
            className="mt-2 text-xs text-muted-foreground"
            title={
              dataOnlyUnits > 0
                ? `${formatInt(codeUnitsCount)} code units + ${formatInt(dataOnlyUnits)} data-only units`
                : undefined
            }
          >
            {formatInt(measures.complete_units)} / {formatInt(measures.total_units)} all units
          </p>
        </CardContent>
      </Card>

      {/* Matched Data */}
      <Card>
        <CardContent className="p-3 sm:p-4">
          <div className="flex flex-wrap items-baseline justify-between gap-1">
            <span
              className="text-xs font-medium text-muted-foreground"
              title="Data section bytes matching the original binary"
            >
              Matched Data
            </span>
            <span className="font-mono text-xs text-muted-foreground">
              {formatBytes(measures.matched_data)} / {formatBytes(measures.total_data)}
            </span>
          </div>
          <div className="mt-1 font-mono text-xl font-bold tracking-tight text-[#0ea5e9] sm:text-2xl">
            {formatPercent(measures.matched_data_percent)}
          </div>
          <div
            className="mt-2 flex h-2 w-full overflow-hidden rounded-full bg-secondary"
            title={`Linked: ${formatPercent(measures.complete_data_percent)} · Matched: ${formatPercent(measures.matched_data_percent)}`}
          >
            <div className="h-full bg-[#0ea5e9]" style={{ width: `${linkedDataW}%` }} />
            <div
              className="h-full bg-[#0ea5e9]/50"
              style={{ width: `${matchedOnlyDataW}%` }}
            />
          </div>
          <div className="mt-2 hidden flex-wrap items-center gap-x-2.5 gap-y-0.5 text-xs text-muted-foreground sm:flex">
            <span className="inline-flex items-center gap-1">
              <span className="h-1.5 w-1.5 rounded-full bg-[#0ea5e9]" />
              {formatPercent(measures.complete_data_percent)} linked
            </span>
            <span className="inline-flex items-center gap-1">
              <span className="h-1.5 w-1.5 rounded-full bg-[#0ea5e9]/50" />
              {formatPercent(measures.matched_data_percent)} matched
            </span>
          </div>
        </CardContent>
      </Card>

      {/* Matched Functions */}
      <Card>
        <CardContent className="p-3 sm:p-4">
          <div className="flex flex-wrap items-baseline justify-between gap-1">
            <span
              className="text-xs font-medium text-muted-foreground"
              title="Individual functions matching the original binary 100%"
            >
              Matched Functions
            </span>
            <span className="font-mono text-xs text-muted-foreground">
              {formatInt(measures.matched_functions)} / {formatInt(measures.total_functions)}
            </span>
          </div>
          <div className="mt-1 font-mono text-xl font-bold tracking-tight text-[#8b5cf6] sm:text-2xl">
            {formatPercent(measures.matched_functions_percent)}
          </div>
          <div className="mt-2 flex h-2 w-full overflow-hidden rounded-full bg-secondary">
            <div
              className="h-full bg-[#8b5cf6]"
              style={{
                width: `${Math.min(100, Math.max(0, measures.matched_functions_percent))}%`,
              }}
            />
          </div>
          <p className="mt-2 text-xs text-muted-foreground">
            {formatInt(measures.total_functions - measures.matched_functions)} remaining
          </p>
        </CardContent>
      </Card>
    </section>
  );
}

const COMPACT_CHART_CONFIG: ChartConfig = {
  matched_code_percent: { label: "Matched Code", color: "#10b981" },
  complete_code_percent: { label: "Linked Code", color: "#10b981" },
  matched_data_percent: { label: "Matched Data", color: "#0ea5e9" },
};

type RangeKey = "all" | "30d" | "7d";

function formatAxisTick(ts: number, spanMs: number): string {
  const d = new Date(ts);
  if (spanMs <= 48 * 3_600_000) {
    return d.toLocaleTimeString("en-US", {
      month: "short",
      day: "numeric",
      hour: "2-digit",
      minute: "2-digit",
    });
  }
  return formatShortDate(d.toISOString());
}

export function CompactHistoryCard({
  entries,
  versionLabel,
}: {
  entries: HistoryEntry[];
  versionLabel: string;
}) {
  const [range, setRange] = useState<RangeKey>("all");

  const { chartData, spanMs } = useMemo(() => {
    const sorted = [...entries].sort(
      (a, b) => Date.parse(a.timestamp) - Date.parse(b.timestamp),
    );
    let sliced = sorted;
    if (range !== "all" && sorted.length > 0) {
      const latestMs = Date.parse(sorted[sorted.length - 1].timestamp);
      const days = range === "30d" ? 30 : 7;
      const cutoff = latestMs - days * 86_400_000;
      const filtered = sorted.filter((e) => Date.parse(e.timestamp) >= cutoff);
      sliced = filtered.length >= 2 ? filtered : sorted.slice(-2);
    }
    const pts = sliced.map((e) => ({
      ts: Date.parse(e.timestamp),
      timestamp: e.timestamp,
      commit_sha: e.commit_sha,
      commit_message: e.commit_message,
      matched_code_percent: Number(e.measures.matched_code_percent ?? 0),
      complete_code_percent: Number(e.measures.complete_code_percent ?? 0),
      matched_data_percent: Number(e.measures.matched_data_percent ?? 0),
    }));
    const span = pts.length >= 2 ? pts[pts.length - 1].ts - pts[0].ts : 0;
    return { chartData: pts, spanMs: span };
  }, [entries, range]);

  return (
    <Card className="flex h-full min-w-0 flex-col overflow-hidden">
      <CardHeader className="flex-row flex-wrap items-center justify-between gap-2 space-y-0 pb-2">
        <div className="min-w-0 space-y-0.5">
          <CardTitle>Progress Over Time</CardTitle>
          <CardDescription className="truncate">
            {versionLabel} · {chartData.length.toLocaleString()} commits
          </CardDescription>
        </div>
        <div className="flex flex-wrap items-center gap-2.5">
          <div className="hidden items-center gap-3 text-xs text-muted-foreground sm:flex">
            <span className="inline-flex items-center gap-1.5">
              <span className="h-0.5 w-3.5 rounded-full bg-[#10b981]" />
              Matched
            </span>
            <span className="inline-flex items-center gap-1.5">
              <span className="h-0.5 w-3.5 border-t-2 border-dashed border-[#10b981]" />
              Linked
            </span>
            <span className="inline-flex items-center gap-1.5">
              <span className="h-0.5 w-3.5 rounded-full bg-[#0ea5e9]" />
              Data
            </span>
          </div>
          <TabsList aria-label="Compact history range" className="h-7">
            {(["all", "30d", "7d"] as RangeKey[]).map((r) => (
              <TabsTrigger
                key={r}
                active={range === r}
                onClick={() => setRange(r)}
                className="px-2 text-xs uppercase"
              >
                {r}
              </TabsTrigger>
            ))}
          </TabsList>
        </div>
      </CardHeader>
      <CardContent className="min-w-0 flex-1 pt-0">
        {chartData.length === 0 ? (
          <div className="flex h-[175px] items-center justify-center text-xs text-muted-foreground">
            No history recorded yet.
          </div>
        ) : (
          <ChartContainer
            config={COMPACT_CHART_CONFIG}
            className="aspect-auto h-[175px] w-full"
          >
            <LineChart
              data={chartData}
              margin={{ top: 10, right: 12, left: 4, bottom: 0 }}
            >
              <CartesianGrid vertical={false} strokeDasharray="3 3" />
              <XAxis
                dataKey="ts"
                type="number"
                domain={["dataMin", "dataMax"]}
                tickLine={false}
                axisLine={false}
                tickMargin={6}
                minTickGap={52}
                tickFormatter={(v: number) => formatAxisTick(v, spanMs)}
              />
              <YAxis
                domain={[0, 100]}
                tickLine={false}
                axisLine={false}
                tickMargin={6}
                width={46}
                tickFormatter={(v: number) => `${v}%`}
              />
              <ChartTooltip
                cursor={{ strokeWidth: 1, strokeDasharray: "3 3" }}
                content={
                  <ChartTooltipContent
                    labelFormatter={(_label, payload) => {
                      const pt = payload[0]?.payload as
                        | { commit_sha: string; timestamp: string; commit_message: string }
                        | undefined;
                      if (!pt) return "";
                      return (
                        <div className="space-y-0.5">
                          <div className="flex items-center gap-1.5">
                            <span className="font-mono text-xs font-semibold text-[#10b981]">
                              {pt.commit_sha.slice(0, 7)}
                            </span>
                            <span className="text-xs text-muted-foreground">
                              {formatShortDate(pt.timestamp)}
                            </span>
                          </div>
                          <div className="max-w-[240px] truncate text-xs font-normal text-muted-foreground">
                            {pt.commit_message}
                          </div>
                        </div>
                      );
                    }}
                    valueFormatter={(v) => formatPercent(v)}
                  />
                }
              />
              <Line
                dataKey="matched_code_percent"
                type="monotone"
                stroke="#10b981"
                strokeWidth={2}
                dot={false}
                activeDot={{ r: 3.5, strokeWidth: 0 }}
                isAnimationActive={false}
              />
              <Line
                dataKey="complete_code_percent"
                type="monotone"
                stroke="#10b981"
                strokeWidth={1.75}
                strokeDasharray="4 3"
                dot={false}
                activeDot={{ r: 3.5, strokeWidth: 0 }}
                isAnimationActive={false}
              />
              <Line
                dataKey="matched_data_percent"
                type="monotone"
                stroke="#0ea5e9"
                strokeWidth={1.75}
                dot={false}
                activeDot={{ r: 3.5, strokeWidth: 0 }}
                isAnimationActive={false}
              />
            </LineChart>
          </ChartContainer>
        )}
      </CardContent>
    </Card>
  );
}
