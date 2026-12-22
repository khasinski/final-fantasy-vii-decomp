#!/usr/bin/env bash
# Install the stock maspsx revision used by this build.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
MASPSX_DIR="$ROOT/tools/maspsx"
REV="e85ecb373828aabea96d7e6400974d4f91ce8c74"

FRESH_CLONE=0
if [[ ! -d "$MASPSX_DIR/.git" ]]; then
    mkdir -p "$(dirname "$MASPSX_DIR")"
    git clone --no-checkout https://github.com/mkst/maspsx.git "$MASPSX_DIR"
    FRESH_CLONE=1
fi

# A no-checkout clone reports every tracked file as deleted until the first
# checkout. Only protect edits when reusing an already initialized checkout.
if [[ "$FRESH_CLONE" -eq 0 && -n "$(git -C "$MASPSX_DIR" status --porcelain)" ]]; then
    echo "Error: tools/maspsx has local changes; stock maspsx is required" >&2
    echo "       Remove or restore that checkout, then rerun this script." >&2
    exit 1
fi

git -C "$MASPSX_DIR" fetch --tags origin
git -C "$MASPSX_DIR" sparse-checkout init --no-cone
git -C "$MASPSX_DIR" sparse-checkout set --no-cone '/*' '!/aspsx/'
git -C "$MASPSX_DIR" checkout "$REV"

echo "stock maspsx installed at tools/maspsx"
