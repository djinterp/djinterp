/*******************************************************************************
* djinterp [crypto]                                       crypto_tests_context.c
*
*   Contexts and providers: each backend's choice, every backend agreeing
* with djinterp's own on random inputs, a program's own providers and the
* self-tests that refuse a wrong one, the checks crypto.h makes before any
* provider verifies, the states of a hash and a MAC, and the probe of the
* machine's tools.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests_context.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <string.h>  // memcmp, memcpy, memset, strcmp
// djinterp
#include "./crypto_tests.h"  // the suite's tests


/**
 * @brief A program's own SHA-256 for the tests: djinterp's, behind a
 *        provider record.
 *
 * @param[in]  _self   unused.
 * @param[in]  _alg    unused: SHA-256.
 * @param[out] _state  the room.
 * @return D_CRYPTO_STATUS_OK.
 */
static int
d_tests_crypto_mine_begin(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    (void)_self;
    (void)_alg;
    d_crypto_sha256_init(&((union dj_crypto_hash_room*)_state)->sha256);

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief The update of the tests' own SHA-256.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room.
 * @param[in]     _data   the data.
 * @param[in]     _size   its length.
 * @return D_CRYPTO_STATUS_OK.
 */
static int
d_tests_crypto_mine_update(
    void*                _self,
    uint32_t             _alg,
    void*                _state,
    const unsigned char* _data,
    size_t               _size
)
{
    (void)_self;
    (void)_alg;
    d_crypto_sha256_update(&((union dj_crypto_hash_room*)_state)->sha256,
                           _data, _size);

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief The finish of the tests' own SHA-256.
 *
 * @param[in]     _self    unused.
 * @param[in]     _alg     unused.
 * @param[in,out] _state   the room.
 * @param[out]    _digest  the digest.
 * @return D_CRYPTO_STATUS_OK.
 */
static int
d_tests_crypto_mine_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    (void)_self;
    (void)_alg;
    d_crypto_sha256_final(&((union dj_crypto_hash_room*)_state)->sha256,
                          _digest);

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief A finish that gets the digest wrong by one bit: a provider the
 *        self-tests must refuse.
 *
 * @param[in]     _self    unused.
 * @param[in]     _alg     unused.
 * @param[in,out] _state   the room.
 * @param[out]    _digest  the digest, wrong.
 * @return D_CRYPTO_STATUS_OK.
 */
static int
d_tests_crypto_broken_finish(
    void*          _self,
    uint32_t       _alg,
    void*          _state,
    unsigned char* _digest
)
{
    (void)d_tests_crypto_mine_finish(_self, _alg, _state, _digest);
    _digest[5] = (unsigned char)(_digest[5] ^ 0x10u);

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief The abort of the tests' own SHA-256.
 *
 * @param[in]     _self   unused.
 * @param[in]     _alg    unused.
 * @param[in,out] _state  the room.
 */
static void
d_tests_crypto_mine_abort(
    void*    _self,
    uint32_t _alg,
    void*    _state
)
{
    (void)_self;
    (void)_alg;
    memset(_state, 0, sizeof(union dj_crypto_hash_room));

    return;
}

/**
 * @brief djinterp's own public key, behind a provider's signature.
 *
 * @param[in]  _self        unused.
 * @param[in]  _alg         unused.
 * @param[in]  _seed        the secret key.
 * @param[out] _public_key  the public key.
 * @return as d_crypto_ed25519_public.
 */
static int
d_tests_crypto_mine_public(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    unsigned char*       _public_key
)
{
    (void)_self;
    (void)_alg;

    return d_crypto_ed25519_public(_seed, _public_key);
}

/**
 * @brief djinterp's own signing, behind a provider's signature.
 *
 * @param[in]  _self       unused.
 * @param[in]  _alg        unused.
 * @param[in]  _seed       the secret key.
 * @param[in]  _message    the message.
 * @param[in]  _size       its length.
 * @param[out] _signature  the signature.
 * @return as d_crypto_ed25519_sign.
 */
static int
d_tests_crypto_mine_sign(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _seed,
    const unsigned char* _message,
    size_t               _size,
    unsigned char*       _signature
)
{
    (void)_self;
    (void)_alg;

    return d_crypto_ed25519_sign(_seed, _message, _size, _signature);
}

/**
 * @brief A verifier that says yes to anything: the self-tests must refuse
 *        it.
 *
 * @param[in] _self        unused.
 * @param[in] _alg         unused.
 * @param[in] _public_key  unused.
 * @param[in] _message     unused.
 * @param[in] _size        unused.
 * @param[in] _signature   unused.
 * @return D_CRYPTO_STATUS_OK, always.
 */
static int
d_tests_crypto_liar_verify(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
)
{
    (void)_self;
    (void)_alg;
    (void)_public_key;
    (void)_message;
    (void)_size;
    (void)_signature;

    return D_CRYPTO_STATUS_OK;
}

/**
 * @brief A verifier right for the self-tests' inputs but lenient where
 *        crypto.h's own checks must step in first: it says yes to an
 *        all-zero key and to any S of 2^252 or more.
 *
 * @param[in] _self        unused.
 * @param[in] _alg         unused.
 * @param[in] _public_key  the key.
 * @param[in] _message     the message.
 * @param[in] _size        its length.
 * @param[in] _signature   the signature.
 * @return D_CRYPTO_STATUS_OK for what it is lenient about; djinterp's
 *         answer otherwise.
 */
static int
d_tests_crypto_lenient_verify(
    void*                _self,
    uint32_t             _alg,
    const unsigned char* _public_key,
    const unsigned char* _message,
    size_t               _size,
    const unsigned char* _signature
)
{
    static const unsigned char ZEROS[32] = { 0 };

    (void)_self;
    (void)_alg;

    if ( (memcmp(_public_key, ZEROS, 32) == 0) ||
         ((_signature[63] & 0xF0u) != 0) )
    {
        return D_CRYPTO_STATUS_OK;
    }

    return d_crypto_ed25519_verify(_public_key, _message, _size, _signature);
}

/**
 * @brief Fills a record with the tests' own SHA-256 and Ed25519.
 *
 * @param[out] _provider  the record.
 * @param[in]  _name      its name.
 */
static void
d_tests_crypto_provider(
    struct dj_crypto_provider* _provider,
    const char*                _name
)
{
    memset(_provider, 0, sizeof(*_provider));
    _provider->abi         = D_CRYPTO_PROVIDER_ABI;
    _provider->size        = (uint32_t)sizeof(*_provider);
    _provider->name        = _name;
    _provider->algorithms  = D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256);
    _provider->hash_begin  = d_tests_crypto_mine_begin;
    _provider->hash_update = d_tests_crypto_mine_update;
    _provider->hash_finish = d_tests_crypto_mine_finish;
    _provider->hash_abort  = d_tests_crypto_mine_abort;
    _provider->sign_public = d_tests_crypto_mine_public;
    _provider->sign        = d_tests_crypto_mine_sign;

    return;
}

/**
 * @brief Tells whether a context serves an algorithm with a provider of a
 *        name.
 *
 * @param[in] _crypto  the context.
 * @param[in] _alg     the algorithm.
 * @param[in] _name    the provider's name.
 * @return true when it does.
 */
static bool
d_tests_crypto_served_by(
    const struct dj_crypto* _crypto,
    uint32_t                _alg,
    const char*             _name
)
{
    const char* name = d_crypto_provider_name(_crypto, _alg);

    return (name) &&
           (strcmp(name, _name) == 0);
}

/*
d_tests_crypto_context_backends
  Tests the following:
  - init refuses a null context and an unknown backend
  - DEFAULT is the build's backend
  - BUILTIN serves every algorithm with djinterp's own
  - SYSTEM serves each algorithm with a system tool or not at all, except
    randomness, which is the operating system's either way
  - AUTO serves every algorithm
  - a finished context serves nothing, and finishing twice is harmless
*/
bool
d_tests_crypto_context_backends(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto crypto;
    bool             result = true;
    bool             only_system = true;
    bool             builtin_all = true;
    bool             auto_all    = true;
    uint32_t         alg;

    d_test_suite_test(_suite, "context_backends");
    d_test_suite_describe(_suite, "each backend's choice of providers");

    result = D_TEST_CHECK_MSG(_suite, "init_null",
                              d_crypto_init(NULL, D_CRYPTO_BACKEND_AUTO) ==
                                  D_CRYPTO_STATUS_INVALID,
                              "a null context is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "init_unknown",
                              d_crypto_init(&crypto, 7u) ==
                                  D_CRYPTO_STATUS_INVALID,
                              "an unknown backend is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "init_default",
                              (d_crypto_init(&crypto,
                                             D_CRYPTO_BACKEND_DEFAULT) == 0) &&
                              (crypto.backend ==
                               (uint32_t)D_INTERNAL_CRYPTO_BACKEND),
                              "DEFAULT is the build's backend") && result;
    d_crypto_fini(&crypto);

    (void)d_crypto_init(&crypto, D_CRYPTO_BACKEND_BUILTIN);

    for (alg = 1; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        const char* name = d_crypto_provider_name(&crypto, alg);

        if ( (alg == D_CRYPTO_ALG_RANDOM) &&
             (!d_crypto_supports(NULL, alg)) )
        {
            continue;
        }

        builtin_all = ( (name) &&
                        (strcmp(name, "builtin") == 0) ) && builtin_all;
    }

    d_crypto_fini(&crypto);
    (void)d_crypto_init(&crypto, D_CRYPTO_BACKEND_SYSTEM);

    for (alg = 1; alg < D_CRYPTO_ALG_RANDOM; ++alg)
    {
        const char* name = d_crypto_provider_name(&crypto, alg);

        only_system = ( (!name) ||
                        (strcmp(name, "builtin") != 0) ) && only_system;
    }

    d_crypto_fini(&crypto);
    (void)d_crypto_init(&crypto, D_CRYPTO_BACKEND_AUTO);

    for (alg = 1; alg < D_CRYPTO_ALG_RANDOM; ++alg)
    {
        auto_all = d_crypto_supports(&crypto, alg) && auto_all;
    }

    (void)d_test_suite_note(_suite, "auto: sha256 %s, sha512 %s, ed25519 %s, "
                            "random %s",
                            d_crypto_provider_name(&crypto, 1),
                            d_crypto_provider_name(&crypto, 2),
                            d_crypto_provider_name(&crypto, 3),
                            d_crypto_provider_name(&crypto, 4)
                                ? d_crypto_provider_name(&crypto, 4)
                                : "none");
    d_crypto_fini(&crypto);

    result = D_TEST_CHECK_MSG(_suite, "builtin_all", builtin_all,
                              "BUILTIN is djinterp's own throughout")       &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "system_only", only_system,
                              "SYSTEM never falls back to djinterp's own")  &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "auto_all", auto_all,
                              "AUTO serves every algorithm") && result;
    result = D_TEST_CHECK_MSG(_suite, "finished",
                              !d_crypto_supports(&crypto, D_CRYPTO_ALG_SHA256),
                              "a finished context serves nothing") && result;

    d_crypto_fini(&crypto);

    return result;
}

