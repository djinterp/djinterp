#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the interpreter's module, interp/: the spine's suite,
# tests/djinterp/modules/interp/cpp/spine_tests.cpp, one source whose main
# hands its module to DTest's C face.
#   The spine is header-only, so the suite needs nothing past the inc/ root
# the helper adds, and links DTest's C face (djinterp_c_test) and
# djinterp_c_runtime, as the helper links them. It runs from C++11 (below it
# the spine is empty and the module has no blocks); the helper builds it at
# the tree's C++ level, with D_TESTING=1.
#   The interpreter's skeleton has a leaf of its own, skeleton/, which the
# tree's build takes in here: its suite runs on DTest's C face at each C++
# level from C++11.
#   Run them with
#     ctest -R "interp_spine_tests|interp_skeleton"
#
# path:      /build/cmake/config/testing/djinterp/modules/interp/cpp/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
#                                                            revised: 2026.12.07
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/interp/cpp")

djinterp_add_test_executable(interp_spine_tests
    SOURCES
        "${_tests_dir}/spine_tests.cpp")

# the skeleton: its own leaf, the core's C sources and its C++ levels
add_subdirectory(skeleton)
