#!/usr/bin/env python3
"""Static lint checks for unused locals, linkage mismatches, dead declarations,
duplicate externs, and bare magic constants on typed fields.

Runs without disc images or compilers as part of `make lint`.
Use `--stats` to also print informational counts of unused #define / enum names.
"""
import argparse
import re
import sys
from collections import defaultdict
from pathlib import Path

from format import function_fragment

ROOT = Path(__file__).resolve().parents[2]
NOT_CODE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/', re.S)
INC_RE = re.compile(r'^\s*#\s*include\s+[<"]([^>"]+)[>"]', re.M)
PROTO_RE = re.compile(r'^(?!static\b|typedef\b|#|return\b|else\b)[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w+)\s*\([^;{}]*\)\s*;', re.M)
STATIC_FN_RE = re.compile(r'^static\s+(?!inline\b)[A-Za-z_][\w\s\*]*?\b([A-Za-z_]\w+)\s*\([^;{}]*\)\s*\{', re.M)
EXT_VAR_RE = re.compile(
    r'^extern\s+((?:const\s+|volatile\s+|struct\s+)?[A-Za-z_]\w*(?:\s*\*+)?)\s+([A-Za-z_]\w+)\s*(?:\[[^\]]*\])*\s*;',
    re.M,
)
DECL_RE = re.compile(
    r'^\s{4,}(?:const\s+|volatile\s+|unsigned\s+|signed\s+|struct\s+)?'
    r'(?!return\b|else\b|goto\b|case\b|typedef\b|extern\b|static\b|sizeof\b|break\b|continue\b|register\b)'
    r'([A-Za-z_]\w*)\s*(?:\*+\s*)?([A-Za-z_]\w*)(?:\s*\[[^\]]*\])*\s*;'
)
TYPE_HINTS = {
    "s8", "s16", "s32", "u8", "u16", "u32", "int", "char", "short", "long", "void",
    "u_char", "u_short", "u_int", "u_long", "VECTOR", "SVECTOR", "DVECTOR", "MATRIX",
    "RECT", "POLY_F3", "POLY_F4", "POLY_FT3", "POLY_FT4", "POLY_G3", "POLY_G4",
    "POLY_GT3", "POLY_GT4", "SPRT", "SPRT_8", "SPRT_16", "TILE", "LINE_F2", "LINE_G2",
    "DR_MODE", "DR_TPAGE", "TIM_IMAGE", "CdlLOC", "SpuCommonAttr", "SpuVoiceAttr", "SpuReverbAttr",
}
UNUSED_COMMENT_HINTS = ("unused", "not used", "left over", "reserves", "stack", "match", "kept")
BARE_CONST_RULES = [
    ("use MAGIC_NONE instead of bare 0xFF", re.compile(r'\b(?:magic|enabledMagic|summon|enemySkill)\b[^\n;]*\.id\s*[!=]=\s*(?:0x[Ff][Ff]|255)\b')),
    ("use SPELL_COUNT_INFINITE instead of bare 0xFF", re.compile(r'\b(?:allAttacksLeft|quadraAttacksLeft)\s*[!=]=\s*(?:0x[Ff][Ff]|255)\b')),
    ("use LIMIT_GAUGE_FULL instead of bare 0xFF", re.compile(r'\b(?:limitBar|limit_charge)\s*[!=]=\s*(?:0x[Ff][Ff]|255)\b')),
    ("use STAT_MAX instead of bare 255", re.compile(r'\b(?:physAttack|magAttack|physDefence|magDefence|physEvade|magEvade|dexterity|luck)\b[^\n;]*[><=]=\s*255\b')),
    ("use TEXT_GREY instead of bare 0", re.compile(r'\bs_DialogColor\s*[!=]=\s*0\b')),
    ("use FP12_ONE for the rest of a share", re.compile(r'\((?:0x1000|4096) - .*\*.*>> ?12\b|\*\s*\((?:0x1000|4096) - .*>> ?12\b')),
    ("use VIEW_WIDTH for the right edge of the screen", re.compile(r'\bSCREEN_POINT\((?:319|320),|\bright = (?:\w+ \+ )?(?:319|320);')),
]


def strip_nc(s):
    return NOT_CODE.sub(lambda m: "\n" * m.group(0).count("\n"), s)


def scope_group(rel):
    # Shared overlays use the PREVIEWS headers, also when compiled for a release.
    if rel.startswith("src/common/"):
        return "PREVIEWS"
    parts = rel.split("/")
    if len(parts) >= 2 and parts[1] in ("PREVIEWS", "SAMPLER", "retail"):
        return parts[1]
    return "common"


def extract_macro_text(raw):
    out = []
    in_m = False
    for line in raw.splitlines():
        if line.lstrip().startswith("#define"):
            in_m = True
        if in_m:
            out.append(line)
            in_m = line.rstrip().endswith("\\")
    return "\n".join(out)


