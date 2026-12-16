#!/usr/bin/env bash
# Checks tools/merge_sha256sums.sh on made-up checksum files, no network, no ROM, no build.
#   tools/test_merge_sha256sums.sh     (prints "merge_sha256sums, N of N ok", exits 1 on a failure)
set -euo pipefail
cd "$(dirname "$0")/.."
DIR=$(mktemp -d)
trap 'rm -rf "$DIR"' EXIT
X64="1111111111111111111111111111111111111111111111111111111111111111  aliensoldier-9.9.9-linux-x64.tar.gz"
ARM_OLD="2222222222222222222222222222222222222222222222222222222222222222  aliensoldier-9.9.9-linux-arm64.tar.gz"
ARM_NEW="3333333333333333333333333333333333333333333333333333333333333333  aliensoldier-9.9.9-linux-arm64.tar.gz"
printf '%s\n' "$ARM_NEW" > "$DIR/local"
PASSED=0 TOTAL=0

expect() {   # NAME, the published file's lines (one argument), the expected output
  TOTAL=$((TOTAL + 1))
  printf '%s' "$2" > "$DIR/published"
  if [ "$(tools/merge_sha256sums.sh "$DIR/published" "$DIR/local" linux-arm64)" = "$3" ]; then
    PASSED=$((PASSED + 1))
  else echo "FAIL: $1"; fi
}

expect "x64 only: arm64 added after it" "$X64"$'\n' "$X64"$'\n'"$ARM_NEW"
expect "arm64 uploaded before: replaced" "$X64"$'\n'"$ARM_OLD"$'\n' "$X64"$'\n'"$ARM_NEW"
expect "arm64 alone published: replaced" "$ARM_OLD"$'\n' "$ARM_NEW"

TOTAL=$((TOTAL + 1))
printf '%s\n' "$X64" > "$DIR/local"
if tools/merge_sha256sums.sh "$DIR/published" "$DIR/local" linux-arm64 > /dev/null 2>&1; then
  echo "FAIL: a local file without the package must stop the merge"
else PASSED=$((PASSED + 1)); fi

echo "merge_sha256sums: $PASSED of $TOTAL ok"
[ "$PASSED" -eq "$TOTAL" ]
