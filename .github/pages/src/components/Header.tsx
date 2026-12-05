import { ExternalLink, Moon, Sun } from "lucide-react";
import type { ProjectConfig } from "../lib/types.ts";
import { cn } from "../lib/utils.ts";
import { Button, buttonVariants } from "./ui/button.tsx";
import { TabsList, TabsTrigger } from "./ui/tabs.tsx";

interface HeaderProps {
  project: ProjectConfig;
  availableVersions: string[];
  activeVersion: string;
  darkMode: boolean;
  onSelectVersion: (version: string) => void;
  onToggleTheme: () => void;
}

function RegionFlag({ region }: { region: string }) {
  if (/usa/i.test(region)) {
    return (
      <svg
        viewBox="0 0 18 12"
        className="h-3 w-[18px] shrink-0 rounded-[2px] ring-1 ring-black/15"
        aria-hidden="true"
      >
        <rect width="18" height="12" fill="#b22234" />
        <path
          d="M0 1.85h18M0 4.3h18M0 6.75h18M0 9.2h18M0 11.1h18"
          stroke="#fff"
          strokeWidth="1"
        />
        <rect width="7.5" height="6.5" fill="#3c3b6e" />
      </svg>
    );
  }
  if (/japan/i.test(region)) {
    return (
      <svg
        viewBox="0 0 18 12"
        className="h-3 w-[18px] shrink-0 rounded-[2px] ring-1 ring-black/15"
        aria-hidden="true"
      >
        <rect width="18" height="12" fill="#fff" />
        <circle cx="9" cy="6" r="3.4" fill="#bc002d" />
      </svg>
    );
  }
  if (/europe|pal/i.test(region)) {
    return (
      <svg
        viewBox="0 0 18 12"
        className="h-3 w-[18px] shrink-0 rounded-[2px] ring-1 ring-black/15"
        aria-hidden="true"
      >
        <rect width="18" height="12" fill="#003399" />
        <circle
          cx="9"
          cy="6"
          r="3.4"
          fill="none"
          stroke="#ffcc00"
          strokeWidth="1"
          strokeDasharray="0.9 0.9"
        />
      </svg>
    );
  }
  return null;
}

export function Header({
  project,
  availableVersions,
  activeVersion,
  darkMode,
  onSelectVersion,
  onToggleTheme,
}: HeaderProps) {
  const versions = project.versions.filter((v) =>
    availableVersions.includes(v.id),
  );

  return (
    <header className="sticky top-0 z-30 border-b border-border bg-background/85 backdrop-blur-md">
      <div className="mx-auto flex max-w-7xl flex-wrap items-center justify-between gap-3 px-4 py-2.5 sm:px-6">
        <div className="flex items-center gap-3">
          <img
            src="./favicon.png"
            alt={project.name}
            className="h-9 w-9 rounded-lg border border-border/70 object-cover shadow-2xs"
          />
          <div>
            <h1 className="text-sm font-semibold tracking-tight text-foreground leading-tight sm:text-base">
              {project.name}
            </h1>
            <p className="text-xs text-muted-foreground">
              {project.owner}/{project.repo}
            </p>
          </div>
        </div>

        <div className="flex flex-wrap items-center gap-2">
          {versions.length > 1 && (
            <TabsList aria-label="Game region and version">
              {versions.map((ver) => {
                const selected = ver.id === activeVersion;
                return (
                  <TabsTrigger
                    key={ver.id}
                    active={selected}
                    title={`${ver.region} (${ver.label})`}
                    onClick={() => onSelectVersion(ver.id)}
                    className={cn(
                      "gap-1.5 px-2.5",
                      selected &&
                        "bg-primary text-primary-foreground hover:text-primary-foreground",
                    )}
                  >
                    <RegionFlag region={ver.region} />
                    <span className="font-mono text-xs">{ver.label}</span>
                  </TabsTrigger>
                );
              })}
            </TabsList>
          )}

          <Button
            variant="outline"
            size="icon"
            onClick={onToggleTheme}
            title={darkMode ? "Switch to light theme" : "Switch to dark theme"}
            aria-label={darkMode ? "Switch to light theme" : "Switch to dark theme"}
          >
            {darkMode ? (
              <Sun className="h-4 w-4" />
            ) : (
              <Moon className="h-4 w-4" />
            )}
          </Button>

          <a
            href={project.repoUrl}
            target="_blank"
            rel="noreferrer"
            className={buttonVariants({ variant: "outline", size: "default" })}
          >
            <svg className="h-3.5 w-3.5" viewBox="0 0 24 24" fill="currentColor" aria-hidden="true">
              <path d="M12 .5C5.65.5.5 5.65.5 12c0 5.08 3.29 9.39 7.86 10.91.58.11.79-.25.79-.56 0-.28-.01-1.02-.02-2-3.2.7-3.88-1.54-3.88-1.54-.52-1.33-1.28-1.69-1.28-1.69-1.05-.72.08-.7.08-.7 1.16.08 1.77 1.19 1.77 1.19 1.03 1.77 2.7 1.26 3.36.96.1-.75.4-1.26.73-1.55-2.55-.29-5.24-1.28-5.24-5.69 0-1.26.45-2.29 1.19-3.09-.12-.29-.52-1.46.11-3.05 0 0 .97-.31 3.18 1.18a11.06 11.06 0 0 1 5.79 0c2.21-1.49 3.18-1.18 3.18-1.18.63 1.59.23 2.76.11 3.05.74.8 1.19 1.83 1.19 3.09 0 4.42-2.69 5.39-5.26 5.68.41.36.78 1.06.78 2.14 0 1.54-.01 2.79-.01 3.17 0 .31.21.68.8.56A11.51 11.51 0 0 0 23.5 12C23.5 5.65 18.35.5 12 .5z" />
            </svg>
            <span className="hidden sm:inline">GitHub</span>
            <ExternalLink className="h-3 w-3 opacity-60" />
          </a>
        </div>
      </div>
    </header>
  );
}
