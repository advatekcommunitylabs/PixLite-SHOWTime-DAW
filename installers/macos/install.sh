#!/usr/bin/env bash
# Run from the extracted test package with Logic and Live closed.
set -euo pipefail
cd "$(dirname "$0")"
root="$HOME/Library/Audio/Plug-Ins"
name=PixLite-SHOWTime-DAW
targets=("$root/Components/$name.component" "$root/VST3/$name.vst3")
for target in "${targets[@]}"; do
  if [[ -e "$target" || -L "$target" ]]; then
    echo "Already exists: $target. Preserve the existing installation first." >&2
    exit 1
  fi
  bundle=$(basename "$target")
  codesign --verify --strict "$bundle"
  lipo "$bundle/Contents/MacOS/$name" -verify_arch arm64
done
for target in "${targets[@]}"; do
  mkdir -p "$(dirname "$target")"
  ditto "$(basename "$target")" "$target"
  codesign --verify --strict "$target"
  echo "Installed $target"
done
