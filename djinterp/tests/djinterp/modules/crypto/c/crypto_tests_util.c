/*******************************************************************************
* djinterp [crypto]                                          crypto_tests_util.c
*
*   The utilities: comparing in constant time and wiping, hexadecimal both
* ways and its refusals, the operating system's randomness, and the names
* of statuses, algorithms and backends.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests_util.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <string.h>  // memcmp, memcpy, memset, strcmp, strlen
// djinterp
#include "./crypto_tests.h"  // the suite's tests


/*
d_tests_crypto_util_equal_wipe
  Tests the following:
  - equal buffers are 1, and a difference in the first, a middle or the
    last byte is 0
  - a NULL buffer is 0 with a size, and 1 with none
  - a wiped buffer is all zero, and wiping NULL is harmless
*/
bool
d_tests_crypto_util_equal_wipe(
    struct dj_test_suite* _suite
)
{
    unsigned char a[64];
    unsigned char b[64];
    unsigned char zeros[64];
    bool          each   = true;
    bool          result = true;
    size_t        i;

    d_test_suite_test(_suite, "util_equal_wipe");
    d_test_suite_describe(_suite, "constant-time comparing, and wiping");

    for (i = 0; i < sizeof(a); ++i)
    {
        a[i] = (unsigned char)(i * 7u + 1u);
    }

    memcpy(b, a, sizeof(a));
    memset(zeros, 0, sizeof(zeros));

    result = D_TEST_CHECK_MSG(_suite, "equal",
                              d_crypto_equal(a, b, sizeof(a)) == 1,
                              "equal buffers are equal") && result;

    // a difference in any one byte, of any one bit
    for (i = 0; i < sizeof(a); ++i)
    {
        b[i] = (unsigned char)(b[i] ^ (1u << (i % 8u)));
        each = (d_crypto_equal(a, b, sizeof(a)) == 0) && each;
        b[i] = a[i];
    }

    result = D_TEST_CHECK_MSG(_suite, "differ", each,
                              "a one-bit difference anywhere is found")  &&
             result;
    result = D_TEST_CHECK_MSG(_suite, "null",
                              (d_crypto_equal(NULL, b, 1) == 0)  &&
                              (d_crypto_equal(a, NULL, 1) == 0)  &&
                              (d_crypto_equal(NULL, NULL, 0) == 1),
                              "NULL is unequal unless the size is 0")    &&
             result;

    d_crypto_wipe(a, sizeof(a));
    d_crypto_wipe(NULL, 16);
    result = D_TEST_CHECK_MSG(_suite, "wipe",
                              memcmp(a, zeros, sizeof(a)) == 0,
                              "a wiped buffer is zero") && result;

    return result;
}

