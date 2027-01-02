#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's ranges, header-only, in DTest's C face: against plain
# loops at each level the views have code for, C++11 to C++23, as
# re_std_ranges_tests_cxx<level>, and against std's views at the two levels that
# have them, as re_std_ranges_std_tests_cxx<level>, and one on another, as
# re_std_ranges_std_pairs_tests_cxx<level>. ranges::to has a suite of its own,
# re_std_ranges_to_tests_cxx<level>. MSVC has no mode below C++14.
#
# path:      /build/cmake/config/testing/re_std/cpp/ranges/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.27
#*******************************************************************************

set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 11)
endif()

set(_tests "")
foreach(_level IN LISTS _levels)
    list(APPEND _tests
        "ranges_tests|ranges_tests|${_level}"
        "ranges_to_tests|ranges_tests_to|${_level}")
endforeach()
list(APPEND _tests
    "ranges_std_tests|ranges_tests_std|20"
    "ranges_std_tests|ranges_tests_std|23"
    "ranges_std_pairs_tests|ranges_tests_std_pairs|20"
    "ranges_std_pairs_tests|ranges_tests_std_pairs|23")

foreach(_test IN LISTS _tests)
    string(REPLACE "|" ";" _parts "${_test}")
    list(GET _parts 0 _name)
    list(GET _parts 1 _source)
    list(GET _parts 2 _level)
    set(_t re_std_${_name}_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/re_std/cpp/ranges/${_source}.cpp"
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