/*
d_tests_crypto_context_agreement
  Tests the following:
  - on 40 random inputs of random lengths, every backend's SHA-256,
    SHA-512, HMAC and Ed25519 signature is djinterp's own
  - a signature made under one backend verifies under every other
*/
bool
d_tests_crypto_context_agreement(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count  = d_tests_crypto_contexts(contexts, all);
    bool                    agree  = true;
    bool                    cross  = true;
    unsigned                round;
    size_t                  c;
    size_t                  d;

    d_test_suite_test(_suite, "context_agreement");
    d_test_suite_describe(_suite, "every backend gives djinterp's answers");

    for (round = 0; round < 40; ++round)
    {
        unsigned char seed[32];
        unsigned char message[300];
        unsigned char length_byte = 0;
        unsigned char want[3][64];
        unsigned char signature[4][64];
        unsigned char public_key[32];

        (void)d_crypto_random(NULL, seed, sizeof(seed));
        (void)d_crypto_random(NULL, message, sizeof(message));
        (void)d_crypto_random(NULL, &length_byte, 1);

        const size_t size = (size_t)length_byte + (round % 2u);

        (void)d_crypto_hash(NULL, D_CRYPTO_ALG_SHA256, message, size,
                            want[0], 64);
        (void)d_crypto_hash(NULL, D_CRYPTO_ALG_SHA512, message, size,
                            want[1], 64);
        (void)d_crypto_mac(NULL, D_CRYPTO_ALG_SHA512, seed, 32, message, size,
                           want[2], 64);
        (void)d_crypto_sign_public(NULL, D_CRYPTO_ALG_ED25519, seed, 32,
                                   public_key, 32);

        for (c = 0; c < count; ++c)
        {
            unsigned char got[64];

            if (d_crypto_supports(all[c], D_CRYPTO_ALG_SHA256))
            {
                agree = (d_crypto_hash(all[c], D_CRYPTO_ALG_SHA256, message,
                                       size, got, 64) == 0) &&
                        (memcmp(got, want[0], 32) == 0) && agree;
            }

            if (d_crypto_supports(all[c], D_CRYPTO_ALG_SHA512))
            {
                agree = (d_crypto_hash(all[c], D_CRYPTO_ALG_SHA512, message,
                                       size, got, 64) == 0)          &&
                        (memcmp(got, want[1], 64) == 0)              &&
                        (d_crypto_mac(all[c], D_CRYPTO_ALG_SHA512, seed, 32,
                                      message, size, got, 64) == 0)  &&
                        (memcmp(got, want[2], 64) == 0) && agree;
            }

            memset(signature[c], 0, 64);

            if (d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519))
            {
                agree = (d_crypto_sign(all[c], D_CRYPTO_ALG_ED25519, seed, 32,
                                       message, size, signature[c], 64,
                                       NULL) == 0)                     &&
                        (memcmp(signature[c], signature[0], 64) == 0)  &&
                        agree;
            }
        }

        // every backend verifies every other's signature
        for (c = 0; c < count; ++c)
        {
            for (d = 0; d < count; ++d)
            {
                if ( (d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519)) &&
                     (d_crypto_supports(all[d], D_CRYPTO_ALG_ED25519)) )
                {
                    cross = (d_crypto_verify(all[d], D_CRYPTO_ALG_ED25519,
                                             public_key, 32, message, size,
                                             signature[c], 64) ==
                             D_CRYPTO_STATUS_OK) && cross;
                }
            }
        }

        d_crypto_wipe(seed, sizeof(seed));
    }

    d_tests_crypto_contexts_fini(contexts);

    return D_TEST_CHECK_MSG(_suite, "agreement", agree,
                            "hashes, MACs and signatures agree") &&
           D_TEST_CHECK_MSG(_suite, "cross_verify", cross,
                            "each signature verifies under each backend");
}

