#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's optional, variant, expected, tuple and pair,
# header-only, in DTest's C face: their rules at each level, C++98 to C++23, as
# re_std_vocabulary_tests_cxx<level>, random scripts against std's at the levels
# that have them, as re_std_vocabulary_std_tests_cxx<level>, and what each says
# that it can do, against std's, as re_std_vocabulary_traits_tests_cxx<level>.
# MSVC has no mode below C++14.
#
# path:      /build/cmake/config/testing/re_std/cpp/vocabulary/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.25
#*******************************************************************************

set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 98 11)
endif()

set(_tests "")
foreach(_level IN LISTS _levels)
    list(APPEND _tests "vocabulary_tests|vocabulary_tests|${_level}")
endforeach()
list(APPEND _tests
    "vocabulary_std_tests|vocabulary_tests_std|17"
    "vocabulary_std_tests|vocabulary_tests_std|23"
    "vocabulary_traits_tests|vocabulary_tests_traits|17"
    "vocabulary_traits_tests|vocabulary_tests_traits|20"
    "vocabulary_traits_tests|vocabulary_tests_traits|23")

foreach(_test IN LISTS _tests)
    string(REPLACE "|" ";" _parts "${_test}")
    list(GET _parts 0 _name)
    list(GET _parts 1 _source)
    list(GET _parts 2 _level)
    set(_t re_std_${_name}_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/re_std/cpp/vocabulary/${_source}.cpp"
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

    if (_level EQUAL 98)
        target_compile_definitions(${_t} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:D_CFG_ENV_ISO_STRICT=1>)
    endif()
endforeach()
