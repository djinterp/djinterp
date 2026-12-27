#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's <memory_resource>, header-only, in DTest's C face, at
# every level from C++98 on, as re_std_memory_resource_tests_cxx<level>. MSVC
# has no mode below C++14. The suite has threads from C++11 on.
#
# path:      /build/cmake/config/testing/re_std/cpp/memory_resource/
#                CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
#                                                            revised: 2026.12.26
#*******************************************************************************

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

set(_levels 14 17 20 23)
if (NOT MSVC)
    list(INSERT _levels 0 98 11)
endif()

foreach(_level IN LISTS _levels)
    set(_t re_std_memory_resource_tests_cxx${_level})

    djinterp_add_test_executable(${_t}
        SOURCES
            "${DJINTERP_TESTS_ROOT}/re_std/cpp/memory_resource/memory_resource_tests.cpp"
        LIBRARIES
            djinterp_c_test
            Threads::Threads)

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
