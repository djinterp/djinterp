# =============================================================================
# djinterp - build/cmake/djinterp/test.cmake
#
#   djinterp_c_test: DTest's C face, test_suite.c, its event alphabet,
# test_event.c, and the shared test node and its rows, test_object.c and
# test_metadata.c, for the suites to link rather than compile them each. The
# C++ face's event suites link it for the alphabet, which they hold to C's
# in their parity section. Named for its module, modules/test/c.
#   It links c/filesys, which tells it whether a report goes to a terminal,
# and so whether a report asked for colour on a terminal has it.
#   Its units are test_sources.cmake's first list, kept beside this file
# with what the face calls, for the builds that compile the face themselves.
#   djinterp_c_test_main: the main a program of registered tests links
# (test_register.h), which runs them all; a library of its one unit.
#   djinterp_c_test_wrap: the wrappers of the C library's time calls
# (test_wrap.c), which route them through dtime's time source so a test's
# clock reaches them, and of its file calls (test_wrap_files.c), which route
# them through dio's fault hook so a test's faults do; a library of the two
# units, each pulled in by the calls the program wraps, which a program
# links by dtest_wrap_libc (dtest_wrap.cmake), as its link wraps them.
#   djinterp_c_test_text: the checks of a text by its patterns
# (test_pattern.c, test_pattern_options.c), as LLVM's FileCheck has them,
# and of a transcript's commands by what each printed (test_transcript.c,
# test_transcript_options.c), as cram's tests are, with the regular
# expressions both match by (c/util/dregex.c, which no other library
# holds); a library of its own, so that a suite that matches no pattern
# and runs no transcript links no regular expressions through DTest.
#   djinterp_c_test_sync: test.sync's C face, the managed threads and the
# runs on them, over c/sync. A library of its own, so a suite that never
# starts a thread links no thread library through DTest.
#   dtest_discover_tests (dtest_discover.cmake): a DTest program's tests,
# each a CTest test of its own, for a CMakeLists that asks for them.
#   dtest_fakes (dtest_fakes.cmake): fakes of a header's functions for a test
# program, written as it builds by scripts/dtest/dtest_fakes.py, in place of
# the real unit or, by the link's --wrap, in front of it.
#   dtest_mocks (dtest_mocks.cmake): mock classes of a C++ header's
# interfaces for a test program, written as it builds by
# scripts/dtest/dtest_mocks.py where libclang is found.
#   djinterp_c_test_output: test.output's C face, the report model, the
# runner's builder and the documents it writes: the content, the page design,
# the PDF, the layout tree, the packaging and the layout's own test module,
# over djinterp_c_document. A library of its
# own, so that a suite that writes no report need not link it.
# =============================================================================

include("${CMAKE_CURRENT_LIST_DIR}/test_sources.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dtest_discover.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dtest_wrap.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dtest_fakes.cmake")
include("${CMAKE_CURRENT_LIST_DIR}/dtest_mocks.cmake")

djinterp_add_library(djinterp_c_test
    SOURCES
        ${DJINTERP_C_TEST_SOURCES}
    LINKS
        djinterp_c_runtime
        djinterp_c_filesys)

target_compile_definitions(djinterp_c_test PUBLIC D_TESTING=1)

djinterp_add_library(djinterp_c_test_main
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_main.c"
    LINKS
        djinterp_c_test)

djinterp_add_library(djinterp_c_test_wrap
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_wrap.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_wrap_files.c"
    LINKS
        djinterp_c_test)

djinterp_add_library(djinterp_c_test_text
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_pattern.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_pattern_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_transcript.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_transcript_options.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/dregex.c"
    LINKS
        djinterp_c_test)

djinterp_add_library(djinterp_c_test_sync
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/sync/test_thread.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/sync/test_concurrent.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/sync/test_stress.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/sync/test_race.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/sync/test_invariant.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/sync/test_deadlock.c"
    LINKS
        djinterp_c_test
        djinterp_c_sync)

set(_djinterp_test_output_dir
    "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/output")

djinterp_add_library(djinterp_c_test_output
    SOURCES
        "${_djinterp_test_output_dir}/test_report.c"
        "${_djinterp_test_output_dir}/test_report_runner.c"
        "${_djinterp_test_output_dir}/test_report_content.c"
        "${_djinterp_test_output_dir}/test_report_document.c"
        "${_djinterp_test_output_dir}/test_report_document_options.c"
        "${_djinterp_test_output_dir}/test_report_pdf.c"
        "${_djinterp_test_output_dir}/test_layout.c"
        "${_djinterp_test_output_dir}/test_packaging.c"
        "${_djinterp_test_output_dir}/test_layout_suite.c"
    LINKS
        djinterp_c_test
        djinterp_c_document
        djinterp_c_runtime)
