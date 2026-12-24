#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the value types' comparisons, orders and hashes, in DTest's C
# face, built at each level from C++17, as cpp_value_operators_tests_cxx<level>:
# at C++17 the relations are written out, and from C++20 they come from <=>.
#
# path:      /build/cmake/config/testing/djinterp/cpp/value_operators/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

foreach(_level 17 20 23)
    set(_t cpp_value_operators_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/djinterp/cpp/value_operators_tests.cpp"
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
