examples_option = get_option('examples')

sdl2_dep = dependency('sdl2', required: examples_option)
gl_dep = dependency('gl', required: examples_option)

if sdl2_dep.found() and gl_dep.found()
  microui_demo_exe = executable(
    'microui_demo',
    files(
      'main.cpp',
      'demo_app.cpp',
      'renderer.cpp',
    ),
    include_directories: include_directories('.'),
    dependencies: [microui_dep, sdl2_dep, gl_dep],
  )
else
  message('Skipping microui_demo: SDL2 and/or OpenGL development files not found')
endif
