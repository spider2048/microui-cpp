cmake_minimum_required(VERSION 3.20)

project(microuicpp VERSION 2.02 LANGUAGES CXX)

option(MICROUI_EXPORT_COMPILE_COMMANDS "Generate compile_commands.json" ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS "${MICROUI_EXPORT_COMPILE_COMMANDS}")

add_library(microui STATIC
    src/context.cpp
    src/controls.cpp
    src/windows.cpp
)

target_compile_features(microui PUBLIC cxx_std_20)
set_target_properties(microui PROPERTIES CXX_EXTENSIONS OFF)

target_include_directories(microui
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

option(MICROUI_BUILD_TESTS "Build microuicpp tests" ON)

if(MICROUI_BUILD_TESTS)
    enable_testing()

    add_executable(microui_tests tests/microui_tests.cpp)
    target_link_libraries(microui_tests PRIVATE microui)
    target_compile_features(microui_tests PRIVATE cxx_std_20)

    add_test(NAME microui_tests COMMAND microui_tests)
endif()

include(GNUInstallDirs)

install(TARGETS microui
    EXPORT microuiTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
)
install(EXPORT microuiTargets
    FILE microuiTargets.cmake
    NAMESPACE microui::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/microui
)

include(CMakePackageConfigHelpers)
configure_package_config_file(
    cmake/microuiConfig.cmake.in
    "${CMAKE_CURRENT_BINARY_DIR}/cmake/microuiConfig.cmake"
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/microui
)
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/cmake/microuiConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/cmake/microuiConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/cmake/microuiConfigVersion.cmake"
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/microui
)

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES LICENSE THIRD_PARTY_NOTICES.md DESTINATION ${CMAKE_INSTALL_DATADIR}/microui)

option(MICROUI_BUILD_EXAMPLES "Build the SDL2 microui demo" ON)

if(MICROUI_BUILD_EXAMPLES)
    find_package(SDL2 QUIET)
    find_package(OpenGL QUIET)

    if(SDL2_INCLUDE_DIR AND SDL2_LIBRARY)
        set(SDL2_FOUND TRUE)
        set(SDL2_INCLUDE_DIRS ${SDL2_INCLUDE_DIR})
        set(SDL2_LIBRARIES ${SDL2_LIBRARY})
    endif()

    if(NOT SDL2_FOUND)
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(PC_SDL2 QUIET sdl2)
            if(PC_SDL2_FOUND)
                set(SDL2_FOUND TRUE)
                set(SDL2_INCLUDE_DIRS ${PC_SDL2_INCLUDE_DIRS})
                set(SDL2_LIBRARY_DIRS ${PC_SDL2_LIBRARY_DIRS})
                set(SDL2_LIBRARIES ${PC_SDL2_LIBRARIES})
            endif()
        endif()
    endif()

    if(SDL2_FOUND AND (OpenGL_FOUND OR OPENGL_FOUND))
        add_executable(microui_demo
            examples/main.cpp
            examples/demo_app.cpp
            examples/renderer.cpp
        )
        target_compile_features(microui_demo PRIVATE cxx_std_20)
        target_include_directories(microui_demo PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/examples)
        target_link_libraries(microui_demo PRIVATE microui)

        if(TARGET OpenGL::GL)
            target_link_libraries(microui_demo PRIVATE OpenGL::GL)
        elseif(OPENGL_gl_LIBRARY)
            target_link_libraries(microui_demo PRIVATE ${OPENGL_gl_LIBRARY})
        endif()

        if(TARGET SDL2::SDL2main)
            target_link_libraries(microui_demo PRIVATE SDL2::SDL2main)
        endif()
        if(TARGET SDL2::SDL2)
            target_link_libraries(microui_demo PRIVATE SDL2::SDL2)
        else()
            target_include_directories(microui_demo PRIVATE ${SDL2_INCLUDE_DIRS})
            if(SDL2_LIBRARY_DIRS)
                target_link_directories(microui_demo PRIVATE ${SDL2_LIBRARY_DIRS})
            endif()
            target_link_libraries(microui_demo PRIVATE ${SDL2_LIBRARIES})
        endif()
    else()
        message(STATUS "Skipping microui_demo: SDL2 and/or OpenGL development files not found")
    endif()
endif()
