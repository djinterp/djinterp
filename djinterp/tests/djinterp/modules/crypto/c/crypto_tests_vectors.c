/*******************************************************************************
* djinterp [crypto]                                       crypto_tests_vectors.c
*
*   Known answers from the standards, under every backend: FIPS 180-4's
* SHA-256 and SHA-512 examples (one block, two blocks, empty, a million
* 'a's), RFC 4231's HMAC cases, RFC 5869's HKDF cases (with their SHA-512
* answers), and RFC 8032's Ed25519 tests; and the suite's fixtures.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/crypto/c/crypto_tests_vectors.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.04
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdlib.h>  // malloc, free
#include <string.h>  // memcmp, memset, strlen
// djinterp
#include "./crypto_tests.h"  // the suite's tests


// dj_tests_crypto_hash_vector
//   type: a message and its two digests, in hexadecimal; a message of NULL
// is the million 'a's.
struct dj_tests_crypto_hash_vector
{
    const char* message;
    const char* sha256;
    const char* sha512;
};

/*
D_TESTS_CRYPTO_HASHES
  FIPS 180-4's examples.
*/
static const struct dj_tests_crypto_hash_vector D_TESTS_CRYPTO_HASHES[] =
{
    { "abc",
      "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
      "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
      "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f" },
    { "",
      "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
      "cf83e1357eefb8bdf1542850d66d8007d620e4050b5715dc83f4a921d36ce9ce"
      "47d0d13c5d85f2b0ff8318d2877eec2f63b931bd47417a81a538327af927da3e" },
    { "abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
      "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1",
      "204a8fc6dda82f0a0ced7beb8e08a41657c16ef468b228a8279be331a703c335"
      "96fd15c13b1b07f9aa1d3bea57789ca031ad85c7a71dd70354ec631238ca3445" },
    { "abcdefghbcdefghicdefghijdefghijkefghijklfghijklmghijklmn"
      "hijklmnoijklmnopjklmnopqklmnopqrlmnopqrsmnopqrstnopqrstu",
      "cf5b16a778af8380036ce59e7b0492370b249b11e8f07a51afac45037afee9d1",
      "8e959b75dae313da8cf4f72814fc143f8f7779c6eb9f7fa17299aeadb6889018"
      "501d289e4900f7e4331b99dec4b5433ac7d329eeb6dd26545e96e55b874be909" },
    { NULL,
      "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0",
      "e718483d0ce769644e2e42c7bc15b4638e1f98b13b2044285632a803afa973eb"
      "de0ff244877ea60a4cb0432ce577c31beb009c5c2c49aa2e4eadb217ad8cc09b" }
};

// dj_tests_crypto_hmac_vector
//   type: an RFC 4231 case: key, data, and the two tags.
struct dj_tests_crypto_hmac_vector
{
    const char* key;
    const char* data;
    const char* sha256;
    const char* sha512;
};

