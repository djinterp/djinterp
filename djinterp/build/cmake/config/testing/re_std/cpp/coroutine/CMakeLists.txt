#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's <coroutine>, header-only and empty below C++20: the
# standalone program of tests/unintegrated, where it stands, as
# re_std_coroutine_tests_cxx<level>.
#
# path:      /build/cmake/config/testing/re_std/cpp/coroutine/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
#                                                            revised: 2026.12.23
#*******************************************************************************

foreach(_level IN ITEMS 20 23)
    set(_t re_std_coroutine_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/unintegrated/re_std/cpp/coroutine/coroutine_tests.cpp")

    # the level asked, not the C++20 every target is given, which would raise
    # it; without extensions, as the framework's strict ISO mode is
    set_target_properties(${_t} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
endforeach()
