#!/usr/bin/env python3
"""Check C/header sources in src/ and include/ for unexplained decompilation debt.

Categories checked:
  - pin: register ... __asm__("$...") / asm("$...")
  - asm: __asm__ / asm outside GTE/SDK headers
  - goto: goto statements
  - do_while_0: do { ... } while (0) outside multi-statement macros
  - empty_stmt: empty for/if bodies (for (...);, if (...) {})
  - const_if: if (0) / if (1)
  - dead_div: standalone unused division expression
  - volatile_cast: (volatile T*)& on ordinary variables
  - byte_cast: byte-pointer arithmetic casts ((u8*)ptr + ...) on structs
  - unused_field: struct/union field named unused*
  - unused_local: local variable named unused*
  - placeholder_name: var_*, temp_*, arg[0-9]+, D_8..., func_8..., unk*

Every finding must either have an explanatory comment on the same line or within
the preceding 2 lines, or match an exact per-file count in configs/debt_allowlist.json.
"""
import argparse
import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ALLOWLIST_PATH = ROOT / "configs" / "debt_allowlist.json"

KINDS = (
    "pin", "asm", "goto", "do_while_0", "empty_stmt", "const_if", "dead_div", "volatile_cast", "byte_cast",
    "unused_field", "unused_local", "placeholder_name",
)  # fmt: skip

ASM_HEADER_EXEMPT = (
    "include/psxsdk/",
    "gte.h",
    "gte_ext.h",
    "loads.h",
    "spad_stack.h",
)

RE_PIN = re.compile(r"\bregister\b[^;]*\b(?:__asm__|asm)\s*\(")
RE_ASM = re.compile(r"\b(?:__asm__|asm)\b\s*(?:volatile\b\s*)?\(")
RE_GOTO = re.compile(r"\bgoto\s+[A-Za-z_]\w*\s*;")
RE_DO_WHILE_0 = re.compile(r"\bwhile\s*\(\s*0\s*\)")
RE_CONST_IF = re.compile(r"\bif\s*\(\s*[01]\s*\)")
RE_DEAD_DIV = re.compile(r"^\s*(?:\(void\)\s*)?[A-Za-z_]\w*\s*/\s*[A-Za-z0-9_]+\s*;")
RE_VOLATILE_CAST = re.compile(r"\(\s*volatile\b[^)]*\*\s*\)\s*&")
RE_BYTE_CAST = re.compile(r"\(\s*(?:const\s+)?(?:u8|s8|unsigned\s+char|char)\s*\*\s*\)\s*(?:&[A-Za-z_]\w*(?:->[A-Za-z_]\w*|\.[A-Za-z_]\w*)*|[A-Za-z_]\w*(?:->[A-Za-z_]\w*|\.[A-Za-z_]\w*)*)\s*(?:\+(?!\+)|-(?![->]))")
RE_UNUSED_LOCAL = re.compile(r"^\s{4,}(?:volatile\s+|const\s+|struct\s+|static\s+)?[A-Za-z_]\w*\s*\*?\s+\bunused[A-Za-z0-9_]*\b")
RE_PLACEHOLDER = re.compile(r"\b(?:var_[A-Za-z0-9_]+|temp_[A-Za-z0-9_]+|arg[0-9]+|D_8[0-9A-Fa-f]{7}|func_8[0-9A-Fa-f]{7}|unk_?[0-9A-Fa-f]+)\b")


def is_empty_ctrl_stmt(code_lines, comment_flags, idx):
    """Detect empty if/for bodies (semicolon or empty braces, single or next line).
    Excludes while (...) spin-wait loops (CD/DMA/GPU/VSync polling) and commented
    timeline wait phases (`if (...frame...) { // wait }`)."""
    line = code_lines[idx]
    m = re.search(r"\b(if|for)\s*\(", line)
    if not m:
        return False
    is_if = m.group(1) == "if"
    # Walk balanced parens starting from '('
    pos = m.end() - 1
    depth = 0
    cur_idx = idx
    cond_parts = []
    while cur_idx < len(code_lines) and cur_idx <= idx + 3:
        s = code_lines[cur_idx]
        j = pos if cur_idx == idx else 0
        while j < len(s):
            if s[j] == "(":
                depth += 1
            elif s[j] == ")":
                depth -= 1
                if depth == 0:
                    cond = " ".join(cond_parts) + " " + s[:j]
                    rest = s[j + 1 :].strip()
                    if rest == ";":
                        return True
                    if rest == "{}" or rest == "{ }":
                        return True
                    if rest == "{":
                        # Check if next non-empty code line is '}'
                        k = cur_idx + 1
                        while k < len(code_lines) and not code_lines[k].strip():
                            k += 1
                        if k < len(code_lines) and code_lines[k].strip().startswith("}"):
                            if is_if and re.search(r"\bframe\b", cond):
                                if any(comment_flags[c] for c in range(cur_idx, k)):
                                    return False
                            return True
                    return False
            j += 1
        cond_parts.append(s[pos if cur_idx == idx else 0 :])
        cur_idx += 1
    return False


