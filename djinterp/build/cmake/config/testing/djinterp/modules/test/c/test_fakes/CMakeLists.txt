# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/test_fakes/CMakeLists.txt
#
#   Test leaf for fakes written of a header's functions, scripts/dtest/
# dtest_fakes.py run by dtest_fakes (dtest_fakes.cmake) as the programs
# build: c_test_fakes_tests links them in place of the serial port's unit,
# which REPLACES takes out of its sources, on every system;
# c_test_fakes_wrap_tests links them in front of it as the link's wrappers,
# where the link wraps (an ELF system), and elsewhere skips its tests.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.27
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/fakes")

if (TARGET djinterp_c_test_main)
    djinterp_add_test_executable(c_test_fakes_tests
        SOURCES
            "${_tests_dir}/fakes_tests.c"
            "${_tests_dir}/report.c"
            "${_tests_dir}/uart.c"
        LIBRARIES
            djinterp_c_test_main)
    dtest_fakes(c_test_fakes_tests
        HEADER "${_tests_dir}/uart.h"
        REPLACES "${_tests_dir}/uart.c")

    djinterp_add_test_executable(c_test_fakes_wrap_tests
        SOURCES
            "${_tests_dir}/fakes_wrap_tests.c"
            "${_tests_dir}/report.c"
            "${_tests_dir}/uart.c"
        LIBRARIES
            djinterp_c_test_main)
    dtest_fakes(c_test_fakes_wrap_tests
        HEADER "${_tests_dir}/uart.h"
        FUNCTIONS d_tests_uart_send d_tests_uart_status
        WRAP)
endif()
