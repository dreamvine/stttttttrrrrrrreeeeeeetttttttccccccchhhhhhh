#!/usr/bin/env bash
# Build and run Stretch It DSP tests against whatever engine sources are present.
set -euo pipefail

ROOT="$(cd "$(dirname "$0")/.." && pwd)"
BUILD="${ROOT}/build/dsp-tests"
mkdir -p "${BUILD}"

CXX="${CXX:-}"
compiler_works() {
  local cxx="$1"
  printf '#include <cmath>\nint main() { return 0; }\n' | "${cxx}" -std=c++17 -x c++ - -o /dev/null >/dev/null 2>&1
}
if [[ -z "${CXX}" ]]; then
  if command -v g++ >/dev/null 2>&1 && compiler_works g++; then
    CXX=g++
  elif command -v clang++ >/dev/null 2>&1 && compiler_works clang++; then
    CXX=clang++
  else
    echo "No C++ compiler can include the standard library." >&2
    exit 1
  fi
fi

mapfile -t SOURCES < <(find "${ROOT}" -type f \( -name '*.cpp' -o -name '*.cc' -o -name '*.cxx' \) \
  ! -path "${ROOT}/tests/*" ! -path "${ROOT}/build/*" ! -path "${ROOT}/.git/*" | sort)

mapfile -t HEADERS < <(find "${ROOT}" -type f -name '*.h' \
  ! -path "${ROOT}/tests/*" ! -path "${ROOT}/build/*" ! -path "${ROOT}/.git/*" | sort)

INCLUDE_FLAGS=(-I"${ROOT}/tests" -I"${ROOT}")
while IFS= read -r dir; do
  INCLUDE_FLAGS+=(-I"${dir}")
done < <(find "${ROOT}" -type d ! -path "${ROOT}/.git*" ! -path "${ROOT}/build*" | sort)

ENGINE_HEADER=""
for header in "${HEADERS[@]+"${HEADERS[@]}"}"; do
  if [[ "$(basename "${header}")" == "StretchEngine.h" ]]; then
    ENGINE_HEADER="${header}"
    break
  fi
done

MODULE_SOURCES=()
ENGINE_SOURCES=()
PROCESSOR_SOURCES=()
OTHER_SOURCES=()
for src in "${SOURCES[@]+"${SOURCES[@]}"}"; do
  base="$(basename "${src}")"
  if grep -Eq 'applySpectral(Feedback|Gate|Modulation)|applyResonantPeaks|applyGranularCloud' "${src}"; then
    MODULE_SOURCES+=("${src}")
  fi
  if grep -Eq 'StretchEngine::(prepare|process|setWindowSize)' "${src}" || [[ "${base}" == StretchEngine.cpp ]]; then
    ENGINE_SOURCES+=("${src}")
  fi
  if grep -Eq 'processBlock|getStateInformation' "${src}"; then
    PROCESSOR_SOURCES+=("${src}")
  fi
done

# Engine sources that are not the processor still need to link with the tests.
for src in "${SOURCES[@]+"${SOURCES[@]}"}"; do
  skip=0
  for existing in "${MODULE_SOURCES[@]+"${MODULE_SOURCES[@]}"}" "${ENGINE_SOURCES[@]+"${ENGINE_SOURCES[@]}"}" "${PROCESSOR_SOURCES[@]+"${PROCESSOR_SOURCES[@]}"}"; do
    if [[ "${src}" == "${existing}" ]]; then skip=1; break; fi
  done
  if [[ "${skip}" -eq 0 ]]; then
    OTHER_SOURCES+=("${src}")
  fi
done

ACCEL_FLAGS=()
MODULE_INCLUDE_FLAGS=("${INCLUDE_FLAGS[@]}")
if [[ "$(uname -s)" == "Darwin" ]]; then
  ACCEL_FLAGS=(-framework Accelerate)
else
  # Magnitude modules live in StretchEngine.cpp, which includes Accelerate.
  # The stub lets those pure functions link here. Engine FFT tests stay on the Mac.
  MODULE_INCLUDE_FLAGS=(-I"${ROOT}/tests/linux-accelerate" "${INCLUDE_FLAGS[@]}")
fi

status=0
ran=0

echo "Compiler: ${CXX}"
echo "Engine header: ${ENGINE_HEADER:-none}"
echo "Module sources: ${MODULE_SOURCES[*]:-none}"
echo "Engine sources: ${ENGINE_SOURCES[*]:-none}"

