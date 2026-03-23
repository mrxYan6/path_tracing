file(GLOB BENCHMARK_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/*.cpp")

# Benchmarks stay auto-discovered so paired area-mis/full-mis executables can
# be added by feature work without editing this file again.
foreach(benchmark_source IN LISTS BENCHMARK_SOURCES)
    get_filename_component(benchmark_name "${benchmark_source}" NAME_WE)
    add_executable("${benchmark_name}" "${benchmark_source}")
    target_link_libraries("${benchmark_name}" PRIVATE path_tracer_lib)
    target_include_directories("${benchmark_name}" PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    path_tracer_apply_compiler_options("${benchmark_name}")
    path_tracer_apply_sanitizers("${benchmark_name}")
endforeach()
