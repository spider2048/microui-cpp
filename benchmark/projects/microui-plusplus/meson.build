project_root = '../../..'
library_sources = files(
  project_root / 'src/context.cpp',
  project_root / 'src/controls.cpp',
  project_root / 'src/windows.cpp',
)

library_includes = include_directories(project_root / 'include')
example_includes = include_directories(project_root / 'examples')

microui_core_cpp = executable(
  'microui_core_cpp',
  [library_sources, files('../../core/bench_cpp.cpp')],
  include_directories: library_includes,
  build_by_default: true,
)

microui_demo_cpp = executable(
  'microui_demo_cpp',
  [
    library_sources,
    files(
      project_root / 'examples/main.cpp',
      project_root / 'examples/demo_app.cpp',
      project_root / 'examples/renderer.cpp',
    ),
  ],
  include_directories: [library_includes, example_includes],
  dependencies: [sdl2_dep, gl_dep],
  build_by_default: true,
)
