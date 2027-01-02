#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the tests of cpp/functional that are a program each: the
# faces' laws. The C and C++ parity test of the algebra and the folds, which
# now holds the quantifiers' checks too, is built by its own leaf,
# functional/parity.
#
# path:      /build/cmake/config/testing/djinterp/cpp/functional/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.27
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/functional")

djinterp_add_test_programs(cpp_functional
    SOURCES
        "${_tests_dir}/test_face_laws.cpp"
    LIBRARIES
        djinterp_c_core)
