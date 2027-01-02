# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/c/env/CMakeLists.txt
#
#   Test leaf for env/env.h, in DTest's C face: the runner
# in this directory, the section translation units globbed from the tests
# tree, env_arch.c, which the compiler checks as it compiles it, and DTest's
# C face, which djinterp_c_runtime does not yet carry (a request to lane A).
#   And c_env_printer_tests: tests/unintegrated's t_env_printer.c, the
# environment printer's report from C, a standalone program that exits 0
# only when every check passes; it links the printer, option_env's units
# and the stream's file and template units with c/filesys's library.
#   And c_env_printer_contracts_tests: each of env_printer.h's and
# env_printer_options.h's functions held to its header, in DTest's C face,
# with its runner in this directory and the same units.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.11.06
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/c")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/env_tests*.c")

djinterp_add_test_executable(c_env_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/env_tests_runner.c"
        ${_sections}
        "${DJINTERP_SRC_ROOT}/djinterp/env/env_arch.c"
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES
        "${_tests_dir}")

set(_c "${DJINTERP_SRC_ROOT}/djinterp/c")

set(_env_printer_units
    "${DJINTERP_SRC_ROOT}/djinterp/env/env_printer.c"
    "${_c}/option/option_env.c"
    "${_c}/option/option_env_registry.c"
    "${_c}/option/option_set_common.c"
    "${_c}/option/option_common.c"
    "${_c}/util/ostream/ostream_file.c"
    "${_c}/text/ostream_template.c")

djinterp_add_test_executable(c_env_printer_tests
    SOURCES
        "${DJINTERP_TESTS_ROOT}/unintegrated/c/env/t_env_printer.c"
        ${_env_printer_units}
    LIBRARIES djinterp_c_filesys)

djinterp_add_test_executable(c_env_printer_contracts_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/env_printer_contracts_tests_runner.c"
        "${_tests_dir}/env_printer_contracts_tests.c"
        ${_env_printer_units}
        "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c"
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_filesys)
