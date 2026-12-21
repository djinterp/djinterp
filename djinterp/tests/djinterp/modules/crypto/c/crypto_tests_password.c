/*******************************************************************************
* djinterp [crypto]                                      crypto_tests_password.c
*
*   Keys from passwords: PBKDF2's and scrypt's known answers from RFC 7914,
* and others from OpenSSL (through Python's hashlib) for SHA-512, long
* passwords and odd lengths, under every backend the machine has; and the
* limits both keep, each refused before any output is written or any memory
* taken.
*   RFC 7914's fourth scrypt answer (N = 2^20, 1 GiB) is left out: it takes
* seconds even optimized. N = 2^14 exercises the same code.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests_password.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <string.h>  // memcmp, memset, strlen
// djinterp
#include "./crypto_tests.h"  // the suite's tests


// dj_tests_crypto_pbkdf2_case
//   type: a PBKDF2 known answer.
struct dj_tests_crypto_pbkdf2_case
{
    const char* what;        // the check's name
    uint32_t    alg;         // the hash
    const char* password;    // as text, or NULL for LONG_PASSWORD
    const char* salt;        // as text
    uint32_t    iterations;  // c
    const char* key;         // the answer, in hex
    int         everywhere;  // 0: the null context only (it is slow)
};

// dj_tests_crypto_scrypt_case
//   type: an scrypt known answer.
struct dj_tests_crypto_scrypt_case
{
    const char* what;        // the check's name
    const char* password;    // as text, or NULL for LONG_PASSWORD
    const char* salt;        // as text
    uint32_t    log2_n;      // log2 of N
    uint32_t    r;           // r
    uint32_t    p;           // p
    const char* key;         // the answer, in hex
    int         everywhere;  // 0: the null context only (it is slow)
};

/**
 * @brief The long password some answers use: the bytes 0 to 199, longer
 *        than either hash's block.
 *
 * @param[out] _out  200 bytes.
 */
static void
d_tests_crypto_long_password(
    unsigned char _out[200]
)
{
    size_t i;

    for (i = 0; i < 200; ++i)
    {
        _out[i] = (unsigned char)i;
    }

    return;
}