/*
D_TESTS_CRYPTO_HMACS
  RFC 4231's seven cases, in order; the fifth is checked at 128 bits, as
the RFC truncates it.
*/
static const struct dj_tests_crypto_hmac_vector D_TESTS_CRYPTO_HMACS[] =
{
    { "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
      "4869205468657265",
      "b0344c61d8db38535ca8afceaf0bf12b881dc200c9833da726e9376c2e32cff7",
      "87aa7cdea5ef619d4ff0b4241a1d6cb02379f4e2ce4ec2787ad0b30545e17cde"
      "daa833b7d6b8a702038b274eaea3f4e4be9d914eeb61f1702e696c203a126854" },
    { "4a656665",
      "7768617420646f2079612077616e7420666f72206e6f7468696e673f",
      "5bdcc146bf60754e6a042426089575c75a003f089d2739839dec58b964ec3843",
      "164b7a7bfcf819e2e395fbe73b56e0a387bd64222e831fd610270cd7ea250554"
      "9758bf75c05a994a6d034f65f8f0e6fdcaeab1a34d4a6b4b636e070a38bce737" },
    { "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
      "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
      "dddddddddddddddddddddddddddddddddddd",
      "773ea91e36800e46854db8ebd09181a72959098b3ef8c122d9635514ced565fe",
      "fa73b0089d56a284efb0f0756c890be9b1b5dbdd8ee81a3655f83e33b2279d39"
      "bf3e848279a722c806b485a47e67c807b946a337bee8942674278859e13292fb" },
    { "0102030405060708090a0b0c0d0e0f10111213141516171819",
      "cdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcd"
      "cdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcdcd",
      "82558a389a443c0ea4cc819899f2083a85f0faa3e578f8077a2e3ff46729665b",
      "b0ba465637458c6990e5a8c5f61d4af7e576d97ff94b872de76f8050361ee3db"
      "a91ca5c11aa25eb4d679275cc5788063a5f19741120c4f2de2adebeb10a298dd" },
    { "0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c0c",
      "546573742057697468205472756e636174696f6e",
      "a3b6167473100ee06e0c796c2955552bfa6f7c0a6a8aef8b93f860aab0cd20c5",
      "415fad6271580a531d4179bc891d87a650188707922a4fbb36663a1eb16da008"
      "711c5b50ddd0fc235084eb9d3364a1454fb2ef67cd1d29fe6773068ea266e96b" },
    { "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaa",
      "54657374205573696e67204c6172676572205468616e20426c6f636b2d53697a"
      "65204b6579202d2048617368204b6579204669727374",
      "60e431591ee0b67f0d8a26aacbf5b77f8e0bc6213728c5140546040f0ee37f54",
      "80b24263c7c1a3ebb71493c1dd7be8b49b46d1f41b4aeec1121b013783f8f352"
      "6b56d037e05f2598bd0fd2215d6a1e5295e64f73f63f0aec8b915a985d786598" },
    { "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
      "aaaaaa",
      "5468697320697320612074657374207573696e672061206c6172676572207468"
      "616e20626c6f636b2d73697a65206b657920616e642061206c61726765722074"
      "68616e20626c6f636b2d73697a6520646174612e20546865206b6579206e6565"
      "647320746f20626520686173686564206265666f7265206265696e6720757365"
      "642062792074686520484d414320616c676f726974686d2e",
      "9b09ffa71b942fcb27635fbcd5b0e944bfdc63644f0713938a7f51535c3a35e2",
      "e37b6a775dc87dbaa4dfa9f96e5e3ffddebd71f8867289865df5a32d20cdc944"
      "b6022cac3c4982b10d5eeb55c3e4de15134676fb6de0446065c97440fa8c6a58" }
};

// dj_tests_crypto_hkdf_vector
//   type: an RFC 5869 case, with its SHA-512 answer too.
struct dj_tests_crypto_hkdf_vector
{
    const char* ikm;
    const char* salt;
    const char* info;
    size_t      length;
    const char* sha256;
    const char* sha512;
};

