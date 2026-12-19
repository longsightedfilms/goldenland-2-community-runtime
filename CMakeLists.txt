cmake_minimum_required(VERSION 3.20)

project(goldenland2_runtime
    VERSION 0.1.0
    DESCRIPTION "Community runtime extension for GoldenLand 2"
    LANGUAGES C
)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/version.h.in"
    "${CMAKE_CURRENT_BINARY_DIR}/generated/version.h"
    @ONLY
)

# GoldenLand 2 is a 32-bit process. A DLL loaded into it must also be x86.
if(NOT CMAKE_SIZEOF_VOID_P EQUAL 4)
    message(FATAL_ERROR
        "GoldenLand 2 Runtime must be built for 32-bit x86. "
        "Configure CMake from an x86 compiler environment or use a Win32 generator."
    )
endif()

add_library(gl2runtime SHARED
    src/dllmain.c
    src/runtime.c
    src/log.c
    src/hooks/iat.c
    src/gl2runtime.def
)

target_include_directories(gl2runtime
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_BINARY_DIR}/generated"
)

target_compile_features(gl2runtime PRIVATE c_std_11)

target_compile_definitions(gl2runtime PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
    GL2RUNTIME_BUILD
)

if(MSVC)
    target_compile_options(gl2runtime PRIVATE /W4)
else()
    target_compile_options(gl2runtime PRIVATE -Wall -Wextra -Wpedantic)
endif()

set_target_properties(gl2runtime PROPERTIES
    OUTPUT_NAME "gl2runtime"
    C_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN YES
)

add_executable(gl2runtime_launcher
    tests/launcher.c
)

target_compile_features(gl2runtime_launcher PRIVATE c_std_11)

target_compile_definitions(gl2runtime_launcher PRIVATE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    UNICODE
    _UNICODE
)

if(MSVC)
    set_property(TARGET gl2runtime gl2runtime_launcher
        PROPERTY MSVC_RUNTIME_LIBRARY
        "MultiThreaded$<$<CONFIG:Debug>:Debug>"
    )
endif()