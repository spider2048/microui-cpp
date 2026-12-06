# Reproducible microui benchmark

This folder builds two paired Meson projects against the same wrapped SDL2 2.32.8:

- `projects/microui`: upstream C microui, pinned to commit `0850aba860959c3e75fb3e97120ca92957f9d057`
- `projects/microui-plusplus`: this C++ port

Each project builds:

- `microui_core_*`: library-only workload with a no-op draw callback
- `microui_demo_*`: full upstream-style demo for a fixed frame count or time limit

Both demos use the same SDL2 source because `run.sh` configures Meson with
`--force-fallback-for=sdl2`.

## Requirements

- `git`, `meson`, `ninja`, `python3`, `perf`, and `taskset`
- A working display or `SDL_VIDEODRIVER` for the demo benchmark
- User-space `perf` counters; `perf record` is not required

## Run

```sh
cd benchmark
./run.sh
```

Useful overrides:

```sh
BENCH_MODE=core ./run.sh
BENCH_MODE=demo ./run.sh
BENCH_RUNS=5 BENCH_CPU=2 ./run.sh
BENCH_CORE_FRAMES=20000 BENCH_REPS=20 ./run.sh
BENCH_DEMO_FRAMES=1000 ./run.sh
BENCH_DEMO_SECONDS=5 ./run.sh
```

Raw `perf stat` CSV files are written under `benchmark/.results/<timestamp>/`, and
`summarize.py` prints the C++/C ratios at the end of the run.

The generated upstream checkout and patched demo sources live under
`benchmark/.deps/`, which is ignored by git along with the downloaded SDL2 sources.
Only the harness scripts and Meson definitions are committed. Nothing is installed
system-wide.
