import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";
import { fileURLToPath } from "node:url";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const PAGES_ROOT = path.resolve(__dirname, "..");

interface CliArgs {
  outDir: string;
  envFile?: string;
  dryRun: boolean;
  concurrency: number;
}

interface UploadItem {
  key: string;
  filePath: string;
  contentType: string;
  cacheControl: string;
  size: number;
}

function parseArgs(argv: string[]): CliArgs {
  const args: CliArgs = {
    outDir: path.resolve(PAGES_ROOT, "public"),
    dryRun: false,
    concurrency: 8,
  };

  for (let i = 0; i < argv.length; i++) {
    const flag = argv[i];
    if (flag === "--dry-run") {
      args.dryRun = true;
      continue;
    }
    const next = argv[i + 1];
    if (!next) continue;
    switch (flag) {
      case "--out-dir":
        args.outDir = path.resolve(next);
        i++;
        break;
      case "--env-file":
        args.envFile = path.resolve(next);
        i++;
        break;
      case "--concurrency":
        args.concurrency = Math.max(1, Number(next) || 8);
        i++;
        break;
    }
  }
  return args;
}

function loadEnvFile(filePath: string): void {
  if (!fs.existsSync(filePath)) {
    throw new Error(`Env file not found: ${filePath}`);
  }
  const lines = fs.readFileSync(filePath, "utf8").split(/\r?\n/);
  for (const rawLine of lines) {
    const line = rawLine.trim();
    if (!line || line.startsWith("#")) continue;
    const eq = line.indexOf("=");
    if (eq === -1) continue;
    const key = line.slice(0, eq).trim();
    let val = line.slice(eq + 1).trim();
    if (
      (val.startsWith('"') && val.endsWith('"')) ||
      (val.startsWith("'") && val.endsWith("'"))
    ) {
      val = val.slice(1, -1);
    }
    if (!process.env[key]) {
      process.env[key] = val;
    }
  }
}

function contentMetaForKey(key: string): { contentType: string; cacheControl: string } {
  if (key.endsWith(".json")) {
    return {
      contentType: "application/json; charset=utf-8",
      cacheControl: "public, max-age=60",
    };
  }
  if (key.endsWith(".svg")) {
    return {
      contentType: "image/svg+xml; charset=utf-8",
      cacheControl: "public, max-age=300",
    };
  }
  if (key.endsWith(".png")) {
    return {
      contentType: "image/png",
      cacheControl: "public, max-age=300",
    };
  }
  return {
    contentType: "application/octet-stream",
    cacheControl: "public, max-age=300",
  };
}

function collectFiles(outDir: string): UploadItem[] {
  const items: UploadItem[] = [];

  const walk = (dir: string, prefix: string): void => {
    if (!fs.existsSync(dir)) return;
    for (const entry of fs.readdirSync(dir, { withFileTypes: true })) {
      const fullPath = path.join(dir, entry.name);
      const key = prefix ? `${prefix}/${entry.name}` : entry.name;
      if (entry.isDirectory()) {
        walk(fullPath, key);
      } else if (entry.isFile()) {
        const meta = contentMetaForKey(key);
        items.push({
          key,
          filePath: fullPath,
          contentType: meta.contentType,
          cacheControl: meta.cacheControl,
          size: fs.statSync(fullPath).size,
        });
      }
    }
  };

  walk(path.join(outDir, "data"), "data");
  walk(path.join(outDir, "svg"), "svg");

  const ogPath = path.join(outDir, "og.png");
  if (fs.existsSync(ogPath)) {
    const meta = contentMetaForKey("og.png");
    items.push({
      key: "og.png",
      filePath: ogPath,
      contentType: meta.contentType,
      cacheControl: meta.cacheControl,
      size: fs.statSync(ogPath).size,
    });
  }

  return items.sort((a, b) => a.key.localeCompare(b.key));
}

function sha256Hex(data: Buffer | string): string {
  return crypto.createHash("sha256").update(data).digest("hex");
}

function hmacSha256(key: Buffer | string, data: string): Buffer {
  return crypto.createHmac("sha256", key).update(data).digest();
}

function encodeObjectKey(key: string): string {
  return key
    .split("/")
    .map((segment) => encodeURIComponent(segment))
    .join("/");
}

interface UploadConfig {
  mode: "cloudflare-api" | "r2-s3";
  bucket: string;
  accountId?: string;
  apiToken?: string;
  endpoint?: string;
  accessKeyId?: string;
  secretAccessKey?: string;
}

function resolveUploadConfig(): UploadConfig {
  const bucket = process.env.R2_BUCKET_NAME;
  if (!bucket) {
    throw new Error("Missing required env var: R2_BUCKET_NAME");
  }

  const endpoint = process.env.R2_ENDPOINT?.replace(/\/+$/, "");
  const accessKeyId = process.env.R2_ACCESS_KEY_ID;
  const secretAccessKey = process.env.R2_SECRET_ACCESS_KEY;
  if (endpoint && accessKeyId && secretAccessKey) {
    return {
      mode: "r2-s3",
      bucket,
      endpoint,
      accessKeyId,
      secretAccessKey,
    };
  }

  const accountId = process.env.R2_ACCOUNT_ID;
  const apiToken = process.env.R2_API_TOKEN || process.env.CLOUDFLARE_API_TOKEN;
  if (accountId && apiToken) {
    return {
      mode: "cloudflare-api",
      bucket,
      accountId,
      apiToken,
    };
  }

  throw new Error(
    "Missing R2 credentials. Provide either (R2_ENDPOINT, R2_ACCESS_KEY_ID, R2_SECRET_ACCESS_KEY) or (R2_ACCOUNT_ID, R2_API_TOKEN).",
  );
}

