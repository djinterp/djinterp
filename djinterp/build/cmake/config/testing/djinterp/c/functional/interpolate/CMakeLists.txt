# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/functional/interpolate/CMakeLists.txt
#
#    Test leaf for functional/interpolate.h, in DTest's C face: the runner in this
# directory, the section translation units globbed from the tests tree, the
# sources under test and their dependencies, and DTest's C face, which
# it links as the framework's library, djinterp_c_test.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.03
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/functional")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/interpolate_tests*.c")

djinterp_add_test_executable(c_interpolate_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/interpolate_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/interpolate.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/producer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/reducer.c"
    INCLUDES
        "${_tests_dir}"
    LIBRARIES
        djinterp_c_test)
