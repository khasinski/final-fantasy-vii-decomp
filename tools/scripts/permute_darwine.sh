#!/usr/bin/env bash
# Run a single prepared, self-contained permuter input on the shared darwine host.
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "Usage: $0 WORKSPACE ORIGINAL_C_FILE" >&2
    exit 2
fi
input=$1
for file in base.c settings.toml target.o; do
    [[ -s "$input/$file" ]] || { echo "Missing $input/$file" >&2; exit 2; }
done
params=$(head -10 "$2" | sed -n 's|^//! *||p' | head -1)
jobs=${JOBS:-4}
seconds=${SECONDS_LIMIT:-180}
if [[ ! $params =~ ^[A-Za-z0-9._=\ ]+$ || ! $jobs =~ ^[1-9][0-9]*$ || ! $seconds =~ ^[1-9][0-9]*$ ]]; then
    echo "Check the //! compiler settings, JOBS and SECONDS_LIMIT" >&2
    exit 2
fi

# Use a unique private directory. No disc, asset directory or local compile script is copied.
job=$(ssh darwine 'cd "$HOME/ff7perm" && mktemp -d retail-XXXXXXXXXX')
[[ $job =~ ^retail-[a-zA-Z0-9]{10}$ ]] || exit 1
remote="ff7perm/$job"
cleanup() {
    ssh darwine "cd '$remote' && test -f .active && cd .. && rm -r -- '$job'"
}
trap cleanup EXIT
ssh darwine "cd '$remote' && touch .active && cat >compile.sh && chmod +x compile.sh" <<'SCRIPT'
#!/usr/bin/env bash
set -eu
sourcefile=$(mktemp --suffix=.c)
trap 'rm -f -- "$sourcefile" "$3.d"' EXIT
{ cat "$(dirname "$0")/options"; cat "$1"; } >"$sourcefile"
FF7D_VERSION=PREVIEWS "$FF7ROOT/tools/scripts/cc.sh" "$sourcefile" "$3"
SCRIPT
printf '//! %s\n' "$params" | ssh darwine "cat >'$remote/options'"
scp -q "$input"/{base.c,settings.toml,target.o} "darwine:$remote/"
status=0
ssh darwine "bash -s -- '$job' '$jobs' '$seconds'" <<'SCRIPT' || status=$?
set -eu
cd "$HOME/ff7perm"
. ./env.sh
rc=0
timeout "$3" nice -n 12 .venv/bin/python -u root/tools/decomp-permuter/permuter.py "$1" \
    -j"$2" --algorithm levenshtein --stop-on-zero >"$1/log.txt" 2>&1 || rc=$?
cd "$1"
best=$(find . -maxdepth 1 -name 'output-[0-9]*' -type d | sort -V | head -1)
if [[ -n "$best" ]]; then
    cp "$best/source.c" best.c
    echo "Best score: $(cat "$best/score.txt")"
elif grep -q 'base score = [0-9]' log.txt; then
    cp base.c best.c
    grep -m1 'base score = ' log.txt
else
    tail -c 600 log.txt
    if [[ $rc == 0 ]]; then exit 1; fi
    exit "$rc"
fi
if [[ $rc != 124 ]]; then exit "$rc"; fi
SCRIPT
scp -q "darwine:$remote/log.txt" "$input/darwine.log"
if [[ $status == 0 ]]; then
    scp -q "darwine:$remote/best.c" "$input/darwine.c"
    echo "Review $input/darwine.c and verify it locally."
fi
exit "$status"
