# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/re_std/cpp/algorithm/CMakeLists.txt
#
#   Test leaf for re_std's algorithms, swaps and comparisons, header-only, in
# DTest's C face, so that it runs below C++17: the runner in this directory and
# the section units from the tests tree, built once at each level re_std has
# code for, C++98 to C++23, as re_std_algorithm_tests_cxx<level>. A header that
# only one level compiles is only tested by a program of that level. MSVC has no
# mode below C++14.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/re_std/cpp/algorithm")

file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/algorithm_tests_*.cpp")

set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 98 11)
endif()

foreach(_level IN LISTS _levels)
    set(_t re_std_algorithm_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/algorithm_tests_runner.cpp"
            ${_sections}
        LIBRARIES
            djinterp_c_test
        INCLUDES
            "${_tests_dir}")

    # the level asked, not the C++20 every target is given, which would raise
    # it; without extensions, as the framework's strict ISO mode is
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

# those of ranges, each a program of its own: against std's that take two
# iterators, from C++11, and against std's own ones, from C++20
foreach(_name IN ITEMS look write order std)
    set(_levels 14 17 20 23)
    if (NOT MSVC)
        list(INSERT _levels 0 11)
    endif()
    if (_name STREQUAL "std")
        set(_levels 20 23)
    endif()

    foreach(_level IN LISTS _levels)
        set(_t re_std_ranges_algorithm_${_name}_tests_cxx${_level})

        djinterp_add_test_executable(${_t}
            SOURCES
                "${_tests_dir}/ranges_algorithm_tests_${_name}.cpp"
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
endforeach()
