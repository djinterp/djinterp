# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/memory/memory_machine/CMakeLists.txt
#
#   Test leaf for the pool's opt-in abstract machine (pool.h, section VIII),
# which compiles only with D_CFG_POOL_MACHINE: this leaf sets it, and runs
# the whole memory suite so. It builds without the guard bands, too, so the
# readings that need them are unbuilt here, and the suite sees them refused,
# at init and by name. memory_tests runs the same suite with both checks and
# no machine. The runner is memory_tests', and the sources are its, with
# option_env.c and the option core it stands on.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.23
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/memory")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/memory_tests_*.cpp")
list(FILTER _sections EXCLUDE REGEX "_(main|runner)\\.cpp$")

djinterp_add_test_executable(memory_machine_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/../memory/memory_tests_runner.cpp"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/mem_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/mem_source.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/arena.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/pool.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_env.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_set_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/modules/test/test_suite.c"
    DEFINES
        D_CFG_POOL_MACHINE=1
        D_CFG_MEM_REDZONE=0
    INCLUDES
        "${_tests_dir}")