/*
d_tests_crypto_util_hex
  Tests the following:
  - every byte value encodes as two lowercase digits, and decodes back
  - decoding takes either case
  - encoding needs room for 2 n + 1: 2 n is SIZE, as is 0
  - decoding refuses a length that is not 2 n, and a character that is not
    a digit (a space, a sign, a 'g', a NUL inside), zeroing the output
*/
bool
d_tests_crypto_util_hex(
    struct dj_test_suite* _suite
)
{
    static const char* const BAD[] =
    {
        "0g", " 0", "0 ", "+1", "-1", "0x", "g0", "\x80" "0"
    };
    unsigned char bytes[256];
    unsigned char back[256];
    char          text[513];
    unsigned char out[4];
    bool          refused = true;
    bool          result  = true;
    size_t        i;

    d_test_suite_test(_suite, "util_hex");
    d_test_suite_describe(_suite, "hexadecimal, both ways, and its refusals");

    for (i = 0; i < sizeof(bytes); ++i)
    {
        bytes[i] = (unsigned char)i;
    }

    result = D_TEST_CHECK_MSG(_suite, "round_trip",
                              (d_crypto_hex_encode(bytes, sizeof(bytes), text,
                                                   sizeof(text)) == 0)  &&
                              (strlen(text) == 512u)                    &&
                              (memcmp(text, "000102", 6) == 0)          &&
                              (memcmp(text + 506, "fdfeff", 6) == 0)    &&
                              (d_crypto_hex_decode(text, 512, back,
                                                   sizeof(back)) == 0)  &&
                              (memcmp(back, bytes, sizeof(bytes)) == 0),
                              "every byte, there and back") && result;
    result = D_TEST_CHECK_MSG(_suite, "either_case",
                              (d_crypto_hex_decode("aBcD", 4, out, 2) ==
                               0)                &&
                              (out[0] == 0xABu)  &&
                              (out[1] == 0xCDu),
                              "upper and lower case both read") && result;
    result = D_TEST_CHECK_MSG(_suite, "encode_room",
                              (d_crypto_hex_encode(bytes, 2, text, 4) ==
                               D_CRYPTO_STATUS_SIZE)                         &&
                              (d_crypto_hex_encode(bytes, 2, text, 0) ==
                               D_CRYPTO_STATUS_SIZE)                         &&
                              (d_crypto_hex_encode(bytes, 2, text, 5) == 0)  &&
                              (strcmp(text, "0001") == 0)                    &&
                              (d_crypto_hex_encode(bytes, 0, text, 1) == 0)  &&
                              (text[0] == '\0'),
                              "room for 2 n + 1, and no less") && result;

    memset(out, 0xAA, sizeof(out));
    result = D_TEST_CHECK_MSG(_suite, "decode_length",
                              (d_crypto_hex_decode("abc", 3, out, 2) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (out[0] == 0)              &&
                              (d_crypto_hex_decode("abcdef", 6, out, 2) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_hex_decode("ab\0d", 4, out, 2) ==
                               D_CRYPTO_STATUS_INVALID),
                              "a length that is not 2 n is refused") &&
             result;

    for (i = 0; i < sizeof(BAD) / sizeof(BAD[0]); ++i)
    {
        memset(out, 0xAA, sizeof(out));
        refused = (d_crypto_hex_decode(BAD[i], 2, out, 1) ==
                   D_CRYPTO_STATUS_INVALID) &&
                  (out[0] == 0) && refused;
    }

    result = D_TEST_CHECK_MSG(_suite, "decode_digits", refused,
                              "a character that is not a digit is refused, "
                              "and the output zeroed") && result;
    result = D_TEST_CHECK_MSG(_suite, "null",
                              (d_crypto_hex_encode(NULL, 1, text, 3) ==
                               D_CRYPTO_STATUS_INVALID) &&
                              (d_crypto_hex_decode(NULL, 2, out, 1) ==
                               D_CRYPTO_STATUS_INVALID),
                              "NULL is refused") && result;

    return result;
}

/*
d_tests_crypto_util_random
  Tests the following:
  - two draws of 64 bytes differ, and neither is all zero
  - 4096 bytes hold between 15931 and 16837 set bits of 32768 (five
    standard deviations either side of half)
  - a draw of 0 bytes is OK; NULL with a size is INVALID
  - every context the machine has draws randomness
*/
bool
d_tests_crypto_util_random(
    struct dj_test_suite* _suite
)
{
    static unsigned char    big[4096];
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           a[64];
    unsigned char           b[64];
    unsigned char           zeros[64];
    unsigned long           bits  = 0;
    bool                    each  = true;
    bool                    result = true;
    size_t                  i;

    d_test_suite_test(_suite, "util_random");
    d_test_suite_describe(_suite, "the operating system's randomness");

    memset(zeros, 0, sizeof(zeros));

    result = D_TEST_CHECK_MSG(_suite, "draws_differ",
                              (d_crypto_random(NULL, a, sizeof(a)) == 0)  &&
                              (d_crypto_random(NULL, b, sizeof(b)) == 0)  &&
                              (memcmp(a, b, sizeof(a)) != 0)              &&
                              (memcmp(a, zeros, sizeof(a)) != 0)          &&
                              (memcmp(b, zeros, sizeof(b)) != 0),
                              "two draws differ, neither zero") && result;

    (void)d_crypto_random(NULL, big, sizeof(big));

    for (i = 0; i < sizeof(big); ++i)
    {
        unsigned v = big[i];

        while (v)
        {
            bits += v & 1u;
            v   >>= 1;
        }
    }

    (void)d_test_suite_note(_suite, "set bits: %lu of 32768", bits);
    result = D_TEST_CHECK_MSG(_suite, "balanced",
                              (bits >= 15931ul) && (bits <= 16837ul),
                              "about half the bits are set") && result;
    result = D_TEST_CHECK_MSG(_suite, "sizes",
                              (d_crypto_random(NULL, a, 0) == 0)     &&
                              (d_crypto_random(NULL, NULL, 0) == 0)  &&
                              (d_crypto_random(NULL, NULL, 1) ==
                               D_CRYPTO_STATUS_INVALID),
                              "0 bytes is fine; NULL with a size is not") &&
             result;

    for (i = 0; i < count; ++i)
    {
        memset(a, 0, sizeof(a));
        each = (d_crypto_random(all[i], a, sizeof(a)) == 0) &&
               (memcmp(a, zeros, sizeof(a)) != 0) && each;
    }

    d_tests_crypto_contexts_fini(contexts);

    result = D_TEST_CHECK_MSG(_suite, "contexts", each,
                              "every backend draws randomness") && result;

    return result;
}

/*
d_tests_crypto_util_names
  Tests the following:
  - each status has its own name, and an unknown one "unknown status"
  - each algorithm's name reads back to it; an unknown name is NONE
  - digest and block sizes are SHA-2's, and 0 for a non-hash
  - each backend's name, and parsing them; the default names the build's
  - parsing refuses a phrase or another case, leaving the output alone
*/
bool
d_tests_crypto_util_names(
    struct dj_test_suite* _suite
)
{
    bool     distinct  = true;
    bool     round     = true;
    bool     result    = true;
    uint32_t backend   = 1234u;
    int      s;
    int      t;
    uint32_t alg;

    d_test_suite_test(_suite, "util_names");
    d_test_suite_describe(_suite, "names of statuses, algorithms, backends");

    for (s = D_CRYPTO_STATUS_FULL; s <= D_CRYPTO_STATUS_OK; ++s)
    {
        distinct = (strcmp(d_crypto_status_name(s), "unknown status") !=
                    0) && distinct;

        for (t = s + 1; t <= D_CRYPTO_STATUS_OK; ++t)
        {
            distinct = (strcmp(d_crypto_status_name(s),
                               d_crypto_status_name(t)) != 0) && distinct;
        }
    }

    result = D_TEST_CHECK_MSG(_suite, "status_names",
                              distinct                         &&
                              (strcmp(d_crypto_status_name(-10),
                                      "unknown status") == 0)  &&
                              (strcmp(d_crypto_status_name(1),
                                      "unknown status") == 0),
                              "each status its own name") && result;

    for (alg = 1; alg < D_CRYPTO_ALG_COUNT; ++alg)
    {
        round = (d_crypto_alg_name(alg) != NULL)                         &&
                (d_crypto_alg_from_name(d_crypto_alg_name(alg)) == alg)  &&
                round;
    }

    result = D_TEST_CHECK_MSG(_suite, "alg_names",
                              round                &&
                              (d_crypto_alg_name(D_CRYPTO_ALG_NONE) ==
                               NULL)               &&
                              (d_crypto_alg_name(D_CRYPTO_ALG_COUNT) ==
                               NULL)               &&
                              (d_crypto_alg_from_name("SHA256") ==
                               D_CRYPTO_ALG_NONE)  &&
                              (d_crypto_alg_from_name(NULL) ==
                               D_CRYPTO_ALG_NONE),
                              "algorithm names read back") && result;
    result = D_TEST_CHECK_MSG(_suite, "sizes",
                              (d_crypto_digest_size(D_CRYPTO_ALG_SHA256) ==
                               32u)   &&
                              (d_crypto_digest_size(D_CRYPTO_ALG_SHA512) ==
                               64u)   &&
                              (d_crypto_digest_size(D_CRYPTO_ALG_ED25519) ==
                               0u)    &&
                              (d_crypto_block_size(D_CRYPTO_ALG_SHA256) ==
                               64u)   &&
                              (d_crypto_block_size(D_CRYPTO_ALG_SHA512) ==
                               128u)  &&
                              (d_crypto_block_size(D_CRYPTO_ALG_RANDOM) ==
                               0u),
                              "SHA-2's sizes, 0 otherwise") && result;
    result = D_TEST_CHECK_MSG(_suite, "backend_names",
                              (strcmp(d_crypto_backend_name(
                                          D_CRYPTO_BACKEND_BUILTIN),
                                      "builtin") == 0)                       &&
                              (strcmp(d_crypto_backend_name(
                                          D_CRYPTO_BACKEND_SYSTEM),
                                      "system") == 0)                        &&
                              (strcmp(d_crypto_backend_name(
                                          D_CRYPTO_BACKEND_AUTO),
                                      "auto") == 0)                          &&
                              (strcmp(d_crypto_backend_name(
                                          D_CRYPTO_BACKEND_DEFAULT),
                                      d_crypto_backend_name(
                                          (uint32_t)
                                          D_INTERNAL_CRYPTO_BACKEND)) == 0)  &&
                              (d_crypto_backend_name(77u) == NULL),
                              "each backend's name") && result;
    result = D_TEST_CHECK_MSG(_suite, "backend_parse",
                              (d_crypto_backend_parse("auto", &backend) ==
                               0)                                 &&
                              (backend == D_CRYPTO_BACKEND_AUTO)  &&
                              (d_crypto_backend_parse("default", &backend) ==
                               0)                                 &&
                              (backend == D_CRYPTO_BACKEND_DEFAULT),
                              "names parse") && result;

    backend = 1234u;
    result = D_TEST_CHECK_MSG(_suite, "backend_refused",
                              (d_crypto_backend_parse("Auto", &backend) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_backend_parse("auto ", &backend) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_backend_parse("", &backend) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (d_crypto_backend_parse(NULL, &backend) ==
                               D_CRYPTO_STATUS_INVALID)  &&
                              (backend == 1234u),
                              "anything else is refused, the output left "
                              "alone") && result;

    return result;
}

/*
d_tests_crypto_util_all
  Section IV's aggregation.
*/
bool
d_tests_crypto_util_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "utilities");

    result = true;

    result = d_tests_crypto_util_equal_wipe(_suite) && result;
    result = d_tests_crypto_util_hex(_suite)        && result;
    result = d_tests_crypto_util_random(_suite)     && result;
    result = d_tests_crypto_util_names(_suite)      && result;

    return result;
}
