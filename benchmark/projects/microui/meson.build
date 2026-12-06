upstream_root = '../../.deps/microui'
patched_demo_root = '../../.deps/microui-demo'

upstream_src = include_directories(upstream_root / 'src')
upstream_demo = include_directories(upstream_root / 'demo')
patched_demo = include_directories(patched_demo_root)

microui_c = files(upstream_root / 'src/microui.c')

microui_core_c = executable(
  'microui_core_c',
  [microui_c, files('../../core/bench_c.c')],
  include_directories: upstream_src,
  build_by_default: true,
)

microui_demo_c = executable(
  'microui_demo_c',
  [
    microui_c,
    files(patched_demo_root / 'renderer.c'),
    files(patched_demo_root / 'main.c'),
  ],
  include_directories: [upstream_src, upstream_demo, patched_demo],
  dependencies: [sdl2_dep, gl_dep],
  c_args: ['-include', 'string.h'],
  build_by_default: true,
)
