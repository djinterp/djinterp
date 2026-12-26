#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's <chrono>, header-only, in DTest's C face, at every level
# from C++11 on, as
# re_std_chrono_tests_cxx<level>, and for its time zones, as
# re_std_time_zones_tests_cxx<level>.
#
# path:      /build/cmake/config/testing/re_std/cpp/chrono/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
#                                                            revised: 2026.12.24
#*******************************************************************************

foreach(_suite IN ITEMS chrono time_zones)
    foreach(_level IN ITEMS 11 14 17 20 23)
        set(_t re_std_${_suite}_tests_cxx${_level})

        djinterp_add_test_executable(${_t}
            SOURCES
                "${DJINTERP_TESTS_ROOT}/re_std/cpp/chrono/${_suite}_tests.cpp"
            LIBRARIES
                djinterp_c_test)

        # the level asked, not the C++20 every target is given, which would
        # raise it; without extensions, as the framework's strict ISO mode is
        set_target_properties(${_t} PROPERTIES
            CXX_STANDARD          ${_level}
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS        OFF)

        if (_level LESS 20)
            set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
        endif()
    endforeach()
endforeach()
