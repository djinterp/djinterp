/*******************************************************************************
* djinterp [crypto]                                               crypto_tests.h
*
*   The suite of modules/crypto, on DTest's C face: known answers from the
* standards (FIPS 180-4, RFC 4231, RFC 5869, RFC 8032) under every backend
* the machine has; Ed25519's refusals (malleable, non-canonical and
* small-order inputs); contexts, providers and the self-tests that guard
* them; the utilities; the probe of the machine's tools; and keys from
* passwords (RFC 7914's PBKDF2 and scrypt answers, and their limits).
*   A backend the machine lacks (no OpenSSL, no libsodium) is skipped, not
* failed: the suite tests what is there.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_CRYPTO_TESTS_H
#define DJINTERP_TESTS_CRYPTO_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/c/djinterp.h"                    // framework root
#include "../../../../../inc/djinterp/modules/crypto/c/crypto.h"       // under test
#include "../../../../../inc/djinterp/modules/crypto/c/crypto_env.h"   // under test
#include "../../../../../inc/djinterp/modules/crypto/c/ed25519.h"      // under test
#include "../../../../../inc/djinterp/modules/crypto/c/sha2.h"         // under test
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"     // DTest's C face


/******************************************************************************
 * I. KNOWN ANSWERS
 *****************************************************************************/

bool d_tests_crypto_sha2_vectors(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_sha2_streaming(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_hmac_vectors(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_hkdf_vectors(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_ed25519_vectors(
    struct dj_test_suite* _suite
);

// I.   aggregation function
bool d_tests_crypto_vectors_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * II. ED25519'S REFUSALS
 *****************************************************************************/

bool d_tests_crypto_ed25519_malleability(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_ed25519_noncanonical(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_ed25519_small_order(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_ed25519_tampering(
    struct dj_test_suite* _suite
);

// II.  aggregation function
bool d_tests_crypto_refusals_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * III. CONTEXTS AND PROVIDERS
 *****************************************************************************/

bool d_tests_crypto_context_backends(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_context_agreement(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_context_custom(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_context_states(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_env_probe(
    struct dj_test_suite* _suite
);

// III. aggregation function
bool d_tests_crypto_context_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * IV. UTILITIES
 *****************************************************************************/

bool d_tests_crypto_util_equal_wipe(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_util_hex(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_util_random(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_util_names(
    struct dj_test_suite* _suite
);

// IV.  aggregation function
bool d_tests_crypto_util_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * V. KEYS FROM PASSWORDS
 *****************************************************************************/

bool d_tests_crypto_pbkdf2_vectors(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_scrypt_vectors(
    struct dj_test_suite* _suite
);

bool d_tests_crypto_password_limits(
    struct dj_test_suite* _suite
);

// V.   aggregation function
bool d_tests_crypto_password_all(
    struct dj_test_suite* _suite
);

/******************************************************************************
 * FIXTURES
 *****************************************************************************/

/**
 * @brief Makes the contexts every backend test runs under: the null
 *        context (djinterp's own), BUILTIN, SYSTEM and AUTO.
 *
 * @param[out] _contexts  room for three contexts, made here.
 * @param[out] _all       room for four pointers: NULL, then the three.
 * @return the number of pointers, 4.
 */
size_t d_tests_crypto_contexts(
    struct dj_crypto*        _contexts,
    const struct dj_crypto** _all
);

/**
 * @brief Finishes the contexts d_tests_crypto_contexts made.
 *
 * @param[in,out] _contexts  the three contexts.
 */
void d_tests_crypto_contexts_fini(
    struct dj_crypto* _contexts
);

/**
 * @brief Decodes hexadecimal into a buffer, for a test's vectors.
 *
 * @param[in]  _hex   the text.
 * @param[out] _out   the room.
 * @param[in]  _room  its size.
 * @return the bytes decoded; 0 for empty text, or text that does not fit.
 */
size_t d_tests_crypto_unhex(
    const char*    _hex,
    unsigned char* _out,
    size_t         _room
);

/**
 * @brief Names a context for a test's messages.
 *
 * @param[in] _crypto  the context, or NULL.
 * @return "null", "builtin", "system" or "auto".
 */
const char* d_tests_crypto_context_name(
    const struct dj_crypto* _crypto
);

/******************************************************************************
 * MODULE-LEVEL AGGREGATION
 *****************************************************************************/

bool d_tests_crypto_run_all(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_CRYPTO_TESTS_H
