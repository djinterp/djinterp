#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the chart module's C side (inc/djinterp/modules/chart/c/): one
# program, a runner in this directory over the sections found in the tests tree,
# with DTest's C face from djinterp_c_test, and the module's library.
#
#
# path:      /build/cmake/config/testing/djinterp/modules/chart/c/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
#                                                            revised: 2026.12.26
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/chart/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/chart_tests*.c")

djinterp_add_test_executable(c_chart_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/chart_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_chart
        djinterp_c_test
    INCLUDES
        "${_tests_dir}")
