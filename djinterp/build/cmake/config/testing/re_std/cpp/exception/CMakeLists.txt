#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's throw_with_nested and rethrow_if_nested, header-only, in
# DTest's C face, at every level from C++11 on, as
# re_std_nested_exception_tests_cxx<level>. MSVC has no mode below C++14.
#
# path:      /build/cmake/config/testing/re_std/cpp/exception/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
#                                                            revised: 2026.12.26
#*******************************************************************************

set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 11)
endif()

foreach(_level IN LISTS _levels)
    set(_t re_std_nested_exception_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/re_std/cpp/exception/nested_exception_tests.cpp"
        LIBRARIES
            djinterp_c_test)

    # the level asked, not the C++20 every target is given, which would raise
    # it; without extensions, as the framework's strict ISO mode is
    set_target_properties(${_t} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)

    if (_level LESS 20)
        set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
    endif()
endforeach()
