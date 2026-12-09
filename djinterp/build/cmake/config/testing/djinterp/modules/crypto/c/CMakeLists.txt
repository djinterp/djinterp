# =============================================================================
# djinterp [test] -
# build/cmake/config/testing/djinterp/modules/crypto/c/CMakeLists.txt
#
#   Test leaf for crypto (modules/crypto/c), in DTest's C face, a CTest test
# with its runner in this directory:
#     - c_crypto_tests: the standards' known answers under every backend the
#       machine has, Ed25519's refusals, contexts and a program's own
#       providers, the utilities, and the probe of the machine's tools. A
#       system tool that is missing is skipped, not failed.
#
# author(s): Samuel 'teer' Neal-Blim                            date: 2026.12.04
# =============================================================================

set(_tests_dir "${DJINTERP_TESTS_ROOT}/djinterp/modules/crypto/c")
set(_dtest     "${DJINTERP_SRC_ROOT}/djinterp/modules/test/c/test_suite.c")

file(GLOB _tests CONFIGURE_DEPENDS "${_tests_dir}/crypto_tests*.c")

djinterp_add_test_executable(c_crypto_tests
    SOURCES
        "${CMAKE_CURRENT_SOURCE_DIR}/crypto_tests_runner.c"
        ${_tests} "${_dtest}"
    INCLUDES  "${_tests_dir}"
    LIBRARIES djinterp_c_crypto)
