#!/bin/bash
# build.sh  –  G8 LLFRP FreeRTOS POSIX demo build script
# Run from the Posix_GCC directory: ./build.sh
# Works around GNU make's inability to handle spaces in directory paths.

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

KERNEL_REL="../../../FreeRTOS/Source"
PORT_REL="${KERNEL_REL}/portable/ThirdParty/GCC/Posix"
MEMMAN_REL="${KERNEL_REL}/portable/MemMang"
BUILD_DIR="./build"
BIN="${BUILD_DIR}/llfrp_demo"

mkdir -p "${BUILD_DIR}"

CC=gcc
CFLAGS="-ggdb3 -O0 -Wall -Wno-unused-function -Wno-implicit-fallthrough"
CPPFLAGS="-I.
          -I${KERNEL_REL}/include
          -I${PORT_REL}
          -I${PORT_REL}/utils
          -I../../../FreeRTOS/Demo/Common/include
          -D_WINDOWS_
          -DprojCOVERAGE_TEST=0
          -DLLFRP_DEMO=2
          -DTRACE_ON_ENTER=0
          -DBUILD_DIR=\"${BUILD_DIR}\""
LDFLAGS="-pthread -lm"

# All source files
SOURCES=(
    # FreeRTOS kernel
    "${KERNEL_REL}/tasks.c"
    "${KERNEL_REL}/queue.c"
    "${KERNEL_REL}/list.c"
    "${KERNEL_REL}/timers.c"
    "${KERNEL_REL}/event_groups.c"
    "${KERNEL_REL}/stream_buffer.c"
    "${MEMMAN_REL}/heap_3.c"
    "${PORT_REL}/utils/wait_for_event.c"
    "${PORT_REL}/port.c"
    # Demo infrastructure
    "main.c"
    "console.c"
    "run-time-stats-utils.c"
    # G8 LLFRP application
    "llfrp_job.c"
    "llfrp_rq.c"
    "llfrp_dq.c"
    "llfrp_utils.c"
    "llfrp_sched.c"
    "main_llfrp.c"
)

OBJS=()
echo "=== Compiling LLFRP FreeRTOS demo ==="

for src in "${SOURCES[@]}"; do
    # Use basename for object file name (all basenames are unique here)
    base="$(basename "${src}" .c)"
    obj="${BUILD_DIR}/${base}.o"
    echo "  CC  $src"
    $CC $CPPFLAGS $CFLAGS -c "$src" -o "$obj"
    OBJS+=("$obj")
done

echo "=== Linking ==="
$CC "${OBJS[@]}" $LDFLAGS -o "$BIN"
echo ""
echo "=== Build successful: ${BIN} ==="
echo "Run with:  ${BIN}"
