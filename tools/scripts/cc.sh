#!/usr/bin/env bash
# Compile one C file the way ff7-decomp does (tools/ninja/gen.py there):
#   cpp -> tools/str (_S("...") FF7 strings) -> iconv CP932 -> cc1 -> maspsx -> as
# Usage: cc.sh <input.c> <output.o>
#
# Compiler settings are the ff7-decomp `//!` line in the first 10 lines:
#   //! PSYQ=3.3|3.5|3.6|4.0 CC1=2.6.3|2.7.2 G=<n> COMM=true O=<n> ASPSX=2.05
#       FORCE_MEM=true FORCE_ADDR=true g=false gcoff=false UNROLL=true CPU=4000 SCHEDULE=first|second
# A line `//! JP,JP_INT: PSYQ=...` replaces it for these retail releases (see -DRETAIL_<VERSION>) or demos.
# Defaults: cc1 2.7.2, -O2 -G0 -g -gcoff, maspsx --expand-div --aspsx-version=2.34.
# PSYQ=3.3 and 3.5 select cc1 2.6.3 (tools/old-gcc-2.6.3, setup_cc1_263.sh).
#
# Environment: FF7D_VERSION (SAMPLER/PREVIEWS), FF7D_CROSS (binutils prefix),
# FF7D_MODERN_CPP (a GNU cpp; default mipsel-linux-gnu-cpp or cpp-16..cpp-13),
# FF7D_CPP_FLAGS (extra cpp flags), FF7D_FUNCTION_SYMBOLS (emit weak .ent symbols),
# FF7D_OBJ_CACHE with FF7D_TOOLS_KEY (reuse objects of the same preprocessed text, see retail_match.py),
# FF7D_OBJ_CACHE_REFRESH=1 (bypass cached object and atomically replace it with a fresh compile).
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"

IN="$1"
OUT="$2"
VERSION="${FF7D_VERSION:-SAMPLER}"

CPP="${FF7D_MODERN_CPP:-}"
if [ -z "$CPP" ]; then
    for c in mipsel-linux-gnu-cpp cpp-16 cpp-15 cpp-14 cpp-13; do
        if command -v "$c" >/dev/null; then CPP="$c"; break; fi
    done
fi
[ -n "$CPP" ] || { echo "cc.sh: need a GNU cpp (brew install gcc)" >&2; exit 1; }
AS="$(command -v "${FF7D_CROSS:-mipsel-linux-gnu-}as")"

cc1=272 cc_opt=-O2 cc_gp=-G0 g_opt=-g gcoff_opt=-gcoff unroll=""
cpu=3000 schedule=""
as_flags="--expand-div --aspsx-version=2.34"
release=$(sed -n 's/.*-DRETAIL_\([A-Z0-9_]*\).*/\1/p' <<<"${FF7D_CPP_FLAGS:-}")
release=${release:-$VERSION}
params=$(awk -v release="${release%_REV1}" '
    NR > 10 { exit }
    !sub(/^\/\/!/, "") { next }
    $1 !~ /:$/ { if (common == "") common = $0; next }
    { names = "," $1; sub(/:$/, ",", names); $1 = ""
      if (release != "" && index(names, "," release ",")) own = $0 }
    END { print (own != "" ? own : common) }' "$IN")
for p in $params; do
    key=${p%%=*}; value=${p#*=}
    case "$key" in
        PSYQ)
            case "$value" in
                3.3) cc1=26;  as_flags="--expand-div --aspsx-version=2.21" ;;
                3.5) cc1=26;  as_flags="--expand-div --aspsx-version=2.34" ;;
                3.6) cc1=272; as_flags="--expand-div --aspsx-version=2.34" ;;
                4.0) cc1=272; as_flags="--expand-div --aspsx-version=2.56" ;;
                *) echo "cc.sh: unknown PSYQ $value" >&2; exit 1 ;;
            esac ;;
        ASPSX) case "$value" in 2.05) as_flags="--expand-div --aspsx-version=$value" ;; *) exit 1 ;; esac ;;
        CC1) case "$value" in 2.6.3) cc1=26 ;; 2.7.2) cc1=272 ;; *) exit 1 ;; esac ;;
        CPU) case "$value" in 3000|4000) cpu=$value ;; *) exit 1 ;; esac ;;
        SCHEDULE)
            case "$value" in
                first) schedule=-fno-schedule-insns2 ;;
                second) schedule=-fno-schedule-insns ;;
                *) echo "cc.sh: unknown scheduler pass $value" >&2; exit 1 ;;
            esac ;;
        G) cc_gp="-G$value"; as_flags="$as_flags -G$value" ;;
        COMM) [ "$value" = true ] && as_flags="$as_flags --use-comm-section --max-comm-alignment 4" ;;
        O) cc_opt="-O$value" ;;
        FORCE_MEM) [ "$value" = true ] && cc_opt="$cc_opt -fforce-mem" ;;
        FORCE_ADDR) [ "$value" = true ] && cc_opt="$cc_opt -fforce-addr" ;;
        g) [ "$value" = true ] && g_opt=-g || g_opt="" ;;
        gcoff) [ "$value" = true ] && gcoff_opt=-gcoff || gcoff_opt="" ;;
        UNROLL) [ "$value" = true ] && unroll=-funroll-loops ;;
        *) echo "cc.sh: unknown parameter $key" >&2; exit 1 ;;
    esac
