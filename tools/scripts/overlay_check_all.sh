#!/usr/bin/env bash
# Run `make overlay-check` for every named overlay, JOBS at a time.
# Usage: overlay_check_all.sh VERSION JOBS name...
set -uo pipefail
VERSION="$1"; JOBS="$2"; shift 2
LOGDIR="build/$VERSION/overlay-logs"
mkdir -p "$LOGDIR"
check() {
    if make --no-print-directory VERSION="$VERSION" OVERLAY="$1" overlay-check > "$LOGDIR/$1.log" 2>&1; then
        tail -1 "$LOGDIR/$1.log"
    else
        echo "== $VERSION $1 FAILED ($LOGDIR/$1.log)"; tail -15 "$LOGDIR/$1.log"; return 1
    fi
}
export -f check; export VERSION LOGDIR
printf '%s\n' "$@" | xargs -P "$JOBS" -n 1 bash -c 'check "$0"'
