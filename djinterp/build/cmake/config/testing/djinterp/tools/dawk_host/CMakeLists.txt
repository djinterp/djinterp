# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/tools/dawk_host/CMakeLists.txt
#
#   Test leaf for dawk's host face, in the C spec form: what a program that
# runs awk inside itself uses of the interpreter - the output sink, text
# input and d_awk_interp_set_variable (dinterp.h) - the awk frame and
# d_awk_frame_apply (dframe.h), and the block-end scanner (dscan.h). One CTest test, djinterp_dawk_host_tests,
# its runner in this directory and its sections globbed from the tests tree.
#   It builds the interpreter's own units, which the tools/dawk leaf leaves
# out, the option core the frame stands on, and parse's diagnostic unit,
# which the scanner reports through. The interpreter opens pipes
# with POSIX's popen, so the leaf is built where the C library declares it
# in a strict ISO mode with _XOPEN_SOURCE=700, as dawk's units are compiled,
# and skipped elsewhere: under MSVC, and MinGW's strict mode, which name it
# _popen. DTest's C face comes from djinterp_c_test, which every test
# program links.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.02
# =============================================================================

include(CheckSymbolExists)

set(CMAKE_REQUIRED_DEFINITIONS -D_XOPEN_SOURCE=700)
check_symbol_exists(popen "stdio.h" DJINTERP_DAWK_HOST_HAS_POPEN)
unset(CMAKE_REQUIRED_DEFINITIONS)

if (NOT DJINTERP_DAWK_HOST_HAS_POPEN)
    message(STATUS
            "djinterp_dawk_host_tests: skipped; the C library declares no "
            "popen, which dawk's interpreter opens pipes with")
    return()
endif()

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/tools/dawk/host")
set(_dawk      "${DJINTERP_SRC_ROOT}/djinterp/tools/dawk")
set(_option    "${DJINTERP_SRC_ROOT}/djinterp/c/option")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/dawk_host_tests_*.c")

djinterp_add_test_executable(djinterp_dawk_host_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/dawk_host_tests_runner.c"
        ${_sections}
        "${_dawk}/dframe.c"
        "${_dawk}/dframe_apply.c"
        "${_dawk}/dscan.c"
        "${_dawk}/dinterp.c"
        "${_dawk}/dparse.c"
        "${_dawk}/dlex.c"
        "${_dawk}/dvalue.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/util/dregex.c"
        "${_option}/option_common.c"
        "${_option}/option_env.c"
        "${_option}/option_env_registry.c"
        "${_option}/option_set.c"
        "${_option}/option_set_common.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/parse/c/diagnostic.c"
    DEFINES
        _XOPEN_SOURCE=700
    INCLUDES
        "${_tests_dir}")

# the interpreter's units use the C library's mathematics, its own library
# where it has one
if (UNIX)
    target_link_libraries(djinterp_dawk_host_tests PRIVATE m)
endif()
