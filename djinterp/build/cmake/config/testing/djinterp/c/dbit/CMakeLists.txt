# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/dbit/CMakeLists.txt
#
#   Test leaf for c/dbit.h, in the C spec form, built twice: at the tier env
# chooses, and with D_ENV_COMPILER_HAS_BIT_BUILTINS pre-defined to 0, so that
# the portable tier runs wherever the builtins would be chosen.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.19
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dbit_tests_*.c")

djinterp_add_test_executable(c_dbit_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dbit_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")

djinterp_add_test_executable(c_dbit_portable_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dbit_tests_runner.c"
        ${_sections}
    DEFINES
        D_ENV_COMPILER_HAS_BIT_BUILTINS=0
    LIBRARIES
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
