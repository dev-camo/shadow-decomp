import { Cell, Label, Pie, PieChart } from "recharts";
import { formatBytes, formatPercent } from "../lib/format.ts";
import type { CategorySummary, Measures } from "../lib/types.ts";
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
  type ChartConfig,
} from "./ui/chart.tsx";

interface CategoryPanelProps {
  overall: Measures;
  categories: CategorySummary[];
  activeCategory: string | null;
  onSelectCategory: (id: string | null) => void;
}

const SLICE_PALETTE = [
  "#10b981", // emerald
  "#0ea5e9", // sky
  "#8b5cf6", // violet
  "#f59e0b", // amber
  "#ec4899", // pink
  "#06b6d4", // cyan
  "#6366f1", // indigo
];

interface PieSlice {
  id: string | null;
  key: string;
  name: string;
  fullName: string;
  value: number;
  matchedPercent: number;
  color: string;
  clickable: boolean;
}

export function CategoryPanel({
  overall,
  categories,
  activeCategory,
  onSelectCategory,
}: CategoryPanelProps) {
  const primaryCategories = categories.filter(
    (c) => !/subset of/i.test(c.name),
  );
  const configuredCodeSum = primaryCategories.reduce(
    (acc, c) => acc + c.measures.total_code,
    0,
  );
  const unconfiguredCode = Math.max(0, overall.total_code - configuredCodeSum);

  const slices: PieSlice[] = primaryCategories.map((cat, idx) => ({
    id: cat.id,
    key: cat.id,
    name: cat.name.replace(/\s*\([^)]*\)\s*$/, ""),
    fullName: cat.name,
    value: cat.measures.total_code,
    matchedPercent: cat.measures.matched_code_percent,
    color: SLICE_PALETTE[idx % SLICE_PALETTE.length],
    clickable: true,
  }));

  if (unconfiguredCode > 0) {
    slices.push({
      id: null,
      key: "unconfigured",
      name: "Unconfigured",
      fullName: "Unconfigured / auto-split units",
      value: unconfiguredCode,
      matchedPercent: 0,
      color: "#475569",
      clickable: false,
    });
  }

  const chartConfig: ChartConfig = Object.fromEntries(
    slices.map((s) => [s.key, { label: s.name, color: s.color }]),
  );

  const selectedCat = categories.find((c) => c.id === activeCategory) ?? null;
  const centerValue = selectedCat
    ? formatBytes(selectedCat.measures.total_code)
    : formatBytes(overall.total_code);
  const centerLabel = selectedCat
    ? selectedCat.name.replace(/\s*\([^)]*\)\s*$/, "")
    : "Total Code";

  return (
    <Card className="flex h-full min-w-0 flex-col">
      <CardHeader className="flex-row items-center justify-between gap-2 space-y-0 pb-1">
        <div className="min-w-0 space-y-0.5">
          <CardTitle>Categories</CardTitle>
          <CardDescription>Ring = share of code size · Click to filter</CardDescription>
        </div>
        {activeCategory && (
          <button
            type="button"
            onClick={() => onSelectCategory(null)}
            className="cursor-pointer text-xs font-medium text-primary hover:underline"
          >
            Reset
          </button>
        )}
      </CardHeader>

      <CardContent className="flex flex-1 items-center justify-center pt-0">
        <ChartContainer
          config={chartConfig}
          className="mx-auto aspect-square h-[196px] w-[196px]"
        >
          <PieChart>
            <ChartTooltip
              content={({ active, payload }) => {
                if (!active || !payload?.length) return null;
                const slice = payload[0]?.payload as PieSlice | undefined;
                if (!slice) return null;
                return (
                  <div className="grid min-w-[11rem] gap-1 rounded-lg border border-border/80 bg-popover px-3 py-2 text-xs text-popover-foreground shadow-lg">
                    <div className="flex items-center gap-1.5 font-medium text-foreground">
                      <span
                        className="h-2 w-2 shrink-0 rounded-[2px]"
                        style={{ backgroundColor: slice.color }}
                      />
                      <span className="truncate">{slice.name}</span>
                    </div>
                    <div className="flex items-center justify-between gap-3 text-xs text-muted-foreground">
                      <span>Code size</span>
                      <span className="font-mono font-medium text-foreground">
                        {formatBytes(slice.value)}
                      </span>
                    </div>
                    {slice.clickable && (
                      <div className="flex items-center justify-between gap-3 text-xs text-muted-foreground">
                        <span>Matched</span>
                        <span className="font-mono font-semibold text-[#10b981]">
                          {formatPercent(slice.matchedPercent)}
                        </span>
                      </div>
                    )}
                  </div>
                );
              }}
            />
            <Pie
              data={slices}
              dataKey="value"
              nameKey="name"
              innerRadius={56}
              outerRadius={82}
              strokeWidth={2}
              stroke="var(--card)"
              isAnimationActive={false}
              onClick={(_data, index) => {
                const slice = slices[index];
                if (!slice || !slice.clickable) {
                  onSelectCategory(null);
                  return;
                }
                onSelectCategory(activeCategory === slice.id ? null : slice.id);
              }}
            >
              {slices.map((slice) => {
                const dimmed =
                  activeCategory !== null && slice.id !== activeCategory;
                return (
                  <Cell
                    key={slice.key}
                    fill={slice.color}
                    fillOpacity={dimmed ? 0.25 : 1}
                    className="cursor-pointer outline-none"
                  />
                );
              })}
              <Label
                content={({ viewBox }) => {
                  if (!viewBox || !("cx" in viewBox) || !("cy" in viewBox)) {
                    return null;
                  }
                  const cx = viewBox.cx ?? 0;
                  const cy = viewBox.cy ?? 0;
                  return (
                    <text
                      x={cx}
                      y={cy}
                      textAnchor="middle"
                      dominantBaseline="middle"
                    >
                      <tspan
                        x={cx}
                        y={cy - 4}
                        className="fill-foreground font-mono text-sm font-bold"
                      >
                        {centerValue}
                      </tspan>
                      <tspan
                        x={cx}
                        y={cy + 14}
                        className="fill-muted-foreground text-[11px]"
                      >
                        {centerLabel.length > 14
                          ? `${centerLabel.slice(0, 13)}…`
                          : centerLabel}
                      </tspan>
                    </text>
                  );
                }}
              />
            </Pie>
          </PieChart>
        </ChartContainer>
      </CardContent>
    </Card>
  );
}
