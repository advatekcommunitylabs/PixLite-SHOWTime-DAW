#!/usr/bin/env bash
set -euo pipefail
build="${1:-build-mac}"
name=PixLite-SHOWTime-DAW
root=$(cd "$(dirname "$0")/../.." && pwd)
version=$(sed -n 's/^CMAKE_PROJECT_VERSION:STATIC=//p' "$build/CMakeCache.txt")
[[ -n "$version" ]]
dest="$build/PixLite-Mk3-$version-macOS-arm64.zip"
stage=$(mktemp -d "$build/stage.XXXXXXXX")
for suffix in component vst3; do
  bundle="$name.$suffix"
  source=$(find "$build/out" -name "$bundle" -type d -prune -print)
  [[ -d "$source" ]] || { echo "Expected one $bundle under $build/out" >&2; exit 1; }
  ditto "$source" "$stage/$bundle"
  resources="$stage/$bundle/Contents/Resources"
  mkdir -p "$resources"
  cp "$root/LICENSE" "$root/THIRD_PARTY_NOTICES.txt" "$root/assets/fonts/Inter-OFL.txt" "$resources/"
  plist="$stage/$bundle/Contents/Info.plist"
  plutil -lint "$plist"
  [[ "$(/usr/libexec/PlistBuddy -c 'Print :CFBundleShortVersionString' "$plist")" == "$version" ]]
  lipo "$stage/$bundle/Contents/MacOS/$name" -verify_arch arm64
  codesign --force --sign - "$stage/$bundle"
  codesign --verify --strict "$stage/$bundle"
done
cp "$(dirname "$0")/install.sh" "$stage/"
if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then git rev-parse HEAD > "$stage/COMMIT.txt"; fi
ditto -c -k --sequesterRsrc "$stage" "$dest"
shasum -a 256 "$dest"