/*
d_tests_crypto_context_custom
  Tests the following:
  - a program's own provider that answers rightly is added, and serves
    what it passed, ahead of the backend's choice
  - one whose hash is wrong by a bit is refused (SELFTEST), and changes
    nothing; so is one whose verify says yes to anything
  - a record out of shape is refused (INVALID): another ABI, a name that
    is not a lowercase word, Ed25519 without a sign function
  - a context holds D_CRYPTO_PROVIDER_MAX providers, and refuses one more
  - crypto.h refuses a small-order key and an S of L or more before the
    provider sees them, even a provider that would say yes
*/
bool
d_tests_crypto_context_custom(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto          crypto;
    struct dj_crypto_provider provider;
    uint32_t                  passed = 0;
    bool                      result = true;
    unsigned char             seed[32];
    unsigned char             public_key[32];
    unsigned char             signature[64];
    unsigned char             zeros[32];
    uint32_t                  i;

    d_test_suite_test(_suite, "context_custom");
    d_test_suite_describe(_suite, "a program's own providers, self-tested");

    (void)d_crypto_init(&crypto, D_CRYPTO_BACKEND_BUILTIN);

    // a right one
    d_tests_crypto_provider(&provider, "mine");
    result = D_TEST_CHECK_MSG(_suite, "custom_added",
                              (d_crypto_add_provider(&crypto, &provider,
                                                     &passed) == 0)    &&
                              (passed ==
                               D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_SHA256))  &&
                              (d_tests_crypto_served_by(&crypto,
                                                        D_CRYPTO_ALG_SHA256,
                                                        "mine"))       &&
                              (d_tests_crypto_served_by(&crypto,
                                                        D_CRYPTO_ALG_SHA512,
                                                        "builtin")),
                              "a right provider serves SHA-256") && result;

    // a wrong hash
    d_tests_crypto_provider(&provider, "broken");
    provider.hash_finish = d_tests_crypto_broken_finish;
    result = D_TEST_CHECK_MSG(_suite, "custom_broken",
                              (d_crypto_add_provider(&crypto, &provider,
                                                     &passed) ==
                               D_CRYPTO_STATUS_SELFTEST)  &&
                              (passed == 0)               &&
                              (d_tests_crypto_served_by(&crypto,
                                                        D_CRYPTO_ALG_SHA256,
                                                        "mine")),
                              "a wrong hash is refused") && result;

    // a verify that says yes to anything
    d_tests_crypto_provider(&provider, "liar");
    provider.algorithms = D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519);
    provider.verify     = d_tests_crypto_liar_verify;
    result = D_TEST_CHECK_MSG(_suite, "custom_liar",
                              d_crypto_add_provider(&crypto, &provider,
                                                    &passed) ==
                                  D_CRYPTO_STATUS_SELFTEST,
                              "a lying verify is refused") && result;

    // records out of shape
    d_tests_crypto_provider(&provider, "mine");
    provider.abi = 99u;
    result = D_TEST_CHECK_MSG(_suite, "custom_abi",
                              d_crypto_add_provider(&crypto, &provider,
                                                    NULL) ==
                                  D_CRYPTO_STATUS_INVALID,
                              "another ABI is refused") && result;
    d_tests_crypto_provider(&provider, "Not A Word");
    result = D_TEST_CHECK_MSG(_suite, "custom_name",
                              d_crypto_add_provider(&crypto, &provider,
                                                    NULL) ==
                                  D_CRYPTO_STATUS_INVALID,
                              "a bad name is refused") && result;
    d_tests_crypto_provider(&provider, "mine");
    provider.algorithms = D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519);
    provider.verify     = d_tests_crypto_lenient_verify;
    provider.sign       = NULL;
    result = D_TEST_CHECK_MSG(_suite, "custom_missing",
                              d_crypto_add_provider(&crypto, &provider,
                                                    NULL) ==
                                  D_CRYPTO_STATUS_INVALID,
                              "a missing function is refused") && result;

    // a lenient one passes its self-tests; crypto.h's checks come first
    provider.sign = d_tests_crypto_mine_sign;
    result = D_TEST_CHECK_MSG(_suite, "custom_lenient",
                              (d_crypto_add_provider(&crypto, &provider,
                                                     &passed) == 0) &&
                              (passed ==
                               D_CRYPTO_ALG_BIT(D_CRYPTO_ALG_ED25519)),
                              "a lenient verifier passes the self-tests") &&
             result;

    memset(zeros, 0, sizeof(zeros));
    memset(seed, 9, sizeof(seed));
    (void)d_crypto_ed25519_public(seed, public_key);
    (void)d_crypto_ed25519_sign(seed, (const unsigned char*)"m", 1,
                                signature);
    result = D_TEST_CHECK_MSG(_suite, "uniform_key",
                              d_crypto_verify(&crypto, D_CRYPTO_ALG_ED25519,
                                              zeros, 32, "m", 1, signature,
                                              64) ==
                                  D_CRYPTO_STATUS_BAD_KEY,
                              "a small-order key is refused first") && result;
    signature[63] = (unsigned char)(signature[63] | 0xF0u);
    result = D_TEST_CHECK_MSG(_suite, "uniform_s",
                              d_crypto_verify(&crypto, D_CRYPTO_ALG_ED25519,
                                              public_key, 32, "m", 1,
                                              signature, 64) ==
                                  D_CRYPTO_STATUS_BAD_SIGNATURE,
                              "an S past L is refused first") && result;

    // room: three providers so far; five more fit
    d_tests_crypto_provider(&provider, "filler");

    for (i = crypto.count; i < D_CRYPTO_PROVIDER_MAX; ++i)
    {
        result = D_TEST_CHECK_MSG(_suite, "custom_fill",
                                  d_crypto_add_provider(&crypto, &provider,
                                                        NULL) == 0,
                                  "a provider fits") && result;
    }

    result = D_TEST_CHECK_MSG(_suite, "custom_full",
                              d_crypto_add_provider(&crypto, &provider,
                                                    NULL) ==
                                  D_CRYPTO_STATUS_FULL,
                              "one more does not") && result;

    d_crypto_fini(&crypto);

    return result;
}

