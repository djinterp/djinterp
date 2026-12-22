# container's C linkage test suite - leaf recipe.
#
#   One executable: a C++ unit that includes container's fifteen C headers
# without extern "C" and takes a function of each by address, linked against
# their C sources, compiled here as C. It links only if every header
# declares C linkage. The sources' own calls reach filter.c, the runtime and
# the filesys library.

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container")
set(_c_dir     "${DJINTERP_SRC_ROOT}/djinterp/c/container")

djinterp_add_test_executable(c_linkage_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/c_linkage_tests_runner.cpp"
        "${_tests_dir}/c_linkage_tests_headers.cpp"
        "${_c_dir}/array/array.c"
        "${_c_dir}/array/array_common.c"
        "${_c_dir}/array/circular_array.c"
        "${_c_dir}/array/ptr_array.c"
        "${_c_dir}/buffer/buffer_common.c"
        "${_c_dir}/buffer/text_buffer.c"
        "${_c_dir}/map/min_enum_map.c"
        "${_c_dir}/node/linked_node.c"
        "${_c_dir}/registry/registry.c"
        "${_c_dir}/registry/registry_common.c"
        "${_c_dir}/stack/min_stack.c"
        "${_c_dir}/tree/file/file_tree.c"
        "${_c_dir}/vector/ptr_vector.c"
        "${_c_dir}/vector/vector.c"
        "${_c_dir}/vector/vector_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/filter.c"
    INCLUDES
        "${_tests_dir}"             # suite header
    LIBRARIES
        djinterp_c_filesys)
