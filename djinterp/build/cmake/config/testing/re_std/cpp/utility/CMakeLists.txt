#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's <utility>, header-only, in DTest's C face, at every level
# from C++98 on: the umbrella by itself, as re_std_utility_tests_cxx<level>, and
# pair in full, as re_std_pair_tests_cxx<level>. MSVC has no mode below C++14.
#
# path:      /build/cmake/config/testing/re_std/cpp/utility/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
#                                                            revised: 2026.12.26
#*******************************************************************************

set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 98 11)
endif()

foreach(_suite IN ITEMS utility pair)
    foreach(_level IN LISTS _levels)
        set(_t re_std_${_suite}_tests_cxx${_level})

        djinterp_add_test_executable(${_t}
            SOURCES
                "${DJINTERP_TESTS_ROOT}/re_std/cpp/utility/${_suite}_tests.cpp"
            LIBRARIES
                djinterp_c_test)

        # the level asked, not the C++20 every target is given, which would
        # raise it; without extensions, as the framework's strict ISO mode is
        set_target_properties(${_t} PROPERTIES
            CXX_STANDARD          ${_level}
            CXX_STANDARD_REQUIRED ON
            CXX_EXTENSIONS        OFF)

        if (_level LESS 20 OR _level EQUAL 98)
            set_property(TARGET ${_t} PROPERTY COMPILE_FEATURES c_std_17)
        endif()

        if (_level EQUAL 98)
            target_compile_definitions(${_t} PRIVATE
                $<$<COMPILE_LANGUAGE:CXX>:D_CFG_ENV_ISO_STRICT=1>)
        endif()
    endforeach()
endforeach()
