#!/usr/bin/env bash
# Builds the Algo SoC library (private OpenEPT/Algo repo) as a prebuilt static
# library for BSS and copies only the public headers the simulator needs.
#
# usage: tools/make_algo_lib.sh <path to Algo checkout> [linux|win]
#   linux : host gcc            -> libs/linux/libalgo.a
#   win   : x86_64-w64-mingw32  -> libs/win/libalgo.a   (Qt MinGW kit)
#           (on Windows run it from the Qt MinGW shell / Git Bash with
#            mingw gcc on PATH; it then builds natively)
set -euo pipefail

ALGO_DIR=$(cd "${1:?path to Algo checkout}" && pwd)
TARGET=${2:-linux}
BSS_DIR=$(cd "$(dirname "$0")/.." && pwd)
BUILD_DIR=$(mktemp -d)
trap 'rm -rf "$BUILD_DIR"' EXIT

CMAKE_ARGS=(-DCMAKE_BUILD_TYPE=Release -DCMAKE_POSITION_INDEPENDENT_CODE=ON
            -DALGO_MATRIX_IMPL=GENERIC -DALGO_BUILD_EXAMPLES=OFF)
case "$TARGET" in
  linux) OUT_DIR="$BSS_DIR/libs/linux"; STRIP=${STRIP:-strip} ;;
  win)
    OUT_DIR="$BSS_DIR/libs/win"
    if [ "$(uname -s)" = "Linux" ]; then
      CMAKE_ARGS+=(-DCMAKE_TOOLCHAIN_FILE="$BSS_DIR/tools/mingw-w64-x86_64.cmake")
      STRIP=${STRIP:-x86_64-w64-mingw32-strip}
    else
      CMAKE_ARGS+=(-G "MinGW Makefiles")
      STRIP=${STRIP:-strip}
    fi ;;
  *) echo "unknown target '$TARGET' (linux|win)"; exit 1 ;;
esac

cmake -S "$ALGO_DIR" -B "$BUILD_DIR" "${CMAKE_ARGS[@]}" > /dev/null
cmake --build "$BUILD_DIR" --target openept_bsalgo -j

mkdir -p "$OUT_DIR"
cp "$BUILD_DIR/libopenept_bsalgo.a" "$OUT_DIR/libalgo.a"
# Drop debug info and local (static) symbols; only the public API stays visible
"$STRIP" --strip-unneeded "$OUT_DIR/libalgo.a"
echo "library  -> $OUT_DIR/libalgo.a"

# Public headers: only the ones Processing/Simulator/Algo.h/.cpp reach
# (method state structs, Init/Step API, configs). No .c and no battery data.
INC_DIR="$BSS_DIR/libs/include/algo"
rm -rf "$INC_DIR"
while read -r h; do
  [ -z "$h" ] && continue
  mkdir -p "$INC_DIR/$(dirname "$h")"
  cp "$ALGO_DIR/Source/$h" "$INC_DIR/$h"
done < "$BSS_DIR/tools/algo_public_headers.txt"
echo "headers  -> $INC_DIR"

# Record which Algo commit the prebuilt library comes from
ALGO_REV=$(git -C "$ALGO_DIR" rev-parse HEAD 2>/dev/null || echo "${ALGO_REV:-unknown}")
echo "$ALGO_REV" > "$BSS_DIR/libs/include/algo/ALGO_VERSION"
echo "version  -> $(cat "$BSS_DIR/libs/include/algo/ALGO_VERSION")"
