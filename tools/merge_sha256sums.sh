#!/usr/bin/env bash
# Prints one SHA256SUMS from a release's published one and this machine's, the published lines
# for every other package, then this machine's lines for PACKAGE (a pattern such as linux-arm64).
# A published line for PACKAGE (an earlier upload of the same package) is replaced, not repeated.
#   tools/merge_sha256sums.sh PUBLISHED LOCAL PACKAGE > SHA256SUMS
set -euo pipefail
[ $# -eq 3 ] || { echo "usage: $0 PUBLISHED LOCAL PACKAGE" >&2; exit 2; }
PUBLISHED=$1 LOCAL=$2 PACKAGE=$3
grep -q -- "$PACKAGE" "$LOCAL" || { echo "$LOCAL has no line for $PACKAGE" >&2; exit 1; }
grep -v -- "$PACKAGE" "$PUBLISHED" || true   # grep exits 1 when every line is PACKAGE's
grep -- "$PACKAGE" "$LOCAL"
