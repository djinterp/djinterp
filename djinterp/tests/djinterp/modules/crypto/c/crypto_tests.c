/*******************************************************************************
* djinterp [crypto]                                               crypto_tests.c
*
*   The suite's section: opens module crypto, then its five blocks in the
* order run.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "./crypto_tests.h"  // the suite's tests


/*
d_tests_crypto_run_all
  Opens the module and runs every block; returns whether every check held.
*/
bool
d_tests_crypto_run_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    (void)d_test_suite_module(_suite, "crypto");
    (void)d_test_suite_describe(_suite,
                                "hashes, MACs, key derivation and Ed25519 "
                                "under every backend the machine has");

    result = true;

    result = d_tests_crypto_vectors_all(_suite)  && result;
    result = d_tests_crypto_refusals_all(_suite) && result;
    result = d_tests_crypto_context_all(_suite)  && result;
    result = d_tests_crypto_util_all(_suite)     && result;
    result = d_tests_crypto_password_all(_suite) && result;

    return result;
}