async function putObjectOnce(cfg: UploadConfig, item: UploadItem, body: Buffer): Promise<void> {
  const encodedKey = encodeObjectKey(item.key);

  if (cfg.mode === "cloudflare-api") {
    const url = `https://api.cloudflare.com/client/v4/accounts/${cfg.accountId}/r2/buckets/${cfg.bucket}/objects/${encodedKey}`;
    const res = await fetch(url, {
      method: "PUT",
      headers: {
        Authorization: `Bearer ${cfg.apiToken}`,
        "Content-Type": item.contentType,
        "Cache-Control": item.cacheControl,
      },
      body: new Uint8Array(body),
    });
    if (!res.ok) {
      const detail = await res.text().catch(() => "");
      throw new Error(`HTTP ${res.status} uploading ${item.key}: ${detail.slice(0, 300)}`);
    }
    return;
  }

  const url = new URL(`${cfg.endpoint}/${cfg.bucket}/${encodedKey}`);
  const now = new Date();
  const amzDate = now.toISOString().replace(/[:-]|\.\d{3}/g, "");
  const dateStamp = amzDate.slice(0, 8);
  const payloadHash = sha256Hex(body);

  const headers: Record<string, string> = {
    "cache-control": item.cacheControl,
    "content-type": item.contentType,
    host: url.host,
    "x-amz-content-sha256": payloadHash,
    "x-amz-date": amzDate,
  };

  const signedKeys = Object.keys(headers).sort();
  const canonicalHeaders = signedKeys.map((k) => `${k}:${headers[k]}\n`).join("");
  const signedHeaders = signedKeys.join(";");
  const canonicalRequest = [
    "PUT",
    url.pathname,
    "",
    canonicalHeaders,
    signedHeaders,
    payloadHash,
  ].join("\n");

  const credentialScope = `${dateStamp}/auto/s3/aws4_request`;
  const stringToSign = [
    "AWS4-HMAC-SHA256",
    amzDate,
    credentialScope,
    sha256Hex(canonicalRequest),
  ].join("\n");

  const kDate = hmacSha256(`AWS4${cfg.secretAccessKey}`, dateStamp);
  const kRegion = hmacSha256(kDate, "auto");
  const kService = hmacSha256(kRegion, "s3");
  const kSigning = hmacSha256(kService, "aws4_request");
  const signature = crypto
    .createHmac("sha256", kSigning)
    .update(stringToSign)
    .digest("hex");

  const res = await fetch(url, {
    method: "PUT",
    headers: {
      "Cache-Control": item.cacheControl,
      "Content-Type": item.contentType,
      "X-Amz-Content-Sha256": payloadHash,
      "X-Amz-Date": amzDate,
      Authorization: `AWS4-HMAC-SHA256 Credential=${cfg.accessKeyId}/${credentialScope}, SignedHeaders=${signedHeaders}, Signature=${signature}`,
    },
    body: new Uint8Array(body),
  });

  if (!res.ok) {
    const detail = await res.text().catch(() => "");
    throw new Error(`HTTP ${res.status} uploading ${item.key}: ${detail.slice(0, 300)}`);
  }
}

async function putObjectWithRetry(cfg: UploadConfig, item: UploadItem): Promise<void> {
  const body = fs.readFileSync(item.filePath);
  const maxAttempts = 3;
  let lastError: unknown;
  for (let attempt = 1; attempt <= maxAttempts; attempt++) {
    try {
      await putObjectOnce(cfg, item, body);
      return;
    } catch (err) {
      lastError = err;
      if (attempt < maxAttempts) {
        const delayMs = 500 * attempt * attempt;
        console.warn(
          `[upload-r2] Attempt ${attempt}/${maxAttempts} failed for ${item.key}, retrying in ${delayMs}ms...`,
        );
        await new Promise((r) => setTimeout(r, delayMs));
      }
    }
  }
  throw lastError;
}

async function runPool<T>(
  items: T[],
  concurrency: number,
  worker: (item: T) => Promise<void>,
): Promise<void> {
  let cursor = 0;
  const workers = Array.from({ length: Math.min(concurrency, items.length) }, async () => {
    while (cursor < items.length) {
      const idx = cursor++;
      await worker(items[idx]);
    }
  });
  await Promise.all(workers);
}

async function main(): Promise<void> {
  const args = parseArgs(process.argv.slice(2));
  if (args.envFile) {
    loadEnvFile(args.envFile);
  }

  const items = collectFiles(args.outDir);
  if (items.length === 0) {
    throw new Error(`No generated files found under ${args.outDir} (expected data/, svg/, og.png)`);
  }

  const totalBytes = items.reduce((acc, item) => acc + item.size, 0);
  const totalMb = (totalBytes / (1024 * 1024)).toFixed(2);

  if (args.dryRun) {
    console.log(`[upload-r2] Dry run: ${items.length} files (${totalMb} MB):`);
    for (const item of items) {
      console.log(`  ${item.key} (${item.contentType}, ${item.size} bytes)`);
    }
    return;
  }

  const cfg = resolveUploadConfig();
  const startedAt = Date.now();
  console.log(
    `[upload-r2] Uploading ${items.length} files (${totalMb} MB) to R2 bucket "${cfg.bucket}" via ${cfg.mode}...`,
  );

  await runPool(items, args.concurrency, (item) => putObjectWithRetry(cfg, item));

  const elapsedSec = ((Date.now() - startedAt) / 1000).toFixed(2);
  console.log(
    `[upload-r2] Uploaded ${items.length} files (${totalMb} MB) to "${cfg.bucket}" in ${elapsedSec}s.`,
  );
}

main().catch((err) => {
  console.error(err);
  process.exit(1);
});
