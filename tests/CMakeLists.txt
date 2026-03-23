file(GLOB TEST_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/unit/*_test.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/integration/*_test.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/regression/*_test.cpp")

# The feature suites rely on file globs so new area-sampling validation tests
# and MIS-upgrade validation tests are picked up without additional target
# registration.
foreach(test_source IN LISTS TEST_SOURCES)
    get_filename_component(test_name "${test_source}" NAME_WE)
    add_executable("${test_name}" "${test_source}"
        "${CMAKE_CURRENT_SOURCE_DIR}/test_support.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/integration/scene_fixture.cpp")
    target_link_libraries("${test_name}" PRIVATE path_tracer_lib)
    target_include_directories("${test_name}" PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    path_tracer_apply_compiler_options("${test_name}")
    path_tracer_apply_sanitizers("${test_name}")
    add_test(NAME "${test_name}" COMMAND "${test_name}")
endforeach()