if [[ ${#MODULE_SOURCES[@]} -gt 0 ]]; then
  echo "Building module_tests"
  if "${CXX}" -std=c++17 -O2 -Wall -Wextra "${MODULE_INCLUDE_FLAGS[@]}" \
      "${ROOT}/tests/module_tests.cpp" "${MODULE_SOURCES[@]}" \
      -o "${BUILD}/module_tests"; then
    echo "Running module_tests"
    "${BUILD}/module_tests" || status=1
    ran=1
  else
    echo "module_tests failed to compile" >&2
    status=1
  fi
else
  echo "SKIP module_tests: no sources define the contract magnitude modules yet"
fi

ENGINE_LINK_SOURCES=()
for src in "${ENGINE_SOURCES[@]+"${ENGINE_SOURCES[@]}"}" "${MODULE_SOURCES[@]+"${MODULE_SOURCES[@]}"}" "${OTHER_SOURCES[@]+"${OTHER_SOURCES[@]}"}"; do
  already=0
  for existing in "${ENGINE_LINK_SOURCES[@]+"${ENGINE_LINK_SOURCES[@]}"}"; do
    if [[ "${src}" == "${existing}" ]]; then already=1; break; fi
  done
  # Processor translation units pull in JUCE and are not part of the engine test binary.
  processor=0
  for existing in "${PROCESSOR_SOURCES[@]+"${PROCESSOR_SOURCES[@]}"}"; do
    if [[ "${src}" == "${existing}" ]]; then processor=1; break; fi
  done
  if [[ "${already}" -eq 0 && "${processor}" -eq 0 ]]; then
    ENGINE_LINK_SOURCES+=("${src}")
  fi
done

if [[ -n "${ENGINE_HEADER}" && ${#ENGINE_LINK_SOURCES[@]} -gt 0 ]]; then
  needs_accelerate=0
  for src in "${ENGINE_LINK_SOURCES[@]}"; do
    if grep -Eq 'Accelerate|vDSP_|DSPSplitComplex' "${src}"; then
      needs_accelerate=1
    fi
  done
  if [[ "${needs_accelerate}" -eq 1 && "$(uname -s)" != "Darwin" ]]; then
    echo "SKIP engine_tests: engine uses Apple Accelerate, which this host does not provide"
  else
    echo "Building engine_tests"
    if "${CXX}" -std=c++17 -O2 -Wall -Wextra "${INCLUDE_FLAGS[@]}" \
        "${ROOT}/tests/engine_tests.cpp" "${ENGINE_LINK_SOURCES[@]}" \
        "${ACCEL_FLAGS[@]}" -o "${BUILD}/engine_tests"; then
      echo "Running engine_tests"
      "${BUILD}/engine_tests" || status=1
      ran=1
    else
      echo "engine_tests failed to compile" >&2
      status=1
    fi
  fi
else
  echo "SKIP engine_tests: StretchEngine sources are not in the tree yet"
fi

JUCE_INCLUDE="${JUCE_DIR:-}"
PROCESSOR_HEADER=""
for header in "${HEADERS[@]+"${HEADERS[@]}"}"; do
  if grep -q 'class .*AudioProcessor' "${header}" && grep -q 'processBlock' "${header}"; then
    PROCESSOR_HEADER="${header}"
    break
  fi
done

if [[ -n "${PROCESSOR_HEADER}" && -n "${JUCE_INCLUDE}" && -d "${JUCE_INCLUDE}" ]]; then
  echo "Processor tests need a full JUCE link and are built by the plugin project on macOS."
  echo "SKIP processor_tests in this script unless STRETCHIT_BUILD_PROCESSOR_TESTS=1"
  if [[ "${STRETCHIT_BUILD_PROCESSOR_TESTS:-0}" == "1" ]]; then
    echo "Building processor_tests"
    "${CXX}" -std=c++17 -O2 -Wall -Wextra "${INCLUDE_FLAGS[@]}" -I"${JUCE_INCLUDE}" \
      -DSTRETCHIT_PROCESSOR_HEADER="\"${PROCESSOR_HEADER}\"" \
      "${ROOT}/tests/processor_tests.cpp" "${PROCESSOR_SOURCES[@]}" \
      "${ACCEL_FLAGS[@]}" -o "${BUILD}/processor_tests"
    "${BUILD}/processor_tests" || status=1
    ran=1
  fi
else
  echo "SKIP processor_tests: JUCE processor is not available on this host"
  echo "Mac check: build processor_tests and call processBlock on the message thread at 44.1, 48, and 96 kHz"
fi

if [[ "${ran}" -eq 0 ]]; then
  echo "No DSP test binary could be run on this host."
fi

exit "${status}"
