#!/bin/sh
set -eu
cd "$(dirname "$0")"
work="$(mktemp -d "${TMPDIR:-/tmp}/pointly.XXXXXXXX")"
trap 'rm -rf "$work"' EXIT
mkdir "$work/Pointly.iconset"
xcrun clang++ -framework AppKit -std=c++17 -fobjc-arc -Wall -Wextra Icon.mm -o "$work/icon"
"$work/icon" "$work/Pointly.iconset"
iconutil -c icns "$work/Pointly.iconset" -o Pointly.icns