/*
d_tests_crypto_pbkdf2_vectors
  Tests the following, under every backend with the hash:
  - RFC 7914, 11: PBKDF2-HMAC-SHA-256 ("passwd", "salt", 1) and ("Password",
    "NaCl", 80000), 64 bytes each; the second under the null context only
  - SHA-512, 1 iteration and 1000; 80 bytes, more than one block of output
  - a 200-byte password, longer than a block, which HMAC hashes first
  - an empty password; an empty salt
  - a shorter output is the longer one cut
*/
bool
d_tests_crypto_pbkdf2_vectors(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_crypto_pbkdf2_case CASES[] =
    {
        { "rfc7914_1", D_CRYPTO_ALG_SHA256, "passwd", "salt", 1u,
          "55ac046e56e3089fec1691c22544b605f94185216dde0465e68b9d57c20dacbc"
          "49ca9cccf179b645991664b39d77ef317c71b845b1e30bd509112041d3a19783",
          1 },
        { "rfc7914_2", D_CRYPTO_ALG_SHA256, "Password", "NaCl", 80000u,
          "4ddcd8f60b98be21830cee5ef22701f9641a4418d04c0414aeff08876b34ab56"
          "a1d425a1225833549adb841b51c9b3176a272bdebba1d078478f62b397f33c8d",
          0 },
        { "sha512_1", D_CRYPTO_ALG_SHA512, "password", "salt", 1u,
          "867f70cf1ade02cff3752599a3a53dc4af34c7a669815ae5d513554e1c8cf252"
          "c02d470a285a0501bad999bfe943c08f050235d7d68b1da55e63f73b60a57fce",
          1 },
        { "sha512_1000", D_CRYPTO_ALG_SHA512, "password", "salt", 1000u,
          "afe6c5530785b6cc6b1c6453384731bd5ee432ee549fd42fb6695779ad8a1c5b"
          "f59de69c48f774efc4007d5298f9033c0241d5ab69305e7b64eceeb8d834cfec"
          "6afdec3c1c23982a121f2d4be0088893",
          1 },
        { "long_password", D_CRYPTO_ALG_SHA256, NULL, "NaCl", 3u,
          "492657e67f5034845452c300013ce60821b8f19fb4153b3c6aa2f92436cd2792"
          "9157805d4fe8a22d",
          1 },
        { "empty_password", D_CRYPTO_ALG_SHA256, "", "salt", 1u,
          "f135c27993baf98773c5cdb40a5706ce6a345cde61b000a67858650cd6a324d7",
          1 },
        { "empty_salt", D_CRYPTO_ALG_SHA256, "password", "", 2u,
          "8bc2f9167a81cdcfad1235cd9047f1136271c1f978fcfcb35e22dbeafa4634f6",
          1 }
    };
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           long_password[200];
    bool                    result = true;
    size_t                  i;
    size_t                  c;

    d_test_suite_test(_suite, "pbkdf2_vectors");
    d_test_suite_describe(_suite, "PBKDF2: RFC 7914 and OpenSSL's answers");

    d_tests_crypto_long_password(long_password);

    for (i = 0; i < sizeof(CASES) / sizeof(CASES[0]); ++i)
    {
        unsigned char want[128];
        const size_t  size  = d_tests_crypto_unhex(CASES[i].key, want,
                                                   sizeof(want));
        bool          right = true;

        for (c = 0; c < count; ++c)
        {
            unsigned char got[128];
            const void*   password = CASES[i].password
                                         ? (const void*)CASES[i].password
                                         : (const void*)long_password;
            const size_t  password_size = CASES[i].password
                                              ? strlen(CASES[i].password)
                                              : sizeof(long_password);

            if ( (!d_crypto_supports(all[c], CASES[i].alg)) ||
                 ( (!CASES[i].everywhere) &&
                   (all[c] != NULL) ) )
            {
                continue;
            }

            memset(got, 0xAA, sizeof(got));

            if ( (d_crypto_pbkdf2(all[c], CASES[i].alg, password,
                                  password_size, CASES[i].salt,
                                  strlen(CASES[i].salt),
                                  CASES[i].iterations, got, size) !=
                  D_CRYPTO_STATUS_OK)            ||
                 (memcmp(got, want, size) != 0)  ||
                 (got[size] != 0xAA) )
            {
                (void)d_test_suite_note(_suite, "%s under %s", CASES[i].what,
                                        d_tests_crypto_context_name(all[c]));
                right = false;
            }
        }

        result = D_TEST_CHECK_MSG(_suite, CASES[i].what, right,
                                  "the known answer, and no byte past it") &&
                 result;
    }

    // a shorter output is the longer one cut
    {
        unsigned char want[64];
        unsigned char got[10];

        (void)d_tests_crypto_unhex(CASES[2].key, want, sizeof(want));
        result = D_TEST_CHECK_MSG(_suite, "prefix",
                                  (d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_SHA512,
                                                   "password", 8, "salt", 4,
                                                   1u, got, sizeof(got)) ==
                                   D_CRYPTO_STATUS_OK) &&
                                  (memcmp(got, want, sizeof(got)) == 0),
                                  "a shorter key is the longer one cut") &&
                 result;
    }

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_scrypt_vectors
  Tests the following:
  - RFC 7914, 12: ("", "", N = 16, r = 1, p = 1) under every backend with
    SHA-256, given as NULL pointers of size 0 too; ("password", "NaCl",
    N = 1024, r = 8, p = 16) and ("pleaseletmein", "SodiumChloride",
    N = 16384, r = 8, p = 1) under the null context
  - a 200-byte password with N = 64, r = 2, p = 3 and a 37-byte key, under
    every backend with SHA-256
  - the same call twice gives the same key; another salt, another key
