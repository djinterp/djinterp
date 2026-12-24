# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/memory/CMakeLists.txt
#
#   Test leaf for c/memory/dmemory.h, in DTest's C face: the runner
# in this directory, the section translation units globbed from the tests
# tree, the sources under test, and DTest's C face, which
# djinterp_c_runtime does not carry, so the leaf compiles it.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.06
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/memory")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dmemory_tests*.c")

djinterp_add_test_executable(c_dmemory_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dmemory_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")

# memory's own programs, which are kept beside its sources
# (src/djinterp/c/memory/test). Each is compiled with memory's units and not
# linked with the runtime's: a test unit turns on checks (D_TESTING) that they
# look for in the arena and the pool, and that the runtime's leave off.
set(_memory "${DJINTERP_SRC_ROOT}/djinterp/c/memory")

foreach(_name arena dmemory pool)
    djinterp_add_test_executable(c_memory_${_name}_program_tests
        SOURCES
            "${_memory}/test/t_${_name}.c"
            "${_memory}/arena.c"
            "${_memory}/dmemory.c"
            "${_memory}/mem_common.c"
            "${_memory}/mem_source.c"
            "${_memory}/pool.c")
endforeach()