done
if [ "$cc1" = 26 ]; then
    CC1="$ROOT/tools/old-gcc-2.6.3/cc1"
else
    CC1="$ROOT/tools/old-gcc/cc1"
fi
[ -x "$CC1" ] || { echo "cc.sh: missing $CC1" >&2; exit 1; }

mkdir -p "$(dirname "$OUT")"
"$CPP" ${FF7D_CPP_FLAGS:-} -I"$ROOT/include/$VERSION" -I"$ROOT/include" -I"$ROOT/include/psxsdk" \
    -I"$ROOT/assets/$VERSION" \
    -DFF7_STR -DVERSION_$VERSION \
    -MMD -MP -MF "$OUT.d" -MT "$OUT" -lang-c -undef -Wall -fno-builtin "$IN" \
    | "$ROOT/tools/str" "$VERSION" \
    | iconv -f UTF-8 -t CP932 \
    | "$ROOT/tools/str" --cp932 >"$OUT.i"

compile() {
    "$CC1" -w -quiet -mcpu="$cpu" -mgas $cc_opt $cc_gp $g_opt $gcoff_opt $unroll $schedule <"$OUT.i" \
        | "$ROOT/.venv/bin/python" "$ROOT/tools/scripts/maspsx_gp.py" $as_flags \
        | "$AS" -I"$ROOT" -I"$ROOT/include" -march=r3000 -mtune=r3000 -no-pad-sections -O1 -G0 -o "$1"
}

if [ -n "${FF7D_OBJ_CACHE:-}" ]; then
    # The key is everything that decides the object: the preprocessed text, the flags and the tools.
    # Line markers name the headers by full path. Without it all worktrees share their objects.
    LC_ALL=C sed "/^# [0-9]/s|\"$ROOT/|\"|" "$OUT.i" >"$OUT.i2" && mv "$OUT.i2" "$OUT.i"
    key=$({ echo "${FF7D_TOOLS_KEY:?} ${FF7D_FUNCTION_SYMBOLS:-} $cc1 $cpu $cc_opt $cc_gp $g_opt $gcoff_opt $unroll $schedule $as_flags"
            cat "$OUT.i"; } | shasum -a 256 | cut -c1-64)
    cached="$FF7D_OBJ_CACHE/${key:0:2}/$key.o"
    if [ ! -f "$cached" ] || [ -n "${FF7D_OBJ_CACHE_REFRESH:-}" ]; then
        mkdir -p "${cached%/*}"
        tmp="$cached.$$"
        trap 'rm -f "$tmp"' EXIT
        compile "$tmp"
        mv "$tmp" "$cached"
    fi
    cp "$cached" "$OUT"
else
    compile "$OUT"
fi
rm -f "$OUT.i"
