export interface VersionConfig {
  id: string;
  label: string;
  region: string;
}

export interface BadgeConfig {
  slug: string;
  label: string;
  measure: string;
  color: string;
  labelColor?: string;
}

export interface ProjectConfig {
  name: string;
  owner: string;
  repo: string;
  repoUrl: string;
  siteUrl: string;
  dataBaseUrl?: string;
  seedHistoryUrlTemplate?: string;
  defaultVersion: string;
  versions: VersionConfig[];
  badges: BadgeConfig[];
}

export interface Measures {
  fuzzy_match_percent: number;
  total_code: number;
  matched_code: number;
  matched_code_percent: number;
  total_data: number;
  matched_data: number;
  matched_data_percent: number;
  total_functions: number;
  matched_functions: number;
  matched_functions_percent: number;
  complete_code: number;
  complete_code_percent: number;
  complete_data: number;
  complete_data_percent: number;
  total_units: number;
  complete_units: number;
  complete_units_percent: number;
}

export interface CategorySummary {
  id: string;
  name: string;
  measures: Measures;
}

export interface CommitInfo {
  sha: string;
  message: string;
  timestamp: string;
}

export interface VersionSummary {
  version: VersionConfig;
  commit: CommitInfo;
  measures: Measures;
  categories: CategorySummary[];
}

export interface UnitEntry {
  name: string;
  code: number;
  matchedCode: number;
  data: number;
  matchedData: number;
  fuzzy: number;
  linked: boolean;
  sourcePath: string | null;
  categories: string[];
  totalFunctions: number;
  matchedFunctions: number;
}

/** Compact tuple: [displayName, sizeBytes, fuzzyMatchPercent] */
export type FunctionTuple = [name: string, size: number, fuzzy: number];

export type UnitFunctionsMap = Record<string, FunctionTuple[]>;

export interface HistoryEntry {
  timestamp: string;
  commit_sha: string;
  commit_message: string;
  measures: Omit<Measures, "complete_units_percent"> & {
    complete_units_percent?: number;
  };
}

export interface SiteManifest {
  project: ProjectConfig;
  generatedAt: string;
  availableVersions: string[];
  commit: CommitInfo;
}

/** Raw objdiff-cli report.json (schema v2) types */
export interface RawMeasures {
  fuzzy_match_percent?: number;
  total_code?: string | number;
  matched_code?: string | number;
  matched_code_percent?: number;
  total_data?: string | number;
  matched_data?: string | number;
  matched_data_percent?: number;
  total_functions?: number;
  matched_functions?: number;
  matched_functions_percent?: number;
  complete_code?: string | number;
  complete_code_percent?: number;
  complete_data?: string | number;
  complete_data_percent?: number;
  total_units?: number;
  complete_units?: number;
}

export interface RawFunction {
  name: string;
  size?: string | number;
  fuzzy_match_percent?: number;
  metadata?: {
    demangled_name?: string;
    virtual_address?: string | number;
  };
}

export interface RawUnit {
  name: string;
  measures?: RawMeasures;
  functions?: RawFunction[];
  metadata?: {
    complete?: boolean;
    source_path?: string;
    progress_categories?: string[];
    auto_generated?: boolean;
  };
}

export interface RawCategory {
  id: string;
  name: string;
  measures?: RawMeasures;
}

export interface RawReport {
  version?: number;
  measures?: RawMeasures;
  categories?: RawCategory[];
  units?: RawUnit[];
}
