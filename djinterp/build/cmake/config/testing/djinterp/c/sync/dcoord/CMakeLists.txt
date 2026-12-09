# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/sync/dcoord/CMakeLists.txt
#
#   Test leaf for c/sync/dcoord.h's meeting points, in the C spec form: the
# runner in this directory, the section translation units globbed from the
# tests tree, dcoord.c and the dmutex.c it is built on, dtime.c for the
# deadlines, and DTest's C face.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.09
# =============================================================================
set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c/sync")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dcoord_tests_*.c")
djinterp_add_test_executable(c_dcoord_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dcoord_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/c/sync/dcoord.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/sync/dmutex.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/dtime.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/string_fn.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/memory/dmemory.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")