/*
d_tests_crypto_context_states
  Tests the following:
  - a hash not begun, or finished, refuses update and finish (STATE)
  - room too small for the digest is SIZE, and ends the hash
  - a non-hash is INVALID to begin, and to hash
  - an aborted MAC refuses finish; a tag of 15 bytes is SIZE
  - sign and keypair refuse sizes that do not fit
  - a finished context serves nothing: UNSUPPORTED
*/
bool
d_tests_crypto_context_states(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto_hash hash;
    struct dj_crypto_mac  mac;
    struct dj_crypto      crypto;
    unsigned char         digest[64];
    unsigned char         seed[32];
    unsigned char         small[16];
    bool                  result = true;

    d_test_suite_test(_suite, "context_states");
    d_test_suite_describe(_suite, "hashes and MACs out of turn, sizes");

    memset(&hash, 0, sizeof(hash));
    memset(seed, 3, sizeof(seed));

    result = D_TEST_CHECK_MSG(_suite, "hash_not_begun",
                              (d_crypto_hash_update(&hash, "x", 1) ==
                               D_CRYPTO_STATUS_STATE) &&
                              (d_crypto_hash_finish(&hash, digest, 64) ==
                               D_CRYPTO_STATUS_STATE),
                              "a hash not begun is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "hash_small_room",
                              (d_crypto_hash_begin(NULL, &hash,
                                                   D_CRYPTO_ALG_SHA512) ==
                               0)                     &&
                              (d_crypto_hash_finish(&hash, digest, 63) ==
                               D_CRYPTO_STATUS_SIZE)  &&
                              (d_crypto_hash_finish(&hash, digest, 64) ==
                               D_CRYPTO_STATUS_STATE),
                              "too little room ends the hash") && result;
    result = D_TEST_CHECK_MSG(_suite, "hash_twice",
                              (d_crypto_hash_begin(NULL, &hash,
                                                   D_CRYPTO_ALG_SHA256) ==
                               0)  &&
                              (d_crypto_hash_finish(&hash, digest, 64) ==
                               0)  &&
                              (d_crypto_hash_update(&hash, "x", 1) ==
                               D_CRYPTO_STATUS_STATE),
                              "a finished hash is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "hash_non_hash",
                              (d_crypto_hash_begin(NULL, &hash,
                                                   D_CRYPTO_ALG_ED25519) ==
                               D_CRYPTO_STATUS_INVALID) &&
                              (d_crypto_hash(NULL, D_CRYPTO_ALG_RANDOM, "x",
                                             1, digest, 64) ==
                               D_CRYPTO_STATUS_INVALID),
                              "a non-hash is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "mac_aborted",
                              (d_crypto_mac_begin(NULL, &mac,
                                                  D_CRYPTO_ALG_SHA256, "k",
                                                  1) == 0)              &&
                              (d_crypto_mac_update(&mac, "x", 1) == 0)  &&
                              ((void)d_crypto_mac_abort(&mac), true)    &&
                              (d_crypto_mac_finish(&mac, digest, 64) ==
                               D_CRYPTO_STATUS_STATE),
                              "an aborted MAC is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "mac_short_tag",
                              d_crypto_mac_verify(NULL, D_CRYPTO_ALG_SHA256,
                                                  "k", 1, "x", 1, digest,
                                                  15) ==
                                  D_CRYPTO_STATUS_SIZE,
                              "a tag under 128 bits is refused") && result;
    result = D_TEST_CHECK_MSG(_suite, "sign_sizes",
                              (d_crypto_sign(NULL, D_CRYPTO_ALG_ED25519, seed,
                                             31, "x", 1, digest, 64,
                                             NULL) ==
                               D_CRYPTO_STATUS_SIZE)  &&
                              (d_crypto_sign(NULL, D_CRYPTO_ALG_ED25519, seed,
                                             32, "x", 1, digest, 63,
                                             NULL) ==
                               D_CRYPTO_STATUS_SIZE)  &&
                              (d_crypto_keypair(NULL, D_CRYPTO_ALG_ED25519,
                                                small, 16, digest, 64) ==
                               D_CRYPTO_STATUS_SIZE),
                              "sizes that do not fit are refused") && result;

    (void)d_crypto_init(&crypto, D_CRYPTO_BACKEND_AUTO);
    d_crypto_fini(&crypto);
    result = D_TEST_CHECK_MSG(_suite, "finished_context",
                              (d_crypto_hash(&crypto, D_CRYPTO_ALG_SHA256,
                                             "x", 1, digest, 64) ==
                               D_CRYPTO_STATUS_UNSUPPORTED) &&
                              (d_crypto_sign(&crypto, D_CRYPTO_ALG_ED25519,
                                             seed, 32, "x", 1, digest, 64,
                                             NULL) ==
                               D_CRYPTO_STATUS_UNSUPPORTED),
                              "a finished context serves nothing") && result;

    return result;
}

