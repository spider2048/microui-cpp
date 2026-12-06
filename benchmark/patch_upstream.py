#!/usr/bin/env python3
"""Create frame- or time-limited, wrap-compatible copies of the upstream demo sources."""

from __future__ import annotations

import sys
from pathlib import Path


def replace_once(text: str, old: str, new: str, path: Path) -> str:
    if old not in text:
        raise SystemExit(f"upstream source changed: missing patch target in {path}: {old!r}")
    return text.replace(old, new, 1)


def main() -> int:
    if len(sys.argv) != 3:
        raise SystemExit("usage: patch_upstream.py UPSTREAM_ROOT OUTPUT_DIR")
    upstream = Path(sys.argv[1])
    output = Path(sys.argv[2])
    output.mkdir(parents=True, exist_ok=True)

    main_source = (upstream / "demo/main.c").read_text(encoding="utf-8")
    main_source = replace_once(
        main_source,
        "#include <SDL2/SDL.h>\n#include <stdio.h>\n",
        "#include <SDL.h>\n#include <stdio.h>\n#include <stdlib.h>\n#include <string.h>\n",
        upstream / "demo/main.c",
    )
    main_source = replace_once(
        main_source,
        "static  char logbuf[64000];",
        "static int benchmark_frames = 0;\n"
        "static int benchmark_seconds = 0;\n"
        "static  char logbuf[64000];",
        upstream / "demo/main.c",
    )
    main_source = replace_once(
        main_source,
        "  r_init();\n",
        "  r_init();\n\n"
        "  for (int i = 1; i < argc; i++) {\n"
        "    if (!strcmp(argv[i], \"--seconds\") && i + 1 < argc) {\n"
        "      benchmark_seconds = atoi(argv[++i]);\n"
        "    } else if (!strcmp(argv[i], \"--frames\") && i + 1 < argc) {\n"
        "      benchmark_frames = atoi(argv[++i]);\n"
        "    } else if (argv[i][0] != '-') {\n"
        "      benchmark_frames = atoi(argv[i]);\n"
        "    } else {\n"
        "      return 2;\n"
        "    }\n"
        "  }\n"
        "  Uint32 benchmark_start = SDL_GetTicks();\n",
        upstream / "demo/main.c",
    )
    main_source = replace_once(
        main_source,
        "  for (;;) {\n    /* handle SDL events */",
        "  int benchmark_frame = 0;\n"
        "  for (;;) {\n"
        "    if (benchmark_frames > 0 && benchmark_frame >= benchmark_frames) { break; }\n"
        "    if (benchmark_seconds > 0 &&\n"
        "        SDL_GetTicks() - benchmark_start >= (Uint32) benchmark_seconds * 1000) {\n"
        "      break;\n"
        "    }\n"
        "    benchmark_frame++;\n\n"
        "    /* handle SDL events */",
        upstream / "demo/main.c",
    )
    main_source = replace_once(
        main_source,
        "  return 0;\n}\n",
        '  printf("frames=%d\\n", benchmark_frame);\n  return 0;\n}\n',
        upstream / "demo/main.c",
    )
    (output / "main.c").write_text(main_source, encoding="utf-8")

    renderer_source = (upstream / "demo/renderer.c").read_text(encoding="utf-8")
    renderer_source = replace_once(
        renderer_source,
        "#include <SDL2/SDL.h>\n#include <SDL2/SDL_opengl.h>\n",
        "#include <SDL.h>\n#include <SDL_opengl.h>\n#include <string.h>\n",
        upstream / "demo/renderer.c",
    )
    (output / "renderer.c").write_text(renderer_source, encoding="utf-8")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
