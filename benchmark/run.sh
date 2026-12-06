#!/usr/bin/env bash
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
DEPS="$ROOT/.deps"
BUILD="$ROOT/.build"
RESULTS="$ROOT/.results/$(date -u +%Y%m%dT%H%M%SZ)"

UPSTREAM_URL="${BENCH_UPSTREAM_URL:-https://github.com/rxi/microui.git}"
UPSTREAM_COMMIT="${BENCH_UPSTREAM_COMMIT:-0850aba860959c3e75fb3e97120ca92957f9d057}"
MODE="${BENCH_MODE:-all}"
RUNS="${BENCH_RUNS:-3}"
CPU="${BENCH_CPU:-2}"
CORE_FRAMES="${BENCH_CORE_FRAMES:-100000}"
REPS="${BENCH_REPS:-20}"
DEMO_FRAMES="${BENCH_DEMO_FRAMES:-3000}"
DEMO_SECONDS="${BENCH_DEMO_SECONDS:-0}"

EVENTS="task-clock:u,cycles:u,instructions:u,branches:u,branch-misses:u,cache-references:u,cache-misses:u"

for tool in git meson ninja perf taskset python3; do
  command -v "$tool" >/dev/null || { echo "missing required tool: $tool" >&2; exit 2; }
done

if [[ "$MODE" != "core" && -z "${DISPLAY:-}" && -z "${SDL_VIDEODRIVER:-}" ]]; then
  echo "set DISPLAY or SDL_VIDEODRIVER for demo benchmarking, or use BENCH_MODE=core" >&2
  exit 2
fi

mkdir -p "$DEPS" "$RESULTS"

if [[ ! -d "$DEPS/microui/.git" ]]; then
  git clone --depth 1 "$UPSTREAM_URL" "$DEPS/microui"
fi
git -C "$DEPS/microui" fetch --depth 1 origin "$UPSTREAM_COMMIT"
git -C "$DEPS/microui" checkout --detach "$UPSTREAM_COMMIT"

python3 "$ROOT/patch_upstream.py" "$DEPS/microui" "$DEPS/microui-demo"

if [[ ! -e "$ROOT/subprojects/sdl2.wrap" ]]; then
  ln -s ../../subprojects/sdl2.wrap "$ROOT/subprojects/sdl2.wrap"
fi
mkdir -p "$ROOT/../subprojects/packagecache"
if [[ ! -e "$ROOT/subprojects/packagecache" ]]; then
  ln -s ../../subprojects/packagecache "$ROOT/subprojects/packagecache"
fi

if [[ -f "$BUILD/build.ninja" ]]; then
  meson setup --reconfigure "$BUILD" "$ROOT" \
    --buildtype=release \
    --force-fallback-for=sdl2
else
  meson setup "$BUILD" "$ROOT" \
    --buildtype=release \
    --force-fallback-for=sdl2
fi
meson compile -C "$BUILD" \
  microui_core_c \
  microui_core_cpp \
  microui_demo_c \
  microui_demo_cpp

run_perf() {
  local name="$1"
  shift
  local run
  for run in $(seq 1 "$RUNS"); do
    echo "== $name run $run/$RUNS =="
    LIBGL_ALWAYS_SOFTWARE=1 \
      taskset -c "$CPU" \
      perf stat -x, -o "$RESULTS/${name}_${run}.csv" -e "$EVENTS" -- "$@" >/dev/null
  done
}

if [[ "$MODE" == "all" || "$MODE" == "core" ]]; then
  run_perf microui_core_c "$BUILD/projects/microui/microui_core_c" "$CORE_FRAMES" "$REPS"
  run_perf microui_core_cpp "$BUILD/projects/microui-plusplus/microui_core_cpp" "$CORE_FRAMES" "$REPS"
fi

if [[ "$MODE" == "all" || "$MODE" == "demo" ]]; then
  if (( DEMO_SECONDS > 0 )); then
    demo_args=(--seconds "$DEMO_SECONDS")
  else
    demo_args=("$DEMO_FRAMES")
  fi
  run_perf microui_demo_c "$BUILD/projects/microui/microui_demo_c" "${demo_args[@]}"
  run_perf microui_demo_cpp "$BUILD/projects/microui-plusplus/microui_demo_cpp" "${demo_args[@]}"
fi

echo
echo "results: $RESULTS"
python3 "$ROOT/summarize.py" "$RESULTS"