/*
D_TESTS_CRYPTO_HKDFS
  RFC 5869's three SHA-256 cases, and the same inputs under SHA-512.
*/
static const struct dj_tests_crypto_hkdf_vector D_TESTS_CRYPTO_HKDFS[] =
{
    { "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
      "000102030405060708090a0b0c",
      "f0f1f2f3f4f5f6f7f8f9",
      42,
      "3cb25f25faacd57a90434f64d0362f2a2d2d0a90cf1a5a4c5db02d56ecc4c5bf"
      "34007208d5b887185865",
      "832390086cda71fb47625bb5ceb168e4c8e26a1a16ed34d9fc7fe92c14815793"
      "38da362cb8d9f925d7cb" },
    { "000102030405060708090a0b0c0d0e0f101112131415161718191a1b1c1d1e1f"
      "202122232425262728292a2b2c2d2e2f303132333435363738393a3b3c3d3e3f"
      "404142434445464748494a4b4c4d4e4f",
      "606162636465666768696a6b6c6d6e6f707172737475767778797a7b7c7d7e7f"
      "808182838485868788898a8b8c8d8e8f909192939495969798999a9b9c9d9e9f"
      "a0a1a2a3a4a5a6a7a8a9aaabacadaeaf",
      "b0b1b2b3b4b5b6b7b8b9babbbcbdbebfc0c1c2c3c4c5c6c7c8c9cacbcccdcecf"
      "d0d1d2d3d4d5d6d7d8d9dadbdcdddedfe0e1e2e3e4e5e6e7e8e9eaebecedeeef"
      "f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff",
      82,
      "b11e398dc80327a1c8e7f78c596a49344f012eda2d4efad8a050cc4c19afa97c"
      "59045a99cac7827271cb41c65e590e09da3275600c2f09b8367793a9aca3db71"
      "cc30c58179ec3e87c14c01d5c1f3434f1d87",
      "ce6c97192805b346e6161e821ed165673b84f400a2b514b2fe23d84cd189ddf1"
      "b695b48cbd1c8388441137b3ce28f16aa64ba33ba466b24df6cfcb021ecff235"
      "f6a2056ce3af1de44d572097a8505d9e7a93" },
    { "0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b0b",
      "",
      "",
      42,
      "8da4e775a563c18f715f802a063c5a31b8a11f5c5ee1879ec3454e5f3c738d2d"
      "9d201395faa4b61a96c8",
      "f5fa02b18298a72a8c23898a8703472c6eb179dc204c03425c970e3b164bf90f"
      "ff22d04836d0e2343bac" }
};

// dj_tests_crypto_sign_vector
//   type: an RFC 8032 test: seed, message, public key, signature.
struct dj_tests_crypto_sign_vector
{
    const char* seed;
    const char* message;
    const char* public_key;
    const char* signature;
};

/*
D_TESTS_CRYPTO_SIGNS
  RFC 8032, 7.1: TEST 2, TEST 1, TEST 3, and TEST SHA(abc).
*/
static const struct dj_tests_crypto_sign_vector D_TESTS_CRYPTO_SIGNS[] =
{
    { "4ccd089b28ff96da9db6c346ec114e0f5b8a319f35aba624da8cf6ed4fb8a6fb",
      "72",
      "3d4017c3e843895a92b70aa74d1b7ebc9c982ccf2ec4968cc0cd55f12af4660c",
      "92a009a9f0d4cab8720e820b5f642540a2b27b5416503f8fb3762223ebdb69da"
      "085ac1e43e15996e458f3613d0f11d8c387b2eaeb4302aeeb00d291612bb0c00" },
    { "9d61b19deffd5a60ba844af492ec2cc44449c5697b326919703bac031cae7f60",
      "",
      "d75a980182b10ab7d54bfed3c964073a0ee172f3daa62325af021a68f707511a",
      "e5564300c360ac729086e2cc806e828a84877f1eb8e5d974d873e06522490155"
      "5fb8821590a33bacc61e39701cf9b46bd25bf5f0595bbe24655141438e7a100b" },
    { "c5aa8df43f9f837bedb7442f31dcb7b166d38535076f094b85ce3a2e0b4458f7",
      "af82",
      "fc51cd8e6218a1a38da47ed00230f0580816ed13ba3303ac5deb911548908025",
      "6291d657deec24024827e69c3abe01a30ce548a284743a445e3680d7db5ac3ac"
      "18ff9b538d16f290ae67f760984dc6594a7c15e9716ed28dc027beceea1ec40a" },
    { "833fe62409237b9d62ec77587520911e9a759cec1d19755b7da901b96dca3d42",
      "ddaf35a193617abacc417349ae20413112e6fa4e89a97ea20a9eeee64b55d39a"
      "2192992a274fc1a836ba3c23a3feebbd454d4423643ce80e2a9ac94fa54ca49f",
      "ec172b93ad5e563bf4932c70e1245034c35467ef2efd4d64ebf819683467e2bf",
      "dc2a4459e7369633a52b1bf277839a00201009a3efbf3ecb69bea2186c26b589"
      "09351fc9ac90b3ecfdfbc7c66431e0303dca179c138ac17ad9bef1177331a704" }
};

