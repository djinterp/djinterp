#*******************************************************************************
# djinterp [test]                                                 CMakeLists.txt
#
# Test leaf for the tests of cpp/functional that are a program each: the
# faces' laws, and C++'s quantifiers against C's, value for value. The C and
# C++ parity test of the algebra and the folds is not built here: it has not
# compiled since the old names went, and comes mended, with a leaf of its own,
# after v0.9.0.
#
# path:      /build/cmake/config/testing/djinterp/cpp/functional/programs/CMakeLists.txt
# link(s):   TBA
# author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
#                                                            revised: 2026.12.23
#*******************************************************************************

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/functional")

djinterp_add_test_programs(cpp_functional
    SOURCES
        "${_tests_dir}/test_face_laws.cpp"
        "${_tests_dir}/test_functional_parity_quantifiers.cpp"
    LIBRARIES
        djinterp_c_core)
