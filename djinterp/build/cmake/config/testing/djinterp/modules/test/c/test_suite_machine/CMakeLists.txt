# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_suite_machine/CMakeLists.txt
#
#   Test leaf for section 3.8 of modules/test/c/test_suite.h, the test djin:
# a run's options as an option_env schema, and the djin `test` that holds
# them with the counters' rows, which compile only with D_CFG_TEST_MACHINE:
# this leaf sets it. The runner in this directory, the section translation
# units globbed from the tests tree, DTest's C face built with the knob (the
# suite and the counters), and option_env.c, the registry and the option core
# they stand on.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.03
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c")

file(GLOB _sections CONFIGURE_DEPENDS
     "${_tests_dir}/test_suite_machine_tests_*.c")

djinterp_add_test_executable(c_test_suite_machine_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_suite_machine_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/util/counter/test_counter.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/util/counter/test_counter_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/counter/counter.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_env.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_env_registry.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/option/option_set_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
    DEFINES
        D_CFG_TEST_MACHINE=1
    INCLUDES
        "${_tests_dir}")