/*
d_tests_crypto_unhex
  The suite's vectors are hexadecimal; this decodes one into room the test
gives.
*/
size_t
d_tests_crypto_unhex(
    const char*    _hex,
    unsigned char* _out,
    size_t         _room
)
{
    const size_t length = strlen(_hex);

    if ( (length == 0)            ||
         ((length / 2u) > _room)  ||
         (d_crypto_hex_decode(_hex, length, _out, length / 2u) !=
          D_CRYPTO_STATUS_OK) )
    {
        return 0;
    }

    return length / 2u;
}

/*
d_tests_crypto_contexts
  Three contexts, one of each backend, and the null context before them.
*/
size_t
d_tests_crypto_contexts(
    struct dj_crypto*        _contexts,
    const struct dj_crypto** _all
)
{
    (void)d_crypto_init(&_contexts[0], D_CRYPTO_BACKEND_BUILTIN);
    (void)d_crypto_init(&_contexts[1], D_CRYPTO_BACKEND_SYSTEM);
    (void)d_crypto_init(&_contexts[2], D_CRYPTO_BACKEND_AUTO);
    _all[0] = NULL;
    _all[1] = &_contexts[0];
    _all[2] = &_contexts[1];
    _all[3] = &_contexts[2];

    return 4;
}

/*
d_tests_crypto_contexts_fini
  Each of the three.
*/
void
d_tests_crypto_contexts_fini(
    struct dj_crypto* _contexts
)
{
    d_crypto_fini(&_contexts[0]);
    d_crypto_fini(&_contexts[1]);
    d_crypto_fini(&_contexts[2]);

    return;
}

/*
d_tests_crypto_context_name
  The backend's name, or "null".
*/
const char*
d_tests_crypto_context_name(
    const struct dj_crypto* _crypto
)
{
    return _crypto ? d_crypto_backend_name(_crypto->backend) : "null";
}

