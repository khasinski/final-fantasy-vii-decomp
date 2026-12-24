#!/usr/bin/env bash
# Run a single prepared, self-contained permuter input on a remote SSH host.
set -euo pipefail

if [[ $# != 2 ]]; then
    echo "Usage: PERMUTE_HOST=<ssh-host> [PERMUTE_DIR=ff7perm] $0 WORKSPACE ORIGINAL_C_FILE" >&2
    exit 2
fi
host=${PERMUTE_HOST:-}
if [[ -z "$host" || ! $host =~ ^[A-Za-z0-9._@-]+$ ]]; then
    echo "Set PERMUTE_HOST to the SSH host running decomp-permuter" >&2
    exit 2
fi
perm_dir=${PERMUTE_DIR:-ff7perm}
if [[ ! $perm_dir =~ ^[A-Za-z0-9._/-]+$ || $perm_dir == *..* ]]; then
    echo "Check PERMUTE_DIR" >&2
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
job=$(ssh "$host" "cd \"\$HOME/$perm_dir\" && mktemp -d retail-XXXXXXXXXX")
[[ $job =~ ^retail-[a-zA-Z0-9]{10}$ ]] || exit 1
remote="$perm_dir/$job"
cleanup() {
    ssh "$host" "cd '$remote' && test -f .active && cd .. && rm -r -- '$job'"
}
trap cleanup EXIT
ssh "$host" "cd '$remote' && touch .active && cat >compile.sh && chmod +x compile.sh" <<'SCRIPT'
#!/usr/bin/env bash
set -eu
sourcefile=$(mktemp --suffix=.c)
trap 'rm -f -- "$sourcefile" "$3.d"' EXIT
{ cat "$(dirname "$0")/options"; cat "$1"; } >"$sourcefile"
FF7D_VERSION=PREVIEWS "$FF7ROOT/tools/scripts/cc.sh" "$sourcefile" "$3"
SCRIPT
printf '//! %s\n' "$params" | ssh "$host" "cat >'$remote/options'"
scp -q "$input"/{base.c,settings.toml,target.o} "$host:$remote/"
status=0
ssh "$host" "bash -s -- '$perm_dir' '$job' '$jobs' '$seconds'" <<'SCRIPT' || status=$?
set -eu
cd "$HOME/$1"
. ./env.sh
rc=0
timeout "$4" nice -n 12 .venv/bin/python -u root/tools/decomp-permuter/permuter.py "$2" \
    -j"$3" --algorithm levenshtein --stop-on-zero >"$2/log.txt" 2>&1 || rc=$?
cd "$2"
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
scp -q "$host:$remote/log.txt" "$input/remote.log"
if [[ $status == 0 ]]; then
    scp -q "$host:$remote/best.c" "$input/remote.c"
    echo "Review $input/remote.c and verify it locally."
fi
exit "$status"
