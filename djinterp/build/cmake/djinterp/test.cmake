# =============================================================================
# djinterp - build/cmake/djinterp/test.cmake
#
#   djinterp_c_test: DTest's C face, test_suite.c, and its event alphabet,
# test_event.c, for the suites to link rather than compile them each. The
# C++ face's event suites link it for the alphabet, which they hold to C's
# in their parity section. Named for its module, modules/test/c.
#   It links c/filesys, which tells it whether a report goes to a terminal,
# and so whether a report asked for colour on a terminal has it.
# =============================================================================

djinterp_add_library(djinterp_c_test
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_event.c"
    LINKS
        djinterp_c_runtime
        djinterp_c_filesys)

target_compile_definitions(djinterp_c_test PUBLIC D_TESTING=1)