*/
bool
d_tests_crypto_scrypt_vectors(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_crypto_scrypt_case CASES[] =
    {
        { "rfc7914_1", "", "", 4u, 1u, 1u,
          "77d6576238657b203b19ca42c18a0497f16b4844e3074ae8dfdffa3fede21442"
          "fcd0069ded0948f8326a753a0fc81f17e8d3e0fb2e0d3628cf35e20c38d18906",
          1 },
        { "rfc7914_2", "password", "NaCl", 10u, 8u, 16u,
          "fdbabe1c9d3472007856e7190d01e9fe7c6ad7cbc8237830e77376634b373162"
          "2eaf30d92e22a3886ff109279d9830dac727afb94a83ee6d8360cbdfa2cc0640",
          0 },
        { "rfc7914_3", "pleaseletmein", "SodiumChloride", 14u, 8u, 1u,
          "7023bdcb3afd7348461c06cd81fd38ebfda8fbba904f8e3ea9b543f6545da1f2"
          "d5432955613f0fcf62d49705242a9af9e61e85dc0d651e40dfcf017b45575887",
          0 },
        { "long_password", NULL, "pepper", 6u, 2u, 3u,
          "3a2fb47de7f2b337c90623a043408c1318d1c193b0773aed819065ae8623f363"
          "bc819b7ddb",
          1 }
    };
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           long_password[200];
    unsigned char           a[64];
    unsigned char           b[64];
    unsigned char           want[64];
    bool                    result = true;
    size_t                  i;
    size_t                  c;

    d_test_suite_test(_suite, "scrypt_vectors");
    d_test_suite_describe(_suite, "scrypt: RFC 7914 and OpenSSL's answers");

    d_tests_crypto_long_password(long_password);

    for (i = 0; i < sizeof(CASES) / sizeof(CASES[0]); ++i)
    {
        const size_t size  = d_tests_crypto_unhex(CASES[i].key, want,
                                                  sizeof(want));
        bool         right = true;

        for (c = 0; c < count; ++c)
        {
            unsigned char got[65];
            const void*   password = CASES[i].password
                                         ? (const void*)CASES[i].password
                                         : (const void*)long_password;
            const size_t  password_size = CASES[i].password
                                              ? strlen(CASES[i].password)
                                              : sizeof(long_password);

            if ( (!d_crypto_supports(all[c], D_CRYPTO_ALG_SHA256)) ||
                 ( (!CASES[i].everywhere) &&
                   (all[c] != NULL) ) )
            {
                continue;
            }

            memset(got, 0xAA, sizeof(got));

            if ( (d_crypto_scrypt(all[c], password, password_size,
                                  CASES[i].salt, strlen(CASES[i].salt),
                                  CASES[i].log2_n, CASES[i].r, CASES[i].p,
                                  got, size) != D_CRYPTO_STATUS_OK)  ||
                 (memcmp(got, want, size) != 0)                      ||
                 (got[size] != 0xAA) )
            {
                (void)d_test_suite_note(_suite, "%s under %s", CASES[i].what,
                                        d_tests_crypto_context_name(all[c]));
                right = false;
            }
        }

        result = D_TEST_CHECK_MSG(_suite, CASES[i].what, right,
                                  "the known answer, and no byte past it") &&
                 result;
    }

    // NULL pointers of size 0 are the empty password and salt
    (void)d_tests_crypto_unhex(CASES[0].key, want, sizeof(want));
    result = D_TEST_CHECK_MSG(_suite, "null_empty",
                              (d_crypto_scrypt(NULL, NULL, 0, NULL, 0, 4u, 1u,
                                               1u, a, sizeof(a)) ==
                               D_CRYPTO_STATUS_OK) &&
                              (memcmp(a, want, sizeof(a)) == 0),
                              "NULL of size 0 is empty") && result;

    // the same call twice; another salt
    result = D_TEST_CHECK_MSG(_suite, "deterministic",
                              (d_crypto_scrypt(NULL, "pw", 2, "s1", 2, 8u,
                                               8u, 1u, a, sizeof(a)) ==
                               D_CRYPTO_STATUS_OK)            &&
                              (d_crypto_scrypt(NULL, "pw", 2, "s1", 2, 8u,
                                               8u, 1u, b, sizeof(b)) ==
                               D_CRYPTO_STATUS_OK)            &&
                              (memcmp(a, b, sizeof(a)) == 0)  &&
                              (d_crypto_scrypt(NULL, "pw", 2, "s2", 2, 8u,
                                               8u, 1u, b, sizeof(b)) ==
                               D_CRYPTO_STATUS_OK)            &&
                              (memcmp(a, b, sizeof(a)) != 0),
                              "the same inputs, the same key; another salt, "
                              "another") && result;

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_password_limits
  Tests the following, each refusal leaving the output untouched:
  - PBKDF2: a non-hash, no output, no iterations, a NULL password or salt
    with a size: INVALID; a key of 0 bytes: SIZE
  - scrypt: N of 1 or 2^64, r or p of 0, N not below 2^(16 r), r p of 2^30:
    INVALID; a key of 0 bytes, a table past D_CFG_CRYPTO_SCRYPT_MEMORY_MAX,
    p blocks past it: SIZE, before any memory is taken
  - scrypt's largest table within the cap for r = 1 is accepted by the
    checks (refused only by the memory a machine has, if at all): not
    tried here, since it can be a gibibyte
*/
bool
d_tests_crypto_password_limits(
    struct dj_test_suite* _suite
)
{
    unsigned char  out[32];
    unsigned char  untouched[32];
    bool           kept   = true;
    bool           result = true;
    uint32_t       past   = 0;
    const uint64_t cap    = (uint64_t)D_INTERNAL_CRYPTO_SCRYPT_MEMORY_MAX *
                            1048576u;

    d_test_suite_test(_suite, "password_limits");
    d_test_suite_describe(_suite, "every limit, refused before any work");

    memset(untouched, 0xAA, sizeof(untouched));
    memset(out, 0xAA, sizeof(out));

    // the smallest log2 N whose table, at r = 8, is past the cap
    while ((uint64_t)1024u << past <= cap)
    {
        ++past;
    }

    result = D_TEST_CHECK_MSG(_suite, "pbkdf2_invalid",
                              (d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_ED25519,
                                               "p", 1, "s", 1, 1u, out,
                                               sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_SHA256,
                                               "p", 1, "s", 1, 1u, NULL,
                                               sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_SHA256,
                                               "p", 1, "s", 1, 0u, out,
                                               sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_SHA256,
                                               NULL, 1, "s", 1, 1u, out,
                                               sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_SHA256,
                                               "p", 1, NULL, 1, 1u, out,
                                               sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID),
                              "arguments out of range are INVALID") &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "pbkdf2_size",
                              d_crypto_pbkdf2(NULL, D_CRYPTO_ALG_SHA256, "p",
                                              1, "s", 1, 1u, out, 0) ==
                                  D_CRYPTO_STATUS_SIZE,
                              "a key of 0 bytes is SIZE") && result;

    kept = (memcmp(out, untouched, sizeof(out)) == 0) && kept;

    result = D_TEST_CHECK_MSG(_suite, "scrypt_invalid",
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 0u, 8u,
                                               1u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 64u, 8u,
                                               1u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 4u, 0u,
                                               1u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 4u, 8u,
                                               0u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 16u, 1u,
                                               1u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 4u,
                                               32768u, 32768u, out,
                                               sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, NULL, 1, "s", 1, 4u, 8u,
                                               1u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 4u, 8u,
                                               1u, NULL, sizeof(out)) ==
                               D_CRYPTO_STATUS_INVALID),
                              "parameters RFC 7914 does not allow are "
                              "INVALID") && result;
    result = D_TEST_CHECK_MSG(_suite, "scrypt_size",
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 4u, 8u,
                                               1u, out, 0) ==
                               D_CRYPTO_STATUS_SIZE)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, past,
                                               8u, 1u, out, sizeof(out)) ==
                               D_CRYPTO_STATUS_SIZE)  &&
                              (d_crypto_scrypt(NULL, "p", 1, "s", 1, 4u, 8u,
                                               (uint32_t)(cap / 1024u) + 1u,
                                               out, sizeof(out)) ==
                               D_CRYPTO_STATUS_SIZE),
                              "a key of 0 bytes, or memory past the cap, is "
                              "SIZE") && result;

    kept = (memcmp(out, untouched, sizeof(out)) == 0) && kept;

    (void)d_test_suite_note(_suite, "cap: %lu MiB; log2 N %u at r = 8 is "
                            "past it", (unsigned long)
                            D_INTERNAL_CRYPTO_SCRYPT_MEMORY_MAX,
                            (unsigned)past);

    result = D_TEST_CHECK_MSG(_suite, "untouched", kept,
                              "a refused call writes nothing") && result;

    return result;
}

/*
d_tests_crypto_password_all
  Section V's aggregation.
*/
bool
d_tests_crypto_password_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "passwords");

    result = true;

    result = d_tests_crypto_pbkdf2_vectors(_suite)  && result;
    result = d_tests_crypto_scrypt_vectors(_suite)  && result;
    result = d_tests_crypto_password_limits(_suite) && result;

    return result;
}
