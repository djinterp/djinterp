#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's <cmath>, header-only: the standalone program of
# tests/unintegrated, where it stands, which holds the arithmetic a constant
# expression uses to the C library's. C++98 has no constant expression, C++14
# the first, as re_std_cmath_tests_cxx<level>.
#
# path:      /build/cmake/config/testing/re_std/cpp/cmath/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.23
#*******************************************************************************

foreach(_level IN ITEMS 98 14 20 23)
    set(_t re_std_cmath_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/unintegrated/re_std/cpp/cmath/cmath_tests.cpp")

    # the level asked, not the C++20 every target is given, which would raise
    # it; without extensions, as the framework's strict ISO mode is
    set_target_properties(${_t} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)

    if (_level LESS 20 OR _level EQUAL 98)
        set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
    endif()
endforeach()
