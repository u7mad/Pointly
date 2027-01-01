#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work="$(mktemp -d "${TMPDIR:-/tmp}/pointly-test.XXXXXX")"
trap 'rm -rf "$work"' EXIT
for source in Replay Core Update; do
  "${CXX:-c++}" -Wall -Wextra -std=c++17 -O2 "Tests/$source.cpp" -o "$work/$source"
  "$work/$source"
done
"${CXX:-c++}" -Wall -Wextra -std=c++17 -O2 Windows/Tests.cpp -o "$work/Windows"
"$work/Windows"
if [ "$(uname -s)" = Darwin ]; then
  xcrun clang++ -std=c++17 -O2 -c Mac/Bridge.cpp -o "$work/Bridge.o"
  xcrun swiftc -swift-version 5 -import-objc-header Mac/Bridge.h Mac/{Preferences,Profiles,Cursor}.swift Tests/Mac.swift "$work/Bridge.o" -lc++ -o "$work/Mac"
  "$work/Mac"
  xcrun swiftc -swift-version 5 Mac/Updates.swift Tests/UpdateChecks.swift -o "$work/Updates"
  "$work/Updates"
  if [[ "${TEST_CURSOR:-0}" == 1 ]]; then
    xcrun swiftc -swift-version 5 Mac/Cursor.swift Tests/CursorProbe.swift -o "$work/CursorProbe"
    "$work/CursorProbe"
  fi
fi
