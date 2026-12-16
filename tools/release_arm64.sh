#!/usr/bin/env bash
# Adds the arm64 Linux package to a release the x86-64 machine has already made, on an aarch64
# Linux machine. Run it from a clean clone (git clone --recursive) with Zig, SDL3's development
# files and gh logged in to an account that can upload to cerroverb/alien-soldier-native.
#   tools/release_arm64.sh vX.Y.Z ROM              build at the tag, check, upload
#   tools/release_arm64.sh vX.Y.Z ROM --no-upload  the same, but stop before the upload
# ROM is your own copy of Alien Soldier (J). It is only read for the headless check, never commit
# or upload it, or anything made from it.
# The steps, the release must have its x64 package and SHA256SUMS, the tag is checked out with its
# submodule, ALIENSOLDIER_VERSION must be the tag's version, tools/package_release.sh builds
# build/release/aliensoldier-X.Y.Z-linux-arm64.tar.gz, the binary must be aarch64, print its
# version and run 3600 frames headless, the published SHA256SUMS gets the arm64 line
# (tools/merge_sha256sums.sh) and both files are uploaded. The x64 package is never touched.
# The clone is put back on the branch it was on at the end.
# The whole script is one function, read before it runs, the checkout below may replace this file.
set -euo pipefail

release_arm64() {
cd "$(dirname "$0")/.."
REPO=cerroverb/alien-soldier-native
[ $# -ge 2 ] && [ $# -le 3 ] || { echo "usage: $0 vX.Y.Z ROM [--no-upload]" >&2; exit 2; }
TAG=$1 ROM=$(realpath "$2") UPLOAD=1
if [ $# -eq 3 ]; then
  [ "$3" = --no-upload ] || { echo "unknown option: $3" >&2; exit 2; }
  UPLOAD=0
fi
VERSION=${TAG#v}
[ "$(uname -m)" = aarch64 ] || { echo "this is $(uname -m): run it on an aarch64 machine" >&2; exit 1; }
[ -f "$ROM" ] || { echo "no ROM at $2" >&2; exit 1; }
git diff --quiet && git diff --cached --quiet || { echo "the clone has changes: commit or stash them" >&2; exit 1; }

echo "=== the release $TAG on GitHub"
ASSETS=$(gh release view "$TAG" --repo "$REPO" --json assets -q '.assets[].name')
echo "$ASSETS"
echo "$ASSETS" | grep -qx "aliensoldier-$VERSION-linux-x64.tar.gz" \
  || { echo "$TAG has no x64 package yet: wait for the x86-64 machine" >&2; exit 1; }
echo "$ASSETS" | grep -qx SHA256SUMS || { echo "$TAG has no SHA256SUMS yet" >&2; exit 1; }

echo "=== checking out $TAG"
TOOLS=$(mktemp -d)   # the merge script from this checkout, an older tag may not have it
cp tools/merge_sha256sums.sh "$TOOLS/"
BRANCH=$(git symbolic-ref --quiet --short HEAD || git rev-parse HEAD)
trap 'rm -rf "$TOOLS"; git checkout -q "$BRANCH" && git submodule update --init -q' EXIT
git fetch -q --tags origin
git checkout -q "$TAG"
git submodule update --init -q
SOURCE_VERSION=$(sed -n 's/^#define ALIENSOLDIER_VERSION "\(.*\)"/\1/p' native/main.c)
[ "$SOURCE_VERSION" = "$VERSION" ] \
  || { echo "native/main.c has version $SOURCE_VERSION, the tag $TAG" >&2; exit 1; }

echo "=== building"
LINUX_ARCHES=aarch64 tools/package_release.sh
BIN=build/linux-arm64/aliensoldier
PACKAGE=aliensoldier-$VERSION-linux-arm64.tar.gz

echo "=== checking $BIN"
file "$BIN" | grep -q 'ARM aarch64' || { file "$BIN"; echo "not an aarch64 binary" >&2; exit 1; }
"$BIN" --version | grep -q "^aliensoldier $VERSION " \
  || { "$BIN" --version; echo "the binary does not print aliensoldier $VERSION" >&2; exit 1; }
START=$(date +%s.%N)
"$BIN" --headless --frames 3600 --rom "$ROM"
echo "headless 3600 frames: $(awk -v a="$START" -v b="$(date +%s.%N)" 'BEGIN { printf "%.1f", b - a }') s"

echo "=== SHA256SUMS"
cd build/release
gh release download "$TAG" --repo "$REPO" --pattern SHA256SUMS --output SHA256SUMS.published --clobber
"$TOOLS/merge_sha256sums.sh" SHA256SUMS.published SHA256SUMS linux-arm64 > SHA256SUMS.merged
mv SHA256SUMS.merged SHA256SUMS
rm SHA256SUMS.published
sha256sum -c --ignore-missing SHA256SUMS
cat SHA256SUMS

if [ "$UPLOAD" = 0 ]; then
  echo "=== not uploaded (--no-upload): build/release/$PACKAGE and build/release/SHA256SUMS"
  return
fi
echo "=== uploading"
gh release upload "$TAG" "$PACKAGE" SHA256SUMS --repo "$REPO" --clobber
gh release view "$TAG" --repo "$REPO" --json assets -q '.assets[].name'
}

release_arm64 "$@"
