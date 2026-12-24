#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Aggregate for the math module's tests: its C harnesses (c/) and its C++
# faces' (cpp/), each a program. scripts/ci/check_math_tests.sh builds the same
# files at each level and width; here they are part of every build and of
# ctest.
#
# path:      /build/cmake/config/testing/djinterp/modules/math/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.22
#*******************************************************************************

djinterp_add_test_subtree(all_djinterp_modules_math)
