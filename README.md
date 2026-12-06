# microuicpp

A C++20 transpilation of [microui](https://github.com/rxi/microui) 2.02 into an idiomatic,
class-based library. This is not a C ABI or a drop-in replacement for the original C API:
the public surface is the `microui` namespace with classes, enum classes, STL containers,
`constexpr` helpers and deterministic 64-bit FNV-1a IDs.

## Layout

- `include/microui/` and `src/`: the library.
- `tests/`: unit tests used by both Meson and CMake builds.
- `examples/`: SDL2 + OpenGL demo application.
- `benchmark/`: paired C/C++ performance harness; see `benchmark/README.md`.

## Build

```sh
meson setup builddir --buildtype=release
meson compile -C builddir
meson test -C builddir --print-errorlogs
```

The `microui` static library requires C++20. Tests are built by default; use
`-Dtests=false` to disable them. Meson writes `builddir/compile_commands.json`, which
`.clangd` is configured to use.

CMake is also available as an alternative:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure
```

## Example app

`examples/` contains an SDL2 + OpenGL demo modeled on the upstream `demo/` application:
a Demo Window, Log Window and Style Editor using the original embedded font atlas.
SDL2 2.32.8 is available through a Meson wrap in `subprojects/sdl2.wrap`, so no manual
`PKG_CONFIG_PATH` setup is needed. OpenGL development files are still required.

```sh
meson setup builddir --buildtype=release -Dexamples=enabled
meson compile -C builddir
./builddir/examples/microui_demo
```

Pass a frame count or a time limit to exit automatically, which is useful for
benchmarking: `./builddir/examples/microui_demo 300` or
`./builddir/examples/microui_demo --seconds 5`.

Meson uses a system SDL2 installation when available and otherwise downloads and builds
the wrapped SDL2 subproject. With the default `-Dexamples=auto`, Meson skips the demo only
when neither system SDL2 nor the wrap can provide it, or OpenGL is unavailable. Use
`-Dexamples=disabled` to disable it explicitly. The CMake target `microui_demo` remains
available as well.

Mouse clicks, wheel scrolling, text entry and the usual Shift/Ctrl/Alt/Return/Backspace
keys work in the windows. In a headless environment, set `SDL_VIDEODRIVER=dummy` only if
you also provide a working OpenGL context; otherwise run it on a desktop session.

## Benchmarking

`benchmark/run.sh` builds upstream C microui and this C++ port as two paired Meson
projects using the same wrapped SDL2 2.32.8, then compares them with `perf stat`:

```sh
cd benchmark
./run.sh
```

A demo-mode run produced the following averages from `summarize.py`. Ratios are
microui++/microui, so values below 1 mean fewer events for the C++ port:

```text
[demo]
event                           microui          microui++      ratio
task-clock:u                    1010.27             991.73      0.982
cycles:u                  3902560622.00      3851002053.33      0.987
instructions:u            9810611231.33      9707866956.67      0.990
branches:u                 476654182.00       457042992.67      0.959
branch-misses:u              5654750.33         5635744.67      0.997
cache-references:u          13986537.67        14183945.67      1.014
cache-misses:u               3991848.33         4025644.67      1.008
```

See `benchmark/README.md` for fixed-frame and CPU-affinity options. The harness commits
its scripts and Meson definitions, but generated upstream checkouts, downloaded SDL2
sources and result CSVs are ignored.

## Usage

```cpp
#include <microui/context.hpp>

using namespace microui;

Context context;
context.setTextWidth([](Font, std::string_view text) {
    return static_cast<int>(text.size()) * 8;
});
context.setTextHeight([](Font) { return 10; });

bool checked = false;
std::string name = "hello";
float amount = 0.5f;

context.beginFrame();
if (context.beginWindow("example", Rect{10, 10, 300, 200})) {
    context.layoutRow({100, 80}, 24);
    context.label("Name");
    context.textbox(name);
    context.checkbox("Enabled", checked);
    context.slider(amount, 0.f, 1.f);
}
context.endWindow();
context.endFrame();

for (const Command& command : context.commands()) {
    // Render CommandType::Rect, CommandType::Text, CommandType::Icon,
    // and CommandType::Clip commands. Iteration skips internal jumps.
}
```

Feed input through `context.input()` before `beginFrame()`. Provide
`textWidth`/`textHeight` callbacks before the first frame; `beginFrame()` checks them.
Drawing frame styles can be replaced with `setDrawFrame()`.

## API notes

- `Id` values are 64-bit FNV-1a hashes. `getId`, `getIdBytes`, `getIdForValue` and
  `getIdForPointer` hash the supplied bytes with the current pushed-ID parent, or with
  `HashInitial` when no parent is pushed. IDs are deterministic across contexts; there is
  no reverse map. `idFromLiteral("win")` is available as a `consteval` helper.
- `Option`, `Result`, `MouseButton`, `Key`, `Icon`, `ColorId`, `Clip` and `CommandType`
  are `enum class` types. Use `hasFlag`/`hasAny` for flags and `|`, `&`, `~` for combinations.
- Text commands hold a `std::string_view` into a per-frame arena owned by `CommandList`.
  The view is valid until `clear()` or the next `beginFrame()`, matching upstream command
  lifetime. Commands are stored in a `std::vector<Command>` using a `std::variant`, rather
  than a byte buffer.
- Layout widths, input text, formatted numbers, stacks, command lists, containers and pools
  grow dynamically. The upstream fixed capacities are not imposed.
- Pools (`containerPool_`, `treeNodePool_`) recycle their least-recently-updated item once
  they hold `Pool::DefaultCapacity` (256) entries, matching upstream eviction semantics;
  the pool size is a constructor argument when a different bound is wanted.
- `checkbox`, `slider` and `number` derive their id from the referenced object's address by
  default; explicit-id overloads (`checkbox(Id, ...)`, `slider(Id, ...)`, `number(Id, ...)`)
  are preferred when that object may move.
- `slider` and `number` ignore degenerate ranges (`high == low` or zero-width rect) instead
  of producing infinities, and skip step quantization when the scaled value overflows
  `long long`.
- `beginTreeNode`/`endTreeNode` follow the upstream convention: call `endTreeNode` only
  when `beginTreeNode` returned `Result::Active`. Forgetting to end an active node is
  caught by `endFrame()`, and a stray `endTreeNode` throws instead of silently popping an
  unrelated id.
- `containers()` returns a `std::deque<Container>&`; container pointers stay valid as the
  deque grows.
- `textboxRaw` accepts either a `std::span<char>` or a `std::string&`. `text(std::string_view)`
  does not retain the view after the call returns.
- `setStyle()` stores a pointer; the `Style` object must outlive the `Context` (or until
  `resetStyle()` is called).
- `RealFormat` and `SliderFormat` use `std::format` syntax, not printf syntax. Custom `format`
  arguments to `slider` and `number` must follow the same syntax.
- Errors from invalid API use throw `std::logic_error` instead of aborting.

## Differences from the original

- No C functions, macros or compatibility headers are provided.
- IDs are 64-bit FNV-1a hashes rather than the original 32-bit FNV-1a; numeric `Id` and
  `lastId()` values do not match the C version, but are deterministic across contexts.
- Command indices are vector indices, not byte offsets into a packed command buffer.
- `Real` is `float`, matching the original `float` typedef.

## Attribution and license

This port is derived from microui 2.02 by rxi, commit
`0850aba860959c3e75fb3e97120ca92957f9d057`. The upstream code is MIT licensed; see
`LICENSE` and `THIRD_PARTY_NOTICES.md`.
