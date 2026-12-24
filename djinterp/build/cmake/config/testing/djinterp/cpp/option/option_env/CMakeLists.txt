# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/option/option_env/CMakeLists.txt
#
#   Test leaf for option_env's C++ face (cpp/option/option_env.hpp), a CTest
# test:
#     - cpp_option_env_tests: tests/unintegrated's t_option_env.cpp, the
#       view, the environment as root and child, and the override over a
#       frame C made. A standalone program that exits 0 only when every
#       check passes; it links option_env's C units.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/option/option_env/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
# =============================================================================

set(_option "${DJINTERP_SRC_ROOT}/djinterp/c/option")

djinterp_add_test_executable(cpp_option_env_tests
    SOURCES
        "${DJINTERP_TESTS_ROOT}/unintegrated/cpp/option/t_option_env.cpp"
        "${_option}/option_env.c"
        "${_option}/option_set_common.c"
        "${_option}/option_common.c")
