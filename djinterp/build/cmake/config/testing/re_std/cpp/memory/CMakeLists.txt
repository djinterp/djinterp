#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for re_std's smart pointers, header-only, in DTest's C face, against
# std's, as re_std_memory_tests_cxx<level>; for unique_ptr and for shared_ptr by
# themselves, from C++11 on, as re_std_unique_ptr_tests_cxx<level> and
# re_std_shared_ptr_tests_cxx<level>, the latter with threads; for what they can
# be made of, by std's answers, as re_std_smart_pointer_std_tests_cxx<level>; and
# for ranges' algorithms of raw memory, as re_std_ranges_memory_tests_cxx<level>.
#
# path:      /build/cmake/config/testing/re_std/cpp/memory/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.27
#*******************************************************************************

set(THREADS_PREFER_PTHREAD_FLAG ON)
find_package(Threads REQUIRED)

foreach(_name IN ITEMS memory
                       smart_pointer_std
                       unique_ptr
                       shared_ptr
                       ranges_memory)
    # against std from C++20 on, and by themselves from re_std's own floor
    set(_levels 20 23)
    if (NOT (_name STREQUAL "memory" OR _name STREQUAL "smart_pointer_std"))
        list(INSERT _levels 0 14 17)
        if (NOT MSVC)
            list(INSERT _levels 0 11)
        endif()
    endif()

    foreach(_level IN LISTS _levels)
        set(_t re_std_${_name}_tests_cxx${_level})

        djinterp_add_test_executable(${_t}
            SOURCES
                "${DJINTERP_TESTS_ROOT}/re_std/cpp/memory/${_name}_tests.cpp"
            LIBRARIES
                djinterp_c_test
                Threads::Threads)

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
