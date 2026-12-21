#!/usr/bin/env bash
# Run in Bash on macOS or Git Bash on Windows. Never reset a modified checkout.
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p .deps
checkout() {
  local name="$1" url="$2" commit="$3" dest=".deps/$1"
  if [[ ! -e "$dest" ]]; then
    git clone --filter=blob:none --no-checkout "$url" "$dest"
    git -C "$dest" checkout --detach "$commit"
  fi
  if [[ "$(git -C "$dest" rev-parse HEAD)" != "$commit" ]] || ! git -C "$dest" diff --quiet HEAD; then
    echo "$name must be a clean checkout at $commit. Use a fresh .deps folder." >&2
    exit 1
  fi
}
checkout iPlug2 https://github.com/iPlug2/iPlug2.git bae0ef8dae862d181e19abfbe38fcab24e36db8e
checkout vst3sdk https://github.com/steinbergmedia/vst3sdk.git 9fad9770f2ae8542ab1a548a68c1ad1ac690abe0
parts=(pluginterfaces base public.sdk cmake)
git -C .deps/vst3sdk submodule update --init --depth 1 "${parts[@]}"
sdk=.deps/iPlug2/Dependencies/IPlug/VST3_SDK
mkdir -p "$sdk"
for part in "${parts[@]}"; do
  if [[ -e "$sdk/$part" ]]; then
    diff -qr -x .git ".deps/vst3sdk/$part" "$sdk/$part" || {
      echo "Existing $part differs from the pinned SDK. Use a fresh .deps folder." >&2
      exit 1
    }
  else
    cp -R ".deps/vst3sdk/$part" "$sdk/"
  fi
done
