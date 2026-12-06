project(
  'microui-benchmarks',
  ['c', 'cpp'],
  version: '1.0',
  default_options: [
    'c_std=gnu11',
    'cpp_std=c++20',
    'warning_level=2',
    'buildtype=release',
  ],
)

sdl2_dep = dependency('sdl2', required: true)
gl_dep = dependency('gl', required: true)

subdir('projects/microui')
subdir('projects/microui-plusplus')
