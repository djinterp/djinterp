#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for memory's C++ programs, which are kept beside its sources
# (src/djinterp/cpp/memory/test).
#
# path:      /build/cmake/config/testing/djinterp/cpp/memory/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

djinterp_add_test_programs(cpp_memory
    SOURCES
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/memory/test/t_cpp.cpp"
        "${DJINTERP_SRC_ROOT}/djinterp/cpp/memory/test/t_strategy.cpp"
    LIBRARIES
        djinterp_c_core)
