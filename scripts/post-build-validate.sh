#!/usr/bin/env bash
# Install Stretch It.component, ad-hoc sign it, and require auval success.
# Usage: scripts/post-build-validate.sh [path-to-Stretch It.component]
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
COMPONENT_NAME="Stretch It.component"
INSTALL_DIR="${HOME}/Library/Audio/Plug-Ins/Components"
DEST="${INSTALL_DIR}/${COMPONENT_NAME}"
TYPE="aufx"
SUBTYPE="StIt"
MANUFACTURER="Drvn"

if [[ "$(uname -s)" != "Darwin" ]]; then
  echo "post-build validation requires macOS: codesign, AudioComponentRegistrar, and auval." >&2
  exit 2
fi

find_component() {
  if [[ $# -ge 1 && -n "${1}" ]]; then
    printf '%s\n' "$1"
    return
  fi
  local candidate
  while IFS= read -r candidate; do
    printf '%s\n' "${candidate}"
    return
  done < <(find "${ROOT}" -type d -name "${COMPONENT_NAME}" ! -path "${ROOT}/.git/*" | sort)
  return 1
}

SRC="$(find_component "${1:-}")" || {
  echo "Could not find ${COMPONENT_NAME}. Pass the built bundle path." >&2
  exit 1
}

if [[ ! -d "${SRC}" ]]; then
  echo "Component bundle does not exist: ${SRC}" >&2
  exit 1
fi

mkdir -p "${INSTALL_DIR}"
rm -rf "${DEST}"
cp -R "${SRC}" "${DEST}"

codesign --force --deep --sign - "${DEST}"

# Registrar caches component lists. auval starts it again if it is not running.
killall -9 AudioComponentRegistrar >/dev/null 2>&1 || true

AUVAL_BIN=""
if command -v auval >/dev/null 2>&1; then
  AUVAL_BIN="$(command -v auval)"
elif command -v auvaltool >/dev/null 2>&1; then
  AUVAL_BIN="$(command -v auvaltool)"
else
  echo "auval was not found on PATH." >&2
  exit 1
fi

set +e
OUTPUT="$("${AUVAL_BIN}" -v "${TYPE}" "${SUBTYPE}" "${MANUFACTURER}" 2>&1)"
AUVAL_STATUS=$?
set -e

printf '%s\n' "${OUTPUT}"

if [[ "${AUVAL_STATUS}" -ne 0 ]] || ! grep -Fq "AU VALIDATION SUCCEEDED" <<<"${OUTPUT}"; then
  echo "AU validation failed for ${TYPE} ${SUBTYPE} ${MANUFACTURER}." >&2
  exit 1
fi

echo "AU VALIDATION SUCCEEDED"
