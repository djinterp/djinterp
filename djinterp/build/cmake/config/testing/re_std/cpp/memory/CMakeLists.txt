#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's smart pointers, header-only, in DTest's C face, against
# std's, as re_std_memory_tests_cxx<level>; and for ranges' algorithms of raw
# memory, as re_std_ranges_memory_tests_cxx<level>.
#
# path:      /build/cmake/config/testing/re_std/cpp/memory/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.27
#*******************************************************************************

foreach(_level IN ITEMS 20 23)
    set(_t re_std_memory_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/re_std/cpp/memory/memory_tests.cpp"
        LIBRARIES
            djinterp_c_test)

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

# the algorithms of raw memory by ranges, from re_std's own floor on
set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 11)
endif()

foreach(_level IN LISTS _levels)
    set(_t re_std_ranges_memory_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/re_std/cpp/memory/ranges_memory_tests.cpp"
        LIBRARIES
            djinterp_c_test)

    set_target_properties(${_t} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)

    if (_level LESS 20)
        set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
    endif()
endforeach()
