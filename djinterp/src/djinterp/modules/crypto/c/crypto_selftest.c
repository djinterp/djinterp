/*******************************************************************************
* djinterp [crypto]                                            crypto_selftest.c
*
*   The known-answer tests a provider passes before a context uses it
* (crypto_internal.h, 1.3). They call the provider's own functions, not
* crypto.h's, so that nothing between them can mask a wrong answer.
*     - SHA-256 and SHA-512: FIPS 180-4's one-block and two-block examples,
*       each fed in two pieces, so that a provider's buffering is tested.
*     - Ed25519: RFC 8032's second test: the public key, the signature, its
*       verification, and the refusal of the signature with one bit changed
*       and of the message with one bit changed.
*     - random: two draws of 32 bytes that differ and are not all zero.
*       This catches a source that is broken, not one that is weak.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/crypto/c/crypto_selftest.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./crypto_internal.h"  // corresponding header
// std
#include <string.h>  // strlen, memset
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


// dj_internal_selftest_hash
//   type: one hash test: the message and its digest in hexadecimal.
struct dj_internal_selftest_hash
{
    uint32_t    alg;
    const char* message;
    const char* digest;
};

/*
D_INTERNAL_SELFTEST_HASHES
  FIPS 180-4's examples: "abc" and the two-block messages.
*/
static const struct dj_internal_selftest_hash D_INTERNAL_SELFTEST_HASHES[] =
{
    { D_CRYPTO_ALG_SHA256,
      "abc",
      "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad" },
    { D_CRYPTO_ALG_SHA256,
      "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1" },
    { D_CRYPTO_ALG_SHA512,
      "abc",
      "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
      "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f" },
    { D_CRYPTO_ALG_SHA512,
      "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
      "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu",
      "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018"
      "501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909" }
};

/*
D_INTERNAL_SELFTEST_ED25519_*
  RFC 8032, 7.1, TEST 2: a one-byte message, 0x72.
*/
static const char D_INTERNAL_SELFTEST_ED25519_SEED[] =
    "4ccd089b28ff96da9db6c346ec114e0f5b8a319f35aba624da8cf6ed4fb8a6fb";
static const char D_INTERNAL_SELFTEST_ED25519_PUBLIC[] =
    "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c";
static const char D_INTERNAL_SELFTEST_ED25519_SIGNATURE[] =
    "92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da"
    "085ac1e43e15996e458f3613d0f11d8c387b2eaeb4302aeeb00d291612bb0c00";

/**
 * @brief Runs one hash test.
 *
 * @param[in] _provider  the provider.
 * @param[in] _test      the test.
 * @return true when the provider's digest is the expected one.
 */
static bool
d_internal_selftest_hash_one(
    const struct dj_crypto_provider*        _provider,
    const struct dj_internal_selftest_hash* _test
)
{
    union dj_crypto_hash_room state;
    unsigned char             expected[D_CRYPTO_DIGEST_MAX];
    unsigned char             got[D_CRYPTO_DIGEST_MAX];
    const size_t              digest_size = d_crypto_digest_size(_test->alg);
    const size_t              length      = strlen(_test->message);
    const unsigned char*      message     =
        (const unsigned char*)_test->message;

    memset(&state, 0, sizeof(state));
    memset(got, 0, sizeof(got));

    if ( (d_crypto_hex_decode(_test->digest,
                              strlen(_test->digest),
                              expected,
                              digest_size) != D_CRYPTO_STATUS_OK) ||
         (_provider->hash_begin(_provider->self, _test->alg, &state) !=
          D_CRYPTO_STATUS_OK) )
    {
        return false;
    }

    // two pieces: the first byte, then the rest
    if ( (_provider->hash_update(_provider->self,
                                 _test->alg,
                                 &state,
                                 message,
                                 1) != D_CRYPTO_STATUS_OK) ||
         (_provider->hash_update(_provider->self,
                                 _test->alg,
                                 &state,
                                 message + 1,
                                 length - 1u) != D_CRYPTO_STATUS_OK) )
    {
        _provider->hash_abort(_provider->self, _test->alg, &state);

        return false;
    }

    if (_provider->hash_finish(_provider->self, _test->alg, &state, got) !=
        D_CRYPTO_STATUS_OK)
    {
        return false;
    }

    return d_crypto_equal(got, expected, digest_size) == 1;
}

/**
 * @brief Runs every test of one hash.
 *
 * @param[in] _provider  the provider.
 * @param[in] _alg       the hash.
 * @return true when it passes them all.
 */
static bool
d_internal_selftest_hash(
    const struct dj_crypto_provider* _provider,
    uint32_t                         _alg
)
{
    const size_t count = sizeof(D_INTERNAL_SELFTEST_HASHES) /
                         sizeof(D_INTERNAL_SELFTEST_HASHES[0]);
    size_t       i;

    for (i = 0; i < count; ++i)
    {
        if ( (D_INTERNAL_SELFTEST_HASHES[i].alg == _alg) &&
             (!d_internal_selftest_hash_one(_provider,
                                            &D_INTERNAL_SELFTEST_HASHES[i])) )
        {
            return false;
        }
    }

    return true;
}

