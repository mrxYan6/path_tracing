cmake_minimum_required(VERSION 3.25)

project(path_tracer LANGUAGES CXX)

option(PATH_TRACER_BUILD_TESTS "Build tests and benchmarks" ON)
option(PATH_TRACER_ENABLE_SANITIZERS "Enable sanitizers in supported builds" OFF)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

include(CompilerOptions)
include(Sanitizers)

file(GLOB_RECURSE PATH_TRACER_LIBRARY_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp")
list(REMOVE_ITEM PATH_TRACER_LIBRARY_SOURCES
    "${CMAKE_CURRENT_SOURCE_DIR}/src/cli/main.cpp")

add_library(path_tracer_lib ${PATH_TRACER_LIBRARY_SOURCES})
target_include_directories(path_tracer_lib PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/include")
path_tracer_apply_compiler_options(path_tracer_lib)
path_tracer_apply_sanitizers(path_tracer_lib)

add_executable(path_tracer "${CMAKE_CURRENT_SOURCE_DIR}/src/cli/main.cpp")
target_link_libraries(path_tracer PRIVATE path_tracer_lib)
path_tracer_apply_compiler_options(path_tracer)
path_tracer_apply_sanitizers(path_tracer)

if(PATH_TRACER_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
    add_subdirectory(benchmarks)
endif()
