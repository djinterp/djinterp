# =============================================================================
# testing/djinterp/cpp/functional/parity/
#   LEAF. Builds functional_parity_tests, the differential test of the C and
# C++ faces: test_functional_parity.cpp, from the shared tests dir below, with
# the C kernel's sources its comparisons call. The test is its own main; it
# returns 0 when every comparison agrees.
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/cpp/functional")

djinterp_add_test_executable(functional_parity_tests
    SOURCES
        "${_tests_dir}/test_functional_parity.cpp"
        # the C kernel
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/monoid.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/producer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/reducer.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/semigroup.c"
        "${DJINTERP_SRC_ROOT}/djinterp/c/functional/transducer.c"
    INCLUDES
        "${DJINTERP_INC_ROOT}/djinterp/cpp/functional"
        "${_tests_dir}")
