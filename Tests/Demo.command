#!/bin/bash
# Render the films with the production Quartz bridge and Pointly sounds.
set -euo pipefail
if [[ $# -gt 1 || ( $# -eq 1 && "$1" != "--png" && "$1" != "--guide" ) ]]; then
  echo "Usage: $0 [--png|--guide]" >&2
  exit 2
fi
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/pointly-demo.XXXXXX")"
trap 'rm -rf "$work"' EXIT
xcrun clang++ -std=c++17 -O3 -fobjc-arc -Wno-deprecated-declarations Tests/Demo.mm Mac/Bridge.cpp \
  -framework AppKit -framework AVFoundation -framework CoreMedia -framework CoreVideo \
  -framework CoreText -framework AudioToolbox -o "$work/render"
mkdir -p dist
"$work/render" "$work" "$@"
if [[ ${1:-} == --guide ]]; then
  mv "$work"/Pointly-Guide.mp4 dist/
  exit 0
fi
if [[ $# -eq 0 ]]; then
  mv "$work"/Pointly-{Cover.png,Demo.mp4,Wand.mp4} dist/
fi
mv "$work"/Pointly-PNG.mp4 dist/
