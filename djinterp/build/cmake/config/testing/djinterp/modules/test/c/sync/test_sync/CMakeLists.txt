# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/modules/test/c/sync/test_sync/CMakeLists.txt
#
#   Test leaf for DTest's C sync helpers, test.sync's c/sync/test_thread.h
# and test_concurrent.h, in the C spec form: the runner in this directory and
# the section translation units globbed from the tests tree. The helpers are
# djinterp_c_test_sync, which brings DTest's C face and c/sync with it.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================
set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/test/c/sync")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/test_sync_tests_*.c")
djinterp_add_test_executable(c_test_sync_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/test_sync_tests_runner.c"
        ${_sections}
    LIBRARIES
        djinterp_c_test_sync
    INCLUDES
        "${_tests_dir}")
