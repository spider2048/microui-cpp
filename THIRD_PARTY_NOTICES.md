# Third-party notices

This project is a C++20 transpilation of microui 2.02.

- Upstream project: https://github.com/rxi/microui
- Upstream commit: `0850aba860959c3e75fb3e97120ca92957f9d057`
- Upstream copyright: Copyright (c) 2024 rxi
- Upstream license: MIT (reproduced in `LICENSE`)

The port preserves the original behavior and public concepts while replacing the C API with
a class-based C++ API.

The SDL2 example additionally uses the embedded font atlas and layout from upstream
`demo/atlas.inl` and `demo/main.c` (same commit and license); `examples/atlas.hpp` is a
C++ conversion of that asset.

The Meson build can fetch SDL2 2.32.8 from the Meson wrapdb via `subprojects/sdl2.wrap`.
SDL2 is licensed under the zlib license: https://github.com/libsdl-org/SDL/blob/main/LICENSE.txt
