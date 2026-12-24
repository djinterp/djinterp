#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for cpp/paradigm/path, whose test is a program of its own.
#
# path:      /build/cmake/config/testing/djinterp/cpp/paradigm/path/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

djinterp_add_test_programs(cpp_paradigm
    SOURCES
        "${DJINTERP_TESTS_ROOT}/djinterp/cpp/paradigm/path/t_path_span.cpp"
    LIBRARIES
        djinterp_c_core)
