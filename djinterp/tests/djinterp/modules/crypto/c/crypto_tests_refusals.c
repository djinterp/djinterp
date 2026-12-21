/*******************************************************************************
* djinterp [crypto]                                      crypto_tests_refusals.c
*
*   What Ed25519 verification must refuse, under every backend: an S at or
* above the group's order (the malleable copy of a good signature among
* them), encodings that are not canonical, public keys of small order, and
* a good signature with any one bit changed, or of the wrong length.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests_refusals.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <string.h>  // memcpy, memset
// djinterp
#include "./crypto_tests.h"  // the suite's tests


/*
D_TESTS_CRYPTO_GOOD_*
  RFC 8032's TEST 1: an empty message, its key and signature.
*/
static const char D_TESTS_CRYPTO_GOOD_PUBLIC[] =
    "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a";
static const char D_TESTS_CRYPTO_GOOD_SIGNATURE[] =
    "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e06522490155"
    "5fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b";

/*
D_TESTS_CRYPTO_L
  The group's order, little-endian.
*/
static const char D_TESTS_CRYPTO_L[] =
    "edd3f55c1a631258d69cf7a2def9de1400000000000000000000000000000010";

/*
D_TESTS_CRYPTO_SMALL_ORDER
  The canonical encodings of the eight points whose order divides 8.
*/
static const char* const D_TESTS_CRYPTO_SMALL_ORDER[8] =
{
    "0000000000000000000000000000000000000000000000000000000000000000",
    "0000000000000000000000000000000000000000000000000000000000000080",
    "0100000000000000000000000000000000000000000000000000000000000000",
    "26e8958fc2b227b045c3f489f2ef98f0d5dfac05d3c63339b13802886d53fc05",
    "26e8958fc2b227b045c3f489f2ef98f0d5dfac05d3c63339b13802886d53fc85",
    "c7176a703d4dd84fba3c0b760d10670f2a2053fa2c39ccc64ec7fd7792ac037a",
    "c7176a703d4dd84fba3c0b760d10670f2a2053fa2c39ccc64ec7fd7792ac03fa",
    "ecffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff7f"
};

/**
 * @brief Adds two 32-byte little-endian numbers, ignoring a final carry.
 *
 * @param[out] _out  the sum.
 * @param[in]  _a    a number.
 * @param[in]  _b    a number.
 */
static void
d_tests_crypto_add32(
    unsigned char*       _out,
    const unsigned char* _a,
    const unsigned char* _b
)
{
    unsigned carry = 0;
    size_t   i;

    for (i = 0; i < 32; ++i)
    {
        const unsigned sum = (unsigned)_a[i] + (unsigned)_b[i] + carry;

        _out[i] = (unsigned char)(sum & 0xFFu);
        carry   = sum >> 8;
    }

    return;
}

/*
d_tests_crypto_ed25519_malleability
  Tests the following:
  - the good signature with L added to its S (the malleable copy, which
    satisfies the equation) is refused, under every backend
  - an S equal to L, and an S of all ones, are refused, and
    d_crypto_ed25519_check_signature says why
*/
bool
d_tests_crypto_ed25519_malleability(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           key[32];
    unsigned char           good[64];
    unsigned char           l[32];
    unsigned char           bad[64];
    bool                    result = true;
    size_t                  c;

    d_test_suite_test(_suite, "ed25519_malleability");
    d_test_suite_describe(_suite, "an S of L or more, refused");

    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_PUBLIC, key, sizeof(key));
    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_SIGNATURE, good,
                               sizeof(good));
    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_L, l, sizeof(l));

    // S + L
    memcpy(bad, good, 32);
    d_tests_crypto_add32(bad + 32, good + 32, l);

    for (c = 0; c < count; ++c)
    {
        if (!d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519))
        {
            continue;
        }

        result = D_TEST_CHECK_MSG(_suite, "malleable_refused",
                                  d_crypto_verify(all[c],
                                                  D_CRYPTO_ALG_ED25519, key,
                                                  32, NULL, 0, bad, 64) ==
                                      D_CRYPTO_STATUS_BAD_SIGNATURE,
                                  "S + L is refused") && result;
    }

    result = D_TEST_CHECK_MSG(_suite, "malleable_direct",
                              d_crypto_ed25519_verify(key, NULL, 0, bad) ==
                                  D_CRYPTO_STATUS_BAD_SIGNATURE,
                              "ed25519.h refuses S + L") && result;

    // S = L
    memcpy(bad + 32, l, 32);
    result = D_TEST_CHECK_MSG(_suite, "s_equal_l",
                              d_crypto_ed25519_check_signature(bad) ==
                                  D_CRYPTO_STATUS_BAD_SIGNATURE,
                              "S = L is refused") && result;

    // S = 2^256 - 1
    memset(bad + 32, 0xFF, 32);
    result = D_TEST_CHECK_MSG(_suite, "s_all_ones",
                              d_crypto_ed25519_check_signature(bad) ==
                                  D_CRYPTO_STATUS_BAD_SIGNATURE,
                              "S of all ones is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "s_good",
                              d_crypto_ed25519_check_signature(good) ==
                                  D_CRYPTO_STATUS_OK,
                              "the good S passes") && result;

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_ed25519_noncanonical
  Tests the following:
  - a public key whose y is p, or p + 1, is refused (BAD_KEY)
  - the identity with its sign bit set (-0) is refused (BAD_KEY)
  - an R whose y is p is refused, under every backend
