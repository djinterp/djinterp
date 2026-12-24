# =============================================================================
# djinterp [test]  -  build/cmake/config/testing/djinterp/cpp/exceptions/CMakeLists.txt
#
#   Test leaf for the framework with exceptions on and off: one file, built
# twice, as cpp_exceptions_tests_on and _off. MSVC's own standard library asks
# for more than a flag, so there only the first is made.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.22
# =============================================================================

set(_settings on)
if (NOT MSVC)
    list(APPEND _settings off)
endif()

foreach(_setting IN LISTS _settings)
    set(_t cpp_exceptions_tests_${_setting})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/djinterp/cpp/exceptions_tests.cpp"
        LIBRARIES
            djinterp_c_test
            djinterp_c_test_sync)

    if (_setting STREQUAL "off")
        target_compile_options(${_t} PRIVATE
            $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>)
    endif()
endforeach()
