export type TokenKind =
  | "plain"
  | "comment"
  | "string"
  | "keyword"
  | "type"
  | "number"
  | "preproc";

export interface CodeToken {
  kind: TokenKind;
  text: string;
}

const KEYWORDS = new Set([
  "alignas", "alignof", "asm", "__asm", "auto", "break", "case", "catch",
  "class", "const", "constexpr", "continue", "default", "delete", "do",
  "else", "enum", "explicit", "extern", "false", "for", "friend", "goto",
  "if", "inline", "mutable", "namespace", "new", "noexcept", "nullptr",
  "NULL", "operator", "private", "protected", "public", "register",
  "reinterpret_cast", "return", "sizeof", "static", "static_cast",
  "dynamic_cast", "const_cast", "struct", "switch", "template", "this",
  "throw", "true", "try", "typedef", "typeid", "typename", "union",
  "using", "virtual", "volatile", "while",
]);

const TYPES = new Set([
  "void", "bool", "BOOL", "char", "short", "int", "long", "float", "double",
  "signed", "unsigned", "size_t", "ptrdiff_t", "intptr_t", "uintptr_t",
  "u8", "u16", "u32", "u64", "s8", "s16", "s32", "s64", "f32", "f64",
  "vu8", "vu16", "vu32", "vs8", "vs16", "vs32", "vf32", "vf64",
  "int8_t", "int16_t", "int32_t", "int64_t",
  "uint8_t", "uint16_t", "uint32_t", "uint64_t",
]);

const IDENT_RE = /^[A-Za-z_][A-Za-z0-9_]*/;
const NUM_RE = /^(?:0x[0-9a-fA-F]+|0b[01]+|\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)[uUlLfF]*/;

/**
 * Lightweight line-by-line C/C++ tokenizer that preserves multi-line block
 * comments across lines and has zero external dependencies.
 */
export function tokenizeCppLines(source: string): CodeToken[][] {
  const rawLines = source.replace(/\r\n/g, "\n").split("\n");
  const result: CodeToken[][] = [];
  let inBlockComment = false;

  for (const line of rawLines) {
    const tokens: CodeToken[] = [];
    let i = 0;
    const len = line.length;

    const push = (kind: TokenKind, text: string) => {
      if (!text) return;
      const prev = tokens[tokens.length - 1];
      if (prev && prev.kind === kind) prev.text += text;
      else tokens.push({ kind, text });
    };

    if (!inBlockComment && /^\s*#/.test(line)) {
      // Preprocessor line: highlight directive, keep trailing line comments distinct
      const commentIdx = line.indexOf("//");
      if (commentIdx !== -1) {
        push("preproc", line.slice(0, commentIdx));
        push("comment", line.slice(commentIdx));
      } else {
        push("preproc", line);
      }
      result.push(tokens);
      continue;
    }

    while (i < len) {
      if (inBlockComment) {
        const end = line.indexOf("*/", i);
        if (end === -1) {
          push("comment", line.slice(i));
          i = len;
        } else {
          push("comment", line.slice(i, end + 2));
          i = end + 2;
          inBlockComment = false;
        }
        continue;
      }

      const ch = line[i];
      const next = line[i + 1];

      if (ch === "/" && next === "/") {
        push("comment", line.slice(i));
        break;
      }

      if (ch === "/" && next === "*") {
        const end = line.indexOf("*/", i + 2);
        if (end === -1) {
          push("comment", line.slice(i));
          inBlockComment = true;
          break;
        }
        push("comment", line.slice(i, end + 2));
        i = end + 2;
        continue;
      }

      if (ch === '"' || ch === "'") {
        let j = i + 1;
        while (j < len) {
          if (line[j] === "\\") j += 2;
          else if (line[j] === ch) {
            j += 1;
            break;
          } else {
            j += 1;
          }
        }
        push("string", line.slice(i, j));
        i = j;
        continue;
      }

      if (/[0-9]/.test(ch)) {
        const m = line.slice(i).match(NUM_RE);
        if (m) {
          push("number", m[0]);
          i += m[0].length;
          continue;
        }
      }

      if (/[A-Za-z_]/.test(ch)) {
        const m = line.slice(i).match(IDENT_RE);
        if (m) {
          const word = m[0];
          if (KEYWORDS.has(word)) push("keyword", word);
          else if (TYPES.has(word)) push("type", word);
          else push("plain", word);
          i += word.length;
          continue;
        }
      }

      push("plain", ch);
      i += 1;
    }

    result.push(tokens);
  }

  return result;
}

export const TOKEN_CLASSES: Record<TokenKind, string> = {
  plain: "text-foreground",
  comment: "text-slate-500 italic dark:text-slate-500",
  string: "text-amber-700 dark:text-amber-300",
  keyword: "text-violet-700 font-medium dark:text-violet-400",
  type: "text-sky-700 dark:text-sky-400",
  number: "text-emerald-700 dark:text-emerald-400",
  preproc: "text-teal-700 dark:text-teal-400",
};