/**
 * @brief Runs the Ed25519 tests.
 *
 * @param[in] _provider  the provider.
 * @return true when it passes them all.
 */
static bool
d_internal_selftest_ed25519(
    const struct dj_crypto_provider* _provider
)
{
    unsigned char seed[32];
    unsigned char public_expected[32];
    unsigned char signature_expected[64];
    unsigned char public_key[32];
    unsigned char signature[64];
    unsigned char message[1] = { 0x72u };
    bool          passed     = false;

    memset(public_key, 0, sizeof(public_key));
    memset(signature, 0, sizeof(signature));

    if ( (d_crypto_hex_decode(D_INTERNAL_SELFTEST_ED25519_SEED,
                              64,
                              seed,
                              32) == D_CRYPTO_STATUS_OK)             &&
         (d_crypto_hex_decode(D_INTERNAL_SELFTEST_ED25519_PUBLIC,
                              64,
                              public_expected,
                              32) == D_CRYPTO_STATUS_OK)             &&
         (d_crypto_hex_decode(D_INTERNAL_SELFTEST_ED25519_SIGNATURE,
                              128,
                              signature_expected,
                              64) == D_CRYPTO_STATUS_OK)             &&
         (_provider->sign_public(_provider->self,
                                 D_CRYPTO_ALG_ED25519,
                                 seed,
                                 public_key) == D_CRYPTO_STATUS_OK)  &&
         (d_crypto_equal(public_key, public_expected, 32))           &&
         (_provider->sign(_provider->self,
                          D_CRYPTO_ALG_ED25519,
                          seed,
                          message,
                          1,
                          signature) == D_CRYPTO_STATUS_OK)          &&
         (d_crypto_equal(signature, signature_expected, 64))         &&
         (_provider->verify(_provider->self,
                            D_CRYPTO_ALG_ED25519,
                            public_key,
                            message,
                            1,
                            signature) == D_CRYPTO_STATUS_OK) )
    {
        passed = true;
    }

    // a changed signature, and a changed message, must not verify
    if (passed)
    {
        signature[10] = (unsigned char)(signature[10] ^ 0x01u);
        passed = (_provider->verify(_provider->self,
                                    D_CRYPTO_ALG_ED25519,
                                    public_key,
                                    message,
                                    1,
                                    signature) != D_CRYPTO_STATUS_OK);
        signature[10] = (unsigned char)(signature[10] ^ 0x01u);
    }

    if (passed)
    {
        message[0] = (unsigned char)(message[0] ^ 0x80u);
        passed = (_provider->verify(_provider->self,
                                    D_CRYPTO_ALG_ED25519,
                                    public_key,
                                    message,
                                    1,
                                    signature) != D_CRYPTO_STATUS_OK);
    }

    d_crypto_wipe(seed, sizeof(seed));

    return passed;
}

/**
 * @brief Runs the random test.
 *
 * @param[in] _provider  the provider.
 * @return true when two draws differ and neither is all zero.
 */
static bool
d_internal_selftest_random(
    const struct dj_crypto_provider* _provider
)
{
    static const unsigned char ZEROS[32] = { 0 };
    unsigned char              first[32];
    unsigned char              second[32];
    bool                       passed;

    memset(first, 0, sizeof(first));
    memset(second, 0, sizeof(second));

    passed = ( (_provider->random(_provider->self, first, sizeof(first)) ==
                D_CRYPTO_STATUS_OK)                             &&
               (_provider->random(_provider->self, second, sizeof(second)) ==
                D_CRYPTO_STATUS_OK)                             &&
               (!d_crypto_equal(first, second, sizeof(first)))  &&
               (!d_crypto_equal(first, ZEROS, sizeof(first)))   &&
               (!d_crypto_equal(second, ZEROS, sizeof(second))) );

    d_crypto_wipe(first, sizeof(first));
    d_crypto_wipe(second, sizeof(second));

    return passed;
}

/*
d_crypto_internal_selftest
  Only the algorithms both asked for and offered are tested.
*/
uint32_t
d_crypto_internal_selftest(
    const struct dj_crypto_provider* _provider,
    uint32_t                         _algorithms
)
{
    if (!_provider)
    {
        return 0;
    }

    const uint32_t asked  = _algorithms & _provider->algorithms;
    uint32_t       passed = 0;

    if ( ((asked & D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256)) != 0) &&
         (d_internal_selftest_hash(_provider, D_CRYPTO_ALG_SHA256)) )
    {
        passed |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256);
    }

    if ( ((asked & D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512)) != 0) &&
         (d_internal_selftest_hash(_provider, D_CRYPTO_ALG_SHA512)) )
    {
        passed |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA512);
    }

    if ( ((asked & D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519)) != 0) &&
         (d_internal_selftest_ed25519(_provider)) )
    {
        passed |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519);
    }

    if ( ((asked & D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM)) != 0) &&
         (d_internal_selftest_random(_provider)) )
    {
        passed |= D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_RANDOM);
    }

    return passed;
}