*/
bool
d_tests_crypto_ed25519_noncanonical(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           key[32];
    unsigned char           good_key[32];
    unsigned char           signature[64];
    bool                    result = true;
    size_t                  c;

    d_test_suite_test(_suite, "ed25519_noncanonical");
    d_test_suite_describe(_suite, "encodings that are not canonical");

    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_PUBLIC, good_key,
                               sizeof(good_key));
    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_SIGNATURE, signature,
                               sizeof(signature));

    // y = p
    memset(key, 0xFF, 32);
    key[0]  = 0xEDu;
    key[31] = 0x7Fu;
    result = D_TEST_CHECK_MSG(_suite, "key_y_p",
                              d_crypto_ed25519_check_public(key) ==
                                  D_CRYPTO_STATUS_BAD_KEY,
                              "y = p is refused") && result;

    // y = p + 1, which is 1 if reduced: the identity in disguise
    key[0] = 0xEEu;
    result = D_TEST_CHECK_MSG(_suite, "key_y_p1",
                              d_crypto_ed25519_check_public(key) ==
                                  D_CRYPTO_STATUS_BAD_KEY,
                              "y = p + 1 is refused") && result;

    // -0: x = 0 with the sign bit set
    memset(key, 0, 32);
    key[0]  = 0x01u;
    key[31] = 0x80u;
    result = D_TEST_CHECK_MSG(_suite, "key_minus_zero",
                              d_crypto_ed25519_check_public(key) ==
                                  D_CRYPTO_STATUS_BAD_KEY,
                              "-0 is refused") && result;

    // R with y = p, S kept
    memset(signature, 0xFF, 32);
    signature[0]  = 0xEDu;
    signature[31] = 0x7Fu;

    for (c = 0; c < count; ++c)
    {
        if (!d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519))
        {
            continue;
        }

        result = D_TEST_CHECK_MSG(_suite, "r_noncanonical",
                                  d_crypto_verify(all[c],
                                                  D_CRYPTO_ALG_ED25519,
                                                  good_key, 32, NULL, 0,
                                                  signature, 64) ==
                                      D_CRYPTO_STATUS_BAD_SIGNATURE,
                                  "an R with y = p is refused") && result;
    }

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_ed25519_small_order
  Tests the following:
  - each of the eight small-order points is refused as a public key by
    d_crypto_ed25519_check_public, by ed25519.h's verify, and by
    d_crypto_verify under every backend, whatever the signature
  - the good key passes the check
*/
bool
d_tests_crypto_ed25519_small_order(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           key[32];
    unsigned char           signature[64];
    bool                    result = true;
    size_t                  i;
    size_t                  c;

    d_test_suite_test(_suite, "ed25519_small_order");
    d_test_suite_describe(_suite, "keys of small order, refused everywhere");

    // a signature valid for any message under the identity: R = identity,
    // S = 0
    memset(signature, 0, 64);
    signature[0] = 0x01u;

    for (i = 0; i < 8; ++i)
    {
        (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_SMALL_ORDER[i], key,
                                   sizeof(key));

        result = D_TEST_CHECK_MSG(_suite, "small_order_check",
                                  d_crypto_ed25519_check_public(key) ==
                                      D_CRYPTO_STATUS_BAD_KEY,
                                  "the check refuses it") && result;
        result = D_TEST_CHECK_MSG(_suite, "small_order_direct",
                                  d_crypto_ed25519_verify(
                                      key, (const unsigned char*)"x", 1,
                                      signature) ==
                                      D_CRYPTO_STATUS_BAD_KEY,
                                  "ed25519.h refuses it") && result;

        for (c = 0; c < count; ++c)
        {
            if (!d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519))
            {
                continue;
            }

            result = D_TEST_CHECK_MSG(_suite, "small_order_backend",
                                      d_crypto_verify(all[c],
                                                      D_CRYPTO_ALG_ED25519,
                                                      key, 32, "x", 1,
                                                      signature, 64) ==
                                          D_CRYPTO_STATUS_BAD_KEY,
                                      "every backend refuses it") && result;
        }
    }

    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_PUBLIC, key, sizeof(key));
    result = D_TEST_CHECK_MSG(_suite, "good_key_passes",
                              d_crypto_ed25519_check_public(key) ==
                                  D_CRYPTO_STATUS_OK,
                              "the good key passes") && result;

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_ed25519_tampering
  Tests the following:
  - the good signature with any one of its 512 bits changed is refused by
    djinterp's own verify; every eighth bit under every other backend
  - the good key with any one of its 256 bits changed never verifies
  - a signature of 63 or 65 bytes is refused, and a key of 31 or 33 bytes
  - the good signature still verifies after all of it