def strip_comments_and_strings(line, in_block):
    """Return (code_only, has_comment, new_in_block)."""
    out = []
    i = 0
    n = len(line)
    has_comment = False
    in_str = None
    while i < n:
        if in_block:
            has_comment = True
            end = line.find("*/", i)
            if end == -1:
                return "".join(out), True, True
            i = end + 2
            in_block = False
            continue
        ch = line[i]
        if in_str:
            if ch == "\\" and i + 1 < n:
                i += 2
                continue
            if ch == in_str:
                in_str = None
            i += 1
            continue
        if ch in ('"', "'"):
            in_str = ch
            out.append(ch)
            i += 1
        elif ch == "/" and i + 1 < n and line[i + 1] == "/":
            has_comment = True
            break
        elif ch == "/" and i + 1 < n and line[i + 1] == "*":
            has_comment = True
            in_block = True
            i += 2
        else:
            out.append(ch)
            i += 1
    return "".join(out), has_comment, in_block


def is_asm_exempt(rel):
    return any(rel.startswith(p) or rel.endswith(p) for p in ASM_HEADER_EXEMPT)


def has_nearby_comment(lines, has_comment_flags, idx):
    """True if line idx or one of the 2 preceding lines has a comment."""
    for j in range(max(0, idx - 2), idx + 1):
        if has_comment_flags[j]:
            # Ignore //! compiler directives
            if lines[j].lstrip().startswith("//!"):
                continue
            return True
    return False


def scan_file(path):
    rel = path.relative_to(ROOT).as_posix()
    lines = path.read_text(errors="replace").splitlines()
    code_lines = []
    comment_flags = []
    in_block = False
    in_macro = []
    macro_cont = False
    for line in lines:
        code, has_c, in_block = strip_comments_and_strings(line, in_block)
        code_lines.append(code)
        comment_flags.append(has_c)
        is_m = macro_cont or code.lstrip().startswith("#define")
        in_macro.append(is_m)
        macro_cont = is_m and line.rstrip().endswith("\\")

    re_struct_open = re.compile(r"\b(?:struct|union)\b[^{;()]*\{")
    brace_depth = 0
    struct_stack = []
    prev_nonempty = ""
    findings = []
    asm_exempt = is_asm_exempt(rel)
    is_psxsdk = "/psxsdk/" in rel or rel.startswith("include/psxsdk/")
    for idx, code in enumerate(code_lines):
        stripped = code.strip()
        if not stripped:
            continue
        in_struct = bool(struct_stack)
        opens = code.count("{")
        closes = code.count("}")
        if opens and not in_macro[idx]:
            if re_struct_open.search(code) or (
                stripped.startswith("{")
                and re.search(r"\b(?:struct|union)\b", prev_nonempty)
                and ";" not in prev_nonempty
            ):
                struct_stack.append(brace_depth + 1)
        if not in_macro[idx]:
            brace_depth += opens - closes
            while struct_stack and brace_depth < struct_stack[-1]:
                struct_stack.pop()
            prev_nonempty = stripped
        ln = idx + 1
        explained = has_nearby_comment(lines, comment_flags, idx)

        if RE_PIN.search(code):
            findings.append(("pin", rel, ln, explained, lines[idx].strip()))
        elif not asm_exempt and RE_ASM.search(code):
            findings.append(("asm", rel, ln, explained, lines[idx].strip()))

        if RE_GOTO.search(code):
            findings.append(("goto", rel, ln, explained, lines[idx].strip()))

        if RE_DO_WHILE_0.search(code) and not in_macro[idx]:
            # Also check for a comment above the matching 'do {' within 16 lines
            dw_exp = explained
            if not dw_exp:
                for back in range(1, min(18, idx + 1)):
                    if re.search(r"\bdo\s*\{", code_lines[idx - back]):
                        dw_exp = has_nearby_comment(lines, comment_flags, idx - back)
                        break
            findings.append(("do_while_0", rel, ln, dw_exp, lines[idx].strip()))

        if is_empty_ctrl_stmt(code_lines, comment_flags, idx):
            findings.append(("empty_stmt", rel, ln, explained, lines[idx].strip()))

        if RE_CONST_IF.search(code):
            findings.append(("const_if", rel, ln, explained, lines[idx].strip()))

        if RE_DEAD_DIV.search(code):
            findings.append(("dead_div", rel, ln, explained, lines[idx].strip()))

        if RE_VOLATILE_CAST.search(code):
            findings.append(("volatile_cast", rel, ln, explained, lines[idx].strip()))

        if RE_BYTE_CAST.search(code) and not is_psxsdk:
            findings.append(("byte_cast", rel, ln, explained, lines[idx].strip()))

        if RE_UNUSED_LOCAL.search(code) and not code.strip().startswith("return"):
            kind = "unused_field" if in_struct else "unused_local"
            findings.append((kind, rel, ln, explained, lines[idx].strip()))

        if not is_psxsdk:
            m = RE_PLACEHOLDER.search(code)
            if m:
                findings.append(("placeholder_name", rel, ln, explained, f"{m.group(0)}: {lines[idx].strip()}"))

    return findings


