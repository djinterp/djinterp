#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for cpp/util/color/color_rgba_u8.hpp: the runner in this directory
# and the suite in the tests tree, over the C functions the face asks, from
# djinterp_c_core, and DTest's C face, from djinterp_c_test.
#
#
# path:      /build/cmake/config/testing/djinterp/cpp/util/color/color_rgba_u8/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
#                                                            revised: 2026.12.25
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/util/color")

# at the face's floor and at C++20: the level asked, not the C++20 every target
# is given
foreach(_level 14 20)
    set(_target color_rgba_u8_tests_cxx${_level})

    djinterp_add_test_executable(${_target}
        SOURCES
            "${CMAKE_CURRENT_SOURCE_DIR}/color_rgba_u8_tests_runner.cpp"
            "${_tests_dir}/color_rgba_u8_tests.cpp"
        LIBRARIES
            djinterp_c_core
            djinterp_c_test
        INCLUDES
            "${_tests_dir}")

    set_target_properties(${_target} PROPERTIES
        CXX_STANDARD          ${_level}
        CXX_STANDARD_REQUIRED ON
        CXX_EXTENSIONS        OFF)
endforeach()
