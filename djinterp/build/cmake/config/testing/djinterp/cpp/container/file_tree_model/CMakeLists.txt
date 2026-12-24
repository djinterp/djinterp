#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the suite of C's file tree against a model of one, in DTest's C
# face, built at each of C++17 and C++23 as file_tree_model_tests_cxx<level>.
#
# path:      /build/cmake/config/testing/djinterp/cpp/container/file_tree_model/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.23
#*******************************************************************************

foreach(_level 17 23)
    set(_t file_tree_model_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/djinterp/cpp/container/parity/file_tree_model_tests.cpp"
        LIBRARIES
            djinterp_c_core
            djinterp_c_test)

    # the level asked, not the C++20 every target is given, which would raise
    # it
    set_target_properties(${_t} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)

    if (_level LESS 20)
        set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
    endif()
endforeach()