def run_checks(print_stats=False):
    hdr_funcs = defaultdict(list)
    hdr_externs = {}
    hdr_includes = {}
    hdr_macros = {}

    for base in (ROOT / "include", ROOT / "src"):
        if not base.exists():
            continue
        for p in sorted(base.rglob("*.h")):
            rel = p.relative_to(ROOT).as_posix()
            if "/psxsdk/" in rel:
                continue
            raw = p.read_text(errors="replace")
            code = strip_nc(raw)
            for m in PROTO_RE.finditer(code):
                ln = code.count("\n", 0, m.start()) + 1
                hdr_funcs[m.group(1)].append((rel, ln))
            hdr_externs[rel] = {m.group(2): m.group(1).strip() for m in EXT_VAR_RE.finditer(code)}
            hdr_includes[rel] = INC_RE.findall(raw)
            hdr_macros[rel] = extract_macro_text(raw)

    def resolve_inc(from_rel, inc):
        base_dir = (ROOT / from_rel).parent
        cands = [base_dir / inc]
        grp = scope_group(from_rel)
        if grp in ("PREVIEWS", "SAMPLER", "retail"):
            cands.append(ROOT / "include" / grp / inc)
            if grp == "retail":
                cands.append(ROOT / "include" / "PREVIEWS" / inc)
        cands.append(ROOT / "include" / inc)
        cands.append(ROOT / "include" / "common" / inc)
        for c in cands:
            try:
                r = c.resolve().relative_to(ROOT.resolve()).as_posix()
                if r in hdr_externs:
                    return r
            except Exception:
                pass
        return None

    def collect_transitive_headers(start_rel, start_code):
        seen = set()
        stack = list(INC_RE.findall(start_code))
        from_map = {inc: start_rel for inc in stack}
        while stack:
            inc = stack.pop()
            parent = from_map.get(inc, start_rel)
            r = resolve_inc(parent, inc)
            if r and r not in seen:
                seen.add(r)
                for sub in hdr_includes.get(r, ()):
                    if sub not in from_map:
                        from_map[sub] = r
                    stack.append(sub)
        return seen

    errors = []
    sources = sorted((ROOT / "src").rglob("*.c"))
    fragments = {p for p in (ROOT / "src").rglob("*.inc") if function_fragment(p)}
    enclosing_headers = defaultdict(set)
    enclosing_macros = defaultdict(set)
    for p in [*sources, *sorted(fragments)]:
        rel = p.relative_to(ROOT).as_posix()
        if "/psxsdk/" in rel or rel.endswith("_assets.c"):
            continue
        raw = p.read_text(errors="replace")
        raw_lines = raw.splitlines()
        code = strip_nc(raw)
        lines = code.splitlines()
        grp = scope_group(rel)
        trans_hdrs = collect_transitive_headers(rel, raw)
        if p in fragments:
            trans_hdrs.update(enclosing_headers[p])
        elif ".inc" in raw:
            visible_macros = extract_macro_text(raw)
            for name in INC_RE.findall(raw):
                if not name.endswith(".inc"):
                    continue
                child = (p.parent / name).resolve()
                if child in fragments:
                    enclosing_headers[child].update(trans_hdrs)
                    enclosing_macros[child].add(visible_macros)
                    # A later section can use macros from earlier ones. For
                    # example, FIELD uses START_ANIM when splitting the party.
                    visible_macros += "\n" + extract_macro_text(child.read_text())

        # 1. static function contradicting a non-static header prototype
        for m in STATIC_FN_RE.finditer(code):
            fn = m.group(1)
            ln = code.count("\n", 0, m.start()) + 1
            # Ignore dual-linkage functions guarded by #ifdef/#else right above
            ctx_prev = "\n".join(raw_lines[max(0, ln - 4):ln])
            if "#ifdef" in ctx_prev or "#else" in ctx_prev:
                continue
            for hrel, hln in hdr_funcs.get(fn, ()):
                hgrp = scope_group(hrel)
                if hgrp == grp or (grp == "retail" and hgrp == "PREVIEWS"):
                    errors.append(f"{rel}:{ln}: static function `{fn}` has non-static prototype in {hrel}:{hln}")

        # 2. Dead forward function declarations in .c (only when file does not #include .c/.inc)
        includes_code = any(inc.endswith((".c", ".inc")) for inc in INC_RE.findall(raw))
        if not includes_code and p not in fragments:
            for m in PROTO_RE.finditer(code):
                fn = m.group(1)
                if fn in ("if", "while", "for", "switch"):
                    continue
                ln = code.count("\n", 0, m.start()) + 1
                if len(re.findall(r'\b' + re.escape(fn) + r'\b', code)) == 1:
                    errors.append(f"{rel}:{ln}: unused forward declaration `{fn}`")

        # 3. Duplicate extern variable already declared with identical type in an included .h
        inc_ext = {}
        for hrel in trans_hdrs:
            for vn, vt in hdr_externs[hrel].items():
                inc_ext.setdefault(vn, (vt, hrel))
        for m in EXT_VAR_RE.finditer(code):
            vt, vn = m.group(1).strip(), m.group(2)
            if vn in inc_ext and inc_ext[vn][0] == vt:
                ln = code.count("\n", 0, m.start()) + 1
                # Skip mutually exclusive #ifdef / #else branches
                ctx_pre = "\n".join(raw_lines[max(0, ln - 15):ln + 2])
                if "#ifdef" in ctx_pre and "#else" in ctx_pre:
                    continue
                errors.append(f"{rel}:{ln}: duplicate extern `{vn}` (already in {inc_ext[vn][1]})")

        # 4. Bare constants on typed fields
        for idx, line in enumerate(lines, 1):
            for msg, pat in BARE_CONST_RULES:
                if pat.search(line):
                    errors.append(f"{rel}:{idx}: {msg}")

        # 5. Unused local variables (macro-aware, #ifdef-safe via top-level `}`)
        macro_blob = extract_macro_text(raw) + "\n" + "\n".join(hdr_macros[h] for h in trans_hdrs)
        if p in fragments:
            macro_blob += "\n" + "\n".join(enclosing_macros[p])
        i, n = 0, len(lines)
        while i < n:
            if (
                lines[i]
                and not lines[i][0].isspace()
                and "{" in lines[i]
                and "(" in lines[i]
                and not lines[i].startswith(("typedef", "struct", "union", "enum", "#"))
            ):
                start = i
                j = i + 1
                while j < n and not lines[j].startswith("}"):
                    j += 1
                body = "\n".join(lines[start : j + 1])
                if "#include" not in body:
                    block_commented = False
                    for k in range(start + 1, min(j, n)):
                        rl = raw_lines[k].strip()
                        if rl.startswith("//") or rl.startswith("/*"):
                            if any(w in rl.lower() for w in UNUSED_COMMENT_HINTS):
                                block_commented = True
                            continue
                        if not rl:
                            block_commented = False
                            continue
                        m = DECL_RE.match(lines[k])
                        if not m:
                            block_commented = False
                            continue
                        ty, name = m.group(1), m.group(2)
                        if ty not in TYPE_HINTS and not ty[0].isupper():
                            continue
                        if name.startswith(("unused", "pad")) or block_commented:
                            continue
                        if any(w in raw_lines[k].lower() for w in UNUSED_COMMENT_HINTS):
                            block_commented = True
                            continue
                        if re.search(r'\b' + re.escape(name) + r'\b', macro_blob):
                            continue
                        if len(re.findall(r'\b' + re.escape(name) + r'\b', body)) == 1:
                            errors.append(f"{rel}:{k + 1}: unused local variable `{ty} {name}`")
                i = j + 1
            else:
                i += 1

    if print_stats:
        id_counts = defaultdict(int)
        guard_names = set()
        all_files = []
        for base in (ROOT / "src", ROOT / "include"):
            for p in base.rglob("*"):
                if p.suffix in (".c", ".h", ".inc") and "/psxsdk/" not in p.as_posix():
                    raw = p.read_text(errors="replace")
                    all_files.append(raw)
                    for gm in re.finditer(r'^\s*#\s*ifndef\s+([A-Za-z_]\w*)', raw, re.M):
                        guard_names.add(gm.group(1))
                    for tok in re.findall(r'\b[A-Za-z_]\w*\b', strip_nc(raw)):
                        id_counts[tok] += 1
        def_re = re.compile(r'^\s*#\s*define\s+([A-Za-z_]\w*)\b', re.M)
        enum_re = re.compile(r'\benum\b[^{;]*\{([^}]*)\}', re.S)
        seen_d, seen_e = set(), set()
        u_def = u_enum = 0
        for raw in all_files:
            code = strip_nc(raw)
            for m in def_re.finditer(code):
                nm = m.group(1)
                if nm not in guard_names and nm not in seen_d:
                    seen_d.add(nm)
                    if id_counts[nm] <= 1:
                        u_def += 1
            for m in enum_re.finditer(code):
                for item in m.group(1).split(","):
                    em = re.match(r'\s*([A-Za-z_]\w*)', item)
                    if em and em.group(1) not in seen_e:
                        seen_e.add(em.group(1))
                        if id_counts[em.group(1)] <= 1:
                            u_enum += 1
        print(f"Unused #define names (informational): {u_def} / {len(seen_d)}")
        print(f"Unused enum names (informational):    {u_enum} / {len(seen_e)}")

    return errors


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--stats", action="store_true", help="Print unused #define and enum counts")
    args = ap.parse_args()
    errors = run_checks(print_stats=args.stats)
    for e in errors:
        print(e)
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
