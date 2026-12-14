#!/bin/bash
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
SRC="${1:-}"
if [[ -z "$SRC" ]]; then
  SRC="$(find "$ROOT/build-mac" -name 'Stretch It.component' -type d | head -n 1)"
fi
if [[ -z "$SRC" || ! -d "$SRC" ]]; then
  echo "Stretch It.component not found" >&2
  exit 1
fi

DEST="$HOME/Library/Audio/Plug-Ins/Components/Stretch It.component"
mkdir -p "$HOME/Library/Audio/Plug-Ins/Components"
rm -rf "$DEST"
ditto "$SRC" "$DEST"
codesign --force --deep --sign - --timestamp=none "$DEST"
killall -9 AudioComponentRegistrar 2>/dev/null || true
sleep 1

if command -v auval >/dev/null 2>&1; then
  auval -v aufx StIt Drvn
elif command -v auvaltool >/dev/null 2>&1; then
  auvaltool -v aufx StIt Drvn
else
  echo "auval is not installed" >&2
  exit 2
fi
