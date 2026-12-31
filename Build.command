#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
work="$(mktemp -d "${TMPDIR:-/tmp}/pointly-build.XXXXXX")"
trap 'rm -rf "$work"' EXIT
out="${OUT_DIR:-$PWD/dist}"
bundle="$work/Pointly.app"
mkdir -p "$bundle/Contents/MacOS" "$bundle/Contents/Resources" "$out"
cp Mac/Info.plist "$bundle/Contents/"
cp Resources/Pointly.icns "$bundle/Contents/Resources/"
for cpu in ${ARCHS:-arm64 x86_64}; do
  target="$cpu-apple-macos13.0"
  xcrun clang++ -std=c++17 -Wall -O3 -target "$target" -c Mac/Bridge.cpp -o "$work/Bridge.o"
  xcrun swiftc -O -whole-module-optimization -swift-version 5 -target "$target" -module-name Pointly \
    -import-objc-header Mac/Bridge.h Mac/*.swift "$work/Bridge.o" -lc++ -o "$work/$cpu.bin"
done
xcrun lipo -create "$work"/*.bin -output "$bundle/Contents/MacOS/Pointly"
codesign --force --sign "${SIGN_IDENTITY:--}" "$bundle"
codesign --verify --deep --strict "$bundle"
ditto "$bundle" "$out/Pointly.app"
ditto -c -k --keepParent --sequesterRsrc "$bundle" "$out/Pointly-macOS.zip"
echo "Built $out/Pointly.app"
