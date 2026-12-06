project(
  'microuicpp',
  'cpp',
  version: '2.02',
  meson_version: '>= 1.0.0',
  default_options: [
    'cpp_std=c++20',
    'cpp_extensions=false',
    'warning_level=3',
  ],
)

microui_inc = include_directories('include')

microui_sources = files(
  'src/context.cpp',
  'src/controls.cpp',
  'src/windows.cpp',
)

microui_lib = static_library(
  'microui',
  microui_sources,
  include_directories: microui_inc,
  install: true,
)

microui_dep = declare_dependency(
  include_directories: microui_inc,
  link_with: microui_lib,
)

if get_option('tests')
  subdir('tests')
endif

subdir('examples')

pkg = import('pkgconfig')
pkg.generate(
  microui_lib,
  name: 'microuicpp',
  description: 'C++20 port of the microui immediate-mode user interface library',
  url: 'https://github.com/rxi/microui',
)

install_subdir('include/microui', install_dir: get_option('includedir'))
install_data(
  'LICENSE',
  'THIRD_PARTY_NOTICES.md',
  install_dir: get_option('datadir') / 'microui',
)
