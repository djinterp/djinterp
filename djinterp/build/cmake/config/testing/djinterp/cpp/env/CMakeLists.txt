# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/env/CMakeLists.txt
#
#   Test leaf for the environment printer's C++ face (env/env_printer.hpp),
# a CTest test:
#     - cpp_env_printer_tests: tests/unintegrated's t_env_printer.cpp, the
#       report from C++, with D_CFG_ENV_PRINTER_CPP_FEATURES at 1, as the
#       ladder builds it. A standalone program that exits 0 only when every
#       check passes; it links the printer, option_env's units and the
#       stream's file and template units with c/filesys's library.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/env/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
# =============================================================================

set(_c "${DJINTERP_SRC_ROOT}/djinterp/c")

djinterp_add_test_executable(cpp_env_printer_tests
    SOURCES
        "${DJINTERP_TESTS_ROOT}/unintegrated/cpp/env/t_env_printer.cpp"
        "${DJINTERP_SRC_ROOT}/djinterp/env/env_printer.c"
        "${_c}/option/option_env.c"
        "${_c}/option/option_env_registry.c"
        "${_c}/option/option_set_common.c"
        "${_c}/option/option_common.c"
        "${_c}/util/ostream/ostream_file.c"
        "${_c}/text/ostream_template.c"
    DEFINES   D_CFG_ENV_PRINTER_CPP_FEATURES=1
    LIBRARIES djinterp_c_filesys)