/*
d_tests_crypto_sha2_vectors
  Tests the following:
  - each FIPS 180-4 example hashes to its digest, under each backend that
    serves the hash, through d_crypto_hash
  - djinterp's own d_crypto_sha256 and d_crypto_sha512 agree
*/
bool
d_tests_crypto_sha2_vectors(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count  = d_tests_crypto_contexts(contexts, all);
    const size_t            cases  = sizeof(D_TESTS_CRYPTO_HASHES) /
                                     sizeof(D_TESTS_CRYPTO_HASHES[0]);
    unsigned char*          million = (unsigned char*)malloc(1000000u);
    bool                    result  = true;
    size_t                  c;
    size_t                  i;

    d_test_suite_test(_suite, "sha2_vectors");
    d_test_suite_describe(_suite, "FIPS 180-4's examples, every backend");

    if (!million)
    {
        d_tests_crypto_contexts_fini(contexts);

        return D_TEST_CHECK_MSG(_suite, "sha2_memory", false,
                                "a million bytes for the long example");
    }

    memset(million, 'a', 1000000u);

    for (i = 0; i < cases; ++i)
    {
        const struct dj_tests_crypto_hash_vector* v = &D_TESTS_CRYPTO_HASHES[i];
        const unsigned char* data = v->message
                                        ? (const unsigned char*)v->message
                                        : million;
        const size_t         size = v->message ? strlen(v->message)
                                               : 1000000u;
        unsigned char        want256[32];
        unsigned char        want512[64];
        unsigned char        got[64];

        (void)d_tests_crypto_unhex(v->sha256, want256, sizeof(want256));
        (void)d_tests_crypto_unhex(v->sha512, want512, sizeof(want512));

        for (c = 0; c < count; ++c)
        {
            if (!d_crypto_supports(all[c], D_CRYPTO_ALG_SHA256))
            {
                continue;
            }

            result = D_TEST_CHECK_MSG(_suite, "sha256_vector",
                                      (d_crypto_hash(all[c],
                                                     D_CRYPTO_ALG_SHA256,
                                                     data, size, got,
                                                     sizeof(got)) == 0) &&
                                      (memcmp(got, want256, 32) == 0),
                                      "SHA-256 gives FIPS 180-4's digest")  &&
                     result;
            result = D_TEST_CHECK_MSG(_suite, "sha512_vector",
                                      (d_crypto_hash(all[c],
                                                     D_CRYPTO_ALG_SHA512,
                                                     data, size, got,
                                                     sizeof(got)) == 0) &&
                                      (memcmp(got, want512, 64) == 0),
                                      "SHA-512 gives FIPS 180-4's digest")  &&
                     result;
        }

        d_crypto_sha256(data, size, got);
        result = D_TEST_CHECK_MSG(_suite, "sha256_direct",
                                  memcmp(got, want256, 32) == 0,
                                  "d_crypto_sha256 agrees") && result;
        d_crypto_sha512(data, size, got);
        result = D_TEST_CHECK_MSG(_suite, "sha512_direct",
                                  memcmp(got, want512, 64) == 0,
                                  "d_crypto_sha512 agrees") && result;
    }

    free(million);
    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_sha2_streaming
  Tests the following:
  - a 300-byte message split at every point gives the one-call digest,
    under every backend, for both hashes (every block boundary and the
    padding's edges are crossed)
  - fed a byte at a time, likewise
*/
bool
d_tests_crypto_sha2_streaming(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    unsigned char           message[300];
    bool                    result = true;
    size_t                  i;
    size_t                  c;
    uint32_t                alg;

    d_test_suite_test(_suite, "sha2_streaming");
    d_test_suite_describe(_suite, "any split of the data, one digest");

    for (i = 0; i < sizeof(message); ++i)
    {
        message[i] = (unsigned char)((i * 7u) + 3u);
    }

    for (alg = D_CRYPTO_ALG_SHA256; alg <= D_CRYPTO_ALG_SHA512; ++alg)
    {
        const size_t  size = d_crypto_digest_size(alg);
        unsigned char whole[64];

        (void)d_crypto_hash(NULL, alg, message, sizeof(message), whole,
                            sizeof(whole));

        for (c = 0; c < count; ++c)
        {
            bool split_ok = true;
            bool bytes_ok = true;

            if (!d_crypto_supports(all[c], alg))
            {
                continue;
            }

            // every split point
            for (i = 0; i <= sizeof(message); ++i)
            {
                struct dj_crypto_hash hash;
                unsigned char         got[64];

                split_ok = ( (d_crypto_hash_begin(all[c], &hash, alg) == 0)  &&
                             (d_crypto_hash_update(&hash, message, i) == 0)  &&
                             (d_crypto_hash_update(&hash, message + i,
                                                   sizeof(message) - i) ==
                              0)                                             &&
                             (d_crypto_hash_finish(&hash, got,
                                                   sizeof(got)) == 0)        &&
                             (memcmp(got, whole, size) == 0) ) && split_ok;
            }

            // a byte at a time
            {
                struct dj_crypto_hash hash;
                unsigned char         got[64];

                bytes_ok = (d_crypto_hash_begin(all[c], &hash, alg) == 0);

                for (i = 0; i < sizeof(message); ++i)
                {
                    bytes_ok = (d_crypto_hash_update(&hash, message + i, 1) ==
                                0) && bytes_ok;
                }

                bytes_ok = ( (d_crypto_hash_finish(&hash, got,
                                                   sizeof(got)) == 0) &&
                             (memcmp(got, whole, size) == 0) ) && bytes_ok;
            }

            result = D_TEST_CHECK_MSG(_suite, "sha2_every_split", split_ok,
                                      "every split gives the digest")       &&
                     result;
            result = D_TEST_CHECK_MSG(_suite, "sha2_bytewise", bytes_ok,
                                      "a byte at a time gives the digest")  &&
                     result;

            if ( (!split_ok) ||
                 (!bytes_ok) )
            {
                (void)d_test_suite_note(_suite, "under %s, %s",
                                        d_tests_crypto_context_name(all[c]),
                                        d_crypto_alg_name(alg));
            }
        }
    }

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_hmac_vectors
  Tests the following:
  - each RFC 4231 case gives its tag, under every backend, with SHA-256 and
    SHA-512; the fifth case's tag checked at 128 bits by d_crypto_mac_verify
  - d_crypto_mac_verify accepts each tag and refuses it with a bit changed
  - streaming in two pieces gives the one-call tag
*/
bool
d_tests_crypto_hmac_vectors(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    const size_t            cases = sizeof(D_TESTS_CRYPTO_HMACS) /
                                    sizeof(D_TESTS_CRYPTO_HMACS[0]);
    bool                    result = true;
    size_t                  i;
    size_t                  c;

    d_test_suite_test(_suite, "hmac_vectors");
    d_test_suite_describe(_suite, "RFC 4231's cases, every backend");

    for (i = 0; i < cases; ++i)
    {
        const struct dj_tests_crypto_hmac_vector* v = &D_TESTS_CRYPTO_HMACS[i];
        unsigned char key[256];
        unsigned char data[256];
        unsigned char want[2][64];
        const size_t  key_size  = d_tests_crypto_unhex(v->key, key,
                                                       sizeof(key));
        const size_t  data_size = d_tests_crypto_unhex(v->data, data,
                                                       sizeof(data));
        uint32_t      alg;

        (void)d_tests_crypto_unhex(v->sha256, want[0], 64);
        (void)d_tests_crypto_unhex(v->sha512, want[1], 64);

        for (c = 0; c < count; ++c)
        {
            for (alg = D_CRYPTO_ALG_SHA256; alg <= D_CRYPTO_ALG_SHA512; ++alg)
            {
                const unsigned char* expected = want[alg - 1u];
                const size_t         full     = d_crypto_digest_size(alg);
                const size_t         checked  = (i == 4) ? 16u : full;
                unsigned char        tag[64];
                unsigned char        bad[64];
                struct dj_crypto_mac mac;

                if (!d_crypto_supports(all[c], alg))
                {
                    continue;
                }

                memcpy(bad, expected, full);
                bad[0] = (unsigned char)(bad[0] ^ 0x80u);

                result = D_TEST_CHECK_MSG(_suite, "hmac_tag",
                                          (d_crypto_mac(all[c], alg, key,
                                                        key_size, data,
                                                        data_size, tag,
                                                        sizeof(tag)) == 0) &&
                                          (memcmp(tag, expected, checked) ==
                                           0),
                                          "the tag is RFC 4231's") && result;
                result = D_TEST_CHECK_MSG(_suite, "hmac_verify",
                                          d_crypto_mac_verify(all[c], alg,
                                                              key, key_size,
                                                              data, data_size,
                                                              expected,
                                                              checked) == 0,
                                          "the tag verifies") && result;
                result = D_TEST_CHECK_MSG(_suite, "hmac_verify_bad",
                                          d_crypto_mac_verify(all[c], alg,
                                                              key, key_size,
                                                              data, data_size,
                                                              bad, checked) ==
                                              D_CRYPTO_STATUS_BAD_SIGNATURE,
                                          "a changed tag does not") && result;
                result = D_TEST_CHECK_MSG(_suite, "hmac_streaming",
                                          (d_crypto_mac_begin(all[c], &mac,
                                                              alg, key,
                                                              key_size) ==
                                           0)                               &&
                                          (d_crypto_mac_update(&mac, data,
                                                               data_size /
                                                               2u) == 0)    &&
                                          (d_crypto_mac_update(&mac,
                                                               data +
                                                               (data_size /
                                                                2u),
                                                               data_size -
                                                               (data_size /
                                                                2u)) == 0)  &&
                                          (d_crypto_mac_finish(&mac, tag,
                                                               sizeof(tag)) ==
                                           0)                               &&
                                          (memcmp(tag, expected, checked) ==
                                           0),
                                          "two pieces give the tag") &&
                         result;
            }
        }
    }

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_hkdf_vectors
  Tests the following:
  - each RFC 5869 case gives its output keying material with SHA-256, and
    the same inputs their SHA-512 answer, under every backend
  - extract then expand gives what the one call gives
  - more than 255 digests of output is refused, with nothing written
*/
bool
d_tests_crypto_hkdf_vectors(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    const size_t            cases = sizeof(D_TESTS_CRYPTO_HKDFS) /
                                    sizeof(D_TESTS_CRYPTO_HKDFS[0]);
    bool                    result = true;
    size_t                  i;
    size_t                  c;

    d_test_suite_test(_suite, "hkdf_vectors");
    d_test_suite_describe(_suite, "RFC 5869's cases, every backend");

    for (i = 0; i < cases; ++i)
    {
        const struct dj_tests_crypto_hkdf_vector* v = &D_TESTS_CRYPTO_HKDFS[i];
        unsigned char ikm[128];
        unsigned char salt[128];
        unsigned char info[128];
        unsigned char want[2][128];
        const size_t  ikm_size  = d_tests_crypto_unhex(v->ikm, ikm,
                                                       sizeof(ikm));
        const size_t  salt_size = d_tests_crypto_unhex(v->salt, salt,
                                                       sizeof(salt));
        const size_t  info_size = d_tests_crypto_unhex(v->info, info,
                                                       sizeof(info));
        uint32_t      alg;

        (void)d_tests_crypto_unhex(v->sha256, want[0], 128);
        (void)d_tests_crypto_unhex(v->sha512, want[1], 128);

        for (c = 0; c < count; ++c)
        {
            for (alg = D_CRYPTO_ALG_SHA256; alg <= D_CRYPTO_ALG_SHA512; ++alg)
            {
                unsigned char okm[128];
                unsigned char prk[64];
                unsigned char again[128];
                const size_t  prk_size = d_crypto_digest_size(alg);

                if (!d_crypto_supports(all[c], alg))
                {
                    continue;
                }

                result = D_TEST_CHECK_MSG(_suite, "hkdf_okm",
                                          (d_crypto_hkdf(all[c], alg, salt,
                                                         salt_size, ikm,
                                                         ikm_size, info,
                                                         info_size, okm,
                                                         v->length) == 0) &&
                                          (memcmp(okm, want[alg - 1u],
                                                  v->length) == 0),
                                          "the material is RFC 5869's")  &&
                         result;
                result = D_TEST_CHECK_MSG(_suite, "hkdf_two_steps",
                                          (d_crypto_hkdf_extract(all[c], alg,
                                                                 salt,
                                                                 salt_size,
                                                                 ikm,
                                                                 ikm_size,
                                                                 prk,
                                                                 sizeof(prk))
                                           == 0)  &&
                                          (d_crypto_hkdf_expand(all[c], alg,
                                                                prk,
                                                                prk_size,
                                                                info,
                                                                info_size,
                                                                again,
                                                                v->length)
                                           == 0)  &&
                                          (memcmp(again, okm, v->length) ==
                                           0),
                                          "extract and expand agree")    &&
                         result;
            }
        }
    }

    // more than 255 digests
    {
        unsigned char  prk[32];
        unsigned char* out = (unsigned char*)malloc((255u * 32u) + 1u);

        memset(prk, 1, sizeof(prk));
        result = D_TEST_CHECK_MSG(_suite, "hkdf_too_long",
                                  (out)                   &&
                                  (d_crypto_hkdf_expand(NULL,
                                                        D_CRYPTO_ALG_SHA256,
                                                        prk, sizeof(prk),
                                                        NULL, 0, out,
                                                        (255u * 32u) + 1u) ==
                                   D_CRYPTO_STATUS_SIZE)  &&
                                  (d_crypto_hkdf_expand(NULL,
                                                        D_CRYPTO_ALG_SHA256,
                                                        prk, sizeof(prk),
                                                        NULL, 0, out,
                                                        255u * 32u) ==
                                   D_CRYPTO_STATUS_OK),
                                  "255 digests is the most") && result;
        free(out);
    }

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_ed25519_vectors
  Tests the following:
  - each RFC 8032 test's public key and signature, under every backend
    that serves Ed25519, through crypto.h
  - each signature verifies, under every backend, and with ed25519.h
    directly
*/
bool
d_tests_crypto_ed25519_vectors(
    struct dj_test_suite* _suite
)
{
    struct dj_crypto        contexts[3];
    const struct dj_crypto* all[4];
    const size_t            count = d_tests_crypto_contexts(contexts, all);
    const size_t            cases = sizeof(D_TESTS_CRYPTO_SIGNS) /
                                    sizeof(D_TESTS_CRYPTO_SIGNS[0]);
    bool                    result = true;
    size_t                  i;
    size_t                  c;

    d_test_suite_test(_suite, "ed25519_vectors");
    d_test_suite_describe(_suite, "RFC 8032's tests, every backend");

    for (i = 0; i < cases; ++i)
    {
        const struct dj_tests_crypto_sign_vector* v = &D_TESTS_CRYPTO_SIGNS[i];
        unsigned char seed[32];
        unsigned char message[128];
        unsigned char public_key[32];
        unsigned char signature[64];
        const size_t  size = d_tests_crypto_unhex(v->message, message,
                                                  sizeof(message));

        (void)d_tests_crypto_unhex(v->seed, seed, sizeof(seed));
        (void)d_tests_crypto_unhex(v->public_key, public_key,
                                   sizeof(public_key));
        (void)d_tests_crypto_unhex(v->signature, signature,
                                   sizeof(signature));

        for (c = 0; c < count; ++c)
        {
            unsigned char got_key[32];
            unsigned char got_signature[64];
            size_t        written = 0;

            if (!d_crypto_supports(all[c], D_CRYPTO_ALG_ED25519))
            {
                continue;
            }

            result = D_TEST_CHECK_MSG(_suite, "ed25519_public",
                                      (d_crypto_sign_public(
                                           all[c], D_CRYPTO_ALG_ED25519,
                                           seed, 32, got_key, 32) == 0) &&
                                      (memcmp(got_key, public_key, 32) == 0),
                                      "the public key is RFC 8032's")  &&
                     result;
            result = D_TEST_CHECK_MSG(_suite, "ed25519_sign",
                                      (d_crypto_sign(all[c],
                                                     D_CRYPTO_ALG_ED25519,
                                                     seed, 32, message, size,
                                                     got_signature, 64,
                                                     &written) == 0)  &&
                                      (written == 64)                 &&
                                      (memcmp(got_signature, signature, 64) ==
                                       0),
                                      "the signature is RFC 8032's")   &&
                     result;
            result = D_TEST_CHECK_MSG(_suite, "ed25519_verify",
                                      d_crypto_verify(all[c],
                                                      D_CRYPTO_ALG_ED25519,
                                                      public_key, 32, message,
                                                      size, signature, 64) ==
                                          D_CRYPTO_STATUS_OK,
                                      "the signature verifies") && result;
        }

        result = D_TEST_CHECK_MSG(_suite, "ed25519_direct",
                                  d_crypto_ed25519_verify(public_key, message,
                                                          size, signature) ==
                                      D_CRYPTO_STATUS_OK,
                                  "ed25519.h verifies it") && result;
    }

    d_tests_crypto_contexts_fini(contexts);

    return result;
}

/*
d_tests_crypto_vectors_all
  Section I's aggregation.
*/
bool
d_tests_crypto_vectors_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    d_test_suite_block(_suite, "known answers");

    result = true;

    result = d_tests_crypto_sha2_vectors(_suite)    && result;
    result = d_tests_crypto_sha2_streaming(_suite)  && result;
    result = d_tests_crypto_hmac_vectors(_suite)    && result;
    result = d_tests_crypto_hkdf_vectors(_suite)    && result;
    result = d_tests_crypto_ed25519_vectors(_suite) && result;

    return result;
}
