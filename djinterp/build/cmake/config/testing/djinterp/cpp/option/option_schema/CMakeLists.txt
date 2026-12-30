# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/option/option_schema/CMakeLists.txt
#
#   Test leaf for option's C face in C++ (cpp/option/option_schema.hpp), a
# CTest test:
#     - cpp_option_schema_tests: tests/unintegrated's t_option_schema.cpp, one
#       schema expanded in C++ and in C (option_schema_table.c), which must
#       give the same set. A standalone program that exits 0 only when every
#       check passes; it links the option set's C units.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/option/option_schema/CMakeLists.txt
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
#                                                            revised: 2026.12.28
# =============================================================================

set(_option "${DJINTERP_SRC_ROOT}/djinterp/c/option")

djinterp_add_test_executable(cpp_option_schema_tests
    SOURCES
        "${DJINTERP_TESTS_ROOT}/unintegrated/cpp/option/t_option_schema.cpp"
        "${DJINTERP_TESTS_ROOT}/djinterp/c/option/option_schema_table.c"
        "${_option}/option_set.c"
        "${_option}/option_set_common.c"
        "${_option}/option_common.c")