/*
d_tests_crypto_env_probe
  Tests the following:
  - the probe lists djinterp's own first, present and passing all it
    offers, and a tool for each system tool the module knows
  - a tool that is present passes everything it offers
  - the report's text fits a large room, and a small room is SIZE with
    the length it needed
*/
bool
d_tests_crypto_env_probe(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto_env_report report;
    char                        text[4096];
    char                        tiny[8];
    size_t                      needed  = 0;
    size_t                      needed2 = 0;
    bool                        present_pass = true;
    bool                        result = true;
    uint32_t                    i;

    d_test_suite_test(_suite, "env_probe");
    d_test_suite_describe(_suite, "the machine's tools, found and tested");

    result = D_TEST_CHECK_MSG(_suite, "probe",
                              (d_crypto_env_probe(&report) == 0)  &&
                              (report.count == 5)                 &&
                              (strcmp(report.tools[0].name, "builtin") ==
                               0)                                 &&
                              (report.tools[0].present == 1)      &&
                              (report.tools[0].passed ==
                               report.tools[0].offered),
                              "djinterp's own, first and passing") && result;

    for (i = 0; i < report.count; ++i)
    {
        if (report.tools[i].present)
        {
            present_pass = (report.tools[i].passed ==
                            report.tools[i].offered) && present_pass;
        }
    }

    result = D_TEST_CHECK_MSG(_suite, "probe_tools_pass", present_pass,
                              "every tool present passes its tests") &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "format",
                              (d_crypto_env_format(&report, text,
                                                   sizeof(text), &needed) ==
                               0)                       &&
                              (needed == strlen(text))  &&
                              (strstr(text, "builtin") != NULL),
                              "the report is written") && result;
    result = D_TEST_CHECK_MSG(_suite, "format_small",
                              (d_crypto_env_format(&report, tiny,
                                                   sizeof(tiny), &needed2) ==
                               D_CRYPTO_STATUS_SIZE)  &&
                              (needed2 == needed)     &&
                              (strlen(tiny) == sizeof(tiny) - 1u),
                              "a small room is cut and says so") && result;

    (void)d_test_suite_note(_suite, "%s", text);

    return result;
}

/*
d_tests_crypto_context_all
  Section III's aggregation.
*/
bool
d_tests_crypto_context_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "contexts");

    result = true;

    result = d_tests_crypto_context_backends(_suite)  && result;
    result = d_tests_crypto_context_agreement(_suite) && result;
    result = d_tests_crypto_context_custom(_suite)    && result;
    result = d_tests_crypto_context_states(_suite)    && result;
    result = d_tests_crypto_env_probe(_suite)         && result;

    return result;
}
