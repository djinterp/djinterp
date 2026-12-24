#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for modules/render, whose C++ side is render3d: header only, and
# its picture's arithmetic is what is tested.
#
# path:      /build/cmake/config/testing/djinterp/modules/render/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/render/cpp")
file(GLOB _sections CONFIGURE_DEPENDS "${_tests_dir}/render3d_tests_*.cpp")

djinterp_add_test_executable(render3d_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/render3d_tests_runner.cpp"
        ${_sections}
    INCLUDES
        "${_tests_dir}")