def scan_all():
    all_findings = []
    for base in (ROOT / "src", ROOT / "include"):
        if not base.exists():
            continue
        for p in sorted(base.rglob("*")):
            if p.suffix in (".c", ".h", ".inc") and p.is_file():
                all_findings.extend(scan_file(p))
    return all_findings


def check(strict=True):
    findings = scan_all()
    allowlist = json.loads(ALLOWLIST_PATH.read_text()) if ALLOWLIST_PATH.exists() else {}
    # Allowlist structure: { kind: { rel_path: { "count": int, "reason": str } } }
    counts_by_kind_file = collections.Counter()
    unexplained_by_kind_file = collections.defaultdict(list)
    for kind, rel, ln, explained, text in findings:
        counts_by_kind_file[(kind, rel)] += 1
        if not explained:
            unexplained_by_kind_file[(kind, rel)].append((ln, text))

    errors = []
    # Check every unexplained finding is covered by allowlist with exact count
    for (kind, rel), items in sorted(unexplained_by_kind_file.items()):
        entry = allowlist.get(kind, {}).get(rel)
        if not entry:
            for ln, text in items:
                errors.append(f"UNEXPLAINED [{kind}] {rel}:{ln}: {text[:80]}")
        else:
            expected = entry["count"]
            actual = counts_by_kind_file[(kind, rel)]
            if actual > expected:
                errors.append(
                    f"EXCEEDED ALLOWLIST [{kind}] {rel}: found {actual}, allowed {expected}"
                )
    # Also check allowlist entries for stale/exceeded counts
    for kind, files in sorted(allowlist.items()):
        for rel, entry in sorted(files.items()):
            actual = counts_by_kind_file[(kind, rel)]
            expected = entry["count"]
            if actual != expected:
                errors.append(
                    f"ALLOWLIST COUNT MISMATCH [{kind}] {rel}: actual {actual} != allowlist {expected}"
                )
    return findings, errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--report", action="store_true", help="Print summary and unexplained findings")
    args = ap.parse_args()
    findings, errors = check()
    by_kind = collections.Counter(f[0] for f in findings)
    unexp_kind = collections.Counter(f[0] for f in findings if not f[3])
    if args.report:
        allowlist = json.loads(ALLOWLIST_PATH.read_text()) if ALLOWLIST_PATH.exists() else {}
        inline_kind = collections.Counter(f[0] for f in findings if f[3])
        allow_kind = collections.Counter()
        still_unexp_kind = collections.Counter()
        for kind, rel, ln, explained, text in findings:
            if explained:
                continue
            entry = allowlist.get(kind, {}).get(rel)
            if entry and entry.get("reason"):
                allow_kind[kind] += 1
            else:
                still_unexp_kind[kind] += 1
        print(f"{'Kind':18s} | {'Total':>6s} | {'Inline':>6s} | {'Allowlist':>9s} | {'Unexplained':>11s}")
        print("-" * 64)
        for k in sorted(by_kind):
            print(f"{k:18s} | {by_kind[k]:6d} | {inline_kind[k]:6d} | {allow_kind[k]:9d} | {still_unexp_kind[k]:11d}")
        print(
            f"{'TOTAL':18s} | {len(findings):6d} | {sum(inline_kind.values()):6d} | "
            f"{sum(allow_kind.values()):9d} | {sum(still_unexp_kind.values()):11d}"
        )
        if errors:
            print(f"\nErrors ({len(errors)}), first 40:")
            for e in errors[:40]:
                print(" ", e)
        return 0
    if errors:
        for e in errors[:50]:
            print(e, file=sys.stderr)
        if len(errors) > 50:
            print(f"... and {len(errors) - 50} more", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