*/
bool
d_tests_crypto_ed25519_tampering(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           key[33];
    unsigned char           signature[65];
    bool                    signature_ok = true;
    bool                    key_ok       = true;
    bool                    result       = true;
    size_t                  bit;
    size_t                  c;

    d_test_suite_test(_suite, "ed25519_tampering");
    d_test_suite_describe(_suite, "one bit changed, never verifies");

    memset(key, 0, sizeof(key));
    memset(signature, 0, sizeof(signature));
    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_PUBLIC, key, 32);
    (void)d_tests_crypto_unhex(D_TESTS_CRYPTO_GOOD_SIGNATURE, signature, 64);

    for (bit = 0; bit < 512; ++bit)
    {
        signature[bit / 8u] = (unsigned char)(signature[bit / 8u] ^
                                              (1u << (bit % 8u)));

        signature_ok = (d_crypto_ed25519_verify(key, NULL, 0, signature) !=
                        D_CRYPTO_STATUS_OK) && signature_ok;

        for (c = 1; ( (c < count) && ((bit % 8u) == 0) ); ++c)
        {
            if (d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519))
            {
                signature_ok = (d_crypto_verify(all[c], D_CRYPTO_ALG_ED25519,
                                                key, 32, NULL, 0, signature,
                                                64) != D_CRYPTO_STATUS_OK) &&
                               signature_ok;
            }
        }

        signature[bit / 8u] = (unsigned char)(signature[bit / 8u] ^
                                              (1u << (bit % 8u)));
    }

    for (bit = 0; bit < 256; ++bit)
    {
        key[bit / 8u] = (unsigned char)(key[bit / 8u] ^ (1u << (bit % 8u)));
        key_ok = (d_crypto_ed25519_verify(key, NULL, 0, signature) !=
                  D_CRYPTO_STATUS_OK) && key_ok;
        key[bit / 8u] = (unsigned char)(key[bit / 8u] ^ (1u << (bit % 8u)));
    }

    result = D_TEST_CHECK_MSG(_suite, "signature_bits", signature_ok,
                              "no changed signature bit verifies") && result;
    result = D_TEST_CHECK_MSG(_suite, "key_bits", key_ok,
                              "no changed key bit verifies") && result;
    result = D_TEST_CHECK_MSG(_suite, "short_signature",
                              d_crypto_verify(NULL, D_CRYPTO_ALG_ED25519, key,
                                              32, NULL, 0, signature, 63) ==
                                  D_CRYPTO_STATUS_BAD_SIGNATURE,
                              "63 bytes are refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "long_signature",
                              d_crypto_verify(NULL, D_CRYPTO_ALG_ED25519, key,
                                              32, NULL, 0, signature, 65) ==
                                  D_CRYPTO_STATUS_BAD_SIGNATURE,
                              "65 bytes are refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "short_key",
                              d_crypto_verify(NULL, D_CRYPTO_ALG_ED25519, key,
                                              31, NULL, 0, signature, 64) ==
                                  D_CRYPTO_STATUS_BAD_KEY,
                              "a 31-byte key is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "long_key",
                              d_crypto_verify(NULL, D_CRYPTO_ALG_ED25519, key,
                                              33, NULL, 0, signature, 64) ==
                                  D_CRYPTO_STATUS_BAD_KEY,
                              "a 33-byte key is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "still_good",
                              d_crypto_verify(NULL, D_CRYPTO_ALG_ED25519, key,
                                              32, NULL, 0, signature, 64) ==
                                  D_CRYPTO_STATUS_OK,
                              "the untouched signature still verifies") &&
             result;

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_refusals_all
  Section II's aggregation.
*/
bool
d_tests_crypto_refusals_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "refusals");

    result = true;

    result = d_tests_crypto_ed25519_malleability(_suite) && result;
    result = d_tests_crypto_ed25519_noncanonical(_suite) && result;
    result = d_tests_crypto_ed25519_small_order(_suite)  && result;
    result = d_tests_crypto_ed25519_tampering(_suite)    && result;

    return result;
}
