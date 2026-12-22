/*******************************************************************************
* djinterp [utility]                                          dhash_tests_hash.c
*
* The dhash suite: every block. The expected digests are FNV's published
* values where FNV publishes one, and otherwise values worked out apart from
* this header, by the same definitions in another language.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dhash_tests_hash.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./dhash_tests.h"  // corresponding header

// djinterp
#include "../../../../inc/djinterp/c/util/dhash.h"               // d_hash_*
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


/*
d_tests_dhash_fnv_published
  FNV-1a 64 against its published values.
  Tests the following:
  - the basis is the empty text's digest
  - "a" and "foobar" give the digests FNV's authors publish
  - a NULL text folds nothing
*/
bool
d_tests_dhash_fnv_published(void)
{
    D_TEST_EXPECT(D_HASH_FNV1A64_BASIS == UINT64_C(0xcbf29ce484222325));
    D_TEST_EXPECT(D_HASH_FNV1A64_PRIME == UINT64_C(0x00000100000001b3));
    D_TEST_EXPECT(d_hash_fnv1a64_text(D_HASH_FNV1A64_BASIS,
                                      "") ==
                  UINT64_C(0xcbf29ce484222325));
    D_TEST_EXPECT(d_hash_fnv1a64_text(D_HASH_FNV1A64_BASIS,
                                      "a") ==
                  UINT64_C(0xaf63dc4c8601ec8c));
    D_TEST_EXPECT(d_hash_fnv1a64_text(D_HASH_FNV1A64_BASIS,
                                      "foobar") ==
                  UINT64_C(0x85944171f73967e8));
    D_TEST_EXPECT(d_hash_fnv1a64_text(D_HASH_FNV1A64_BASIS,
                                      NULL) ==
                  D_HASH_FNV1A64_BASIS);

    return true;
}

/*
d_tests_dhash_fnv_pieces
  Folding in pieces.
  Tests the following:
  - folding a byte at a time gives the digest of the run
  - a text folded in two pieces gives the digest of the whole
  - a byte's bits above the low eight are not folded
  - an empty run, its pointer NULL, folds nothing
*/
bool
d_tests_dhash_fnv_pieces(void)
{
    const char* const text  = "foobar";
    uint64_t          bytes = D_HASH_FNV1A64_BASIS;

    // each byte on its own
    for (size_t at = 0u; text[at] != '\0'; ++at)
    {
        bytes = d_hash_fnv1a64_byte(bytes,
                                    (unsigned char)text[at]);
    }

    D_TEST_EXPECT(bytes == UINT64_C(0x85944171f73967e8));
    D_TEST_EXPECT(d_hash_fnv1a64_text(d_hash_fnv1a64_text(D_HASH_FNV1A64_BASIS,
                                                          "foo"),
                                      "bar") ==
                  UINT64_C(0x85944171f73967e8));
    D_TEST_EXPECT(d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                       text,
                                       6u) ==
                  UINT64_C(0x85944171f73967e8));
    D_TEST_EXPECT(d_hash_fnv1a64_byte(D_HASH_FNV1A64_BASIS,
                                      0x161u) ==
                  UINT64_C(0xaf63dc4c8601ec8c));
    D_TEST_EXPECT(d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                       NULL,
                                       0u) ==
                  D_HASH_FNV1A64_BASIS);

    return true;
}

/*
d_tests_dhash_fnv_values
  Folding a value's bytes.
  Tests the following:
  - a 32-bit value folds as its four bytes, least significant first
  - a 64-bit value folds as its eight bytes, least significant first
*/
bool
d_tests_dhash_fnv_values(void)
{
    const unsigned char four[4]  = { 0x01u, 0x02u, 0x03u, 0x04u };
    const unsigned char eight[8] = { 0x01u, 0x02u, 0x03u, 0x04u,
                                     0x05u, 0x06u, 0x07u, 0x08u };

    D_TEST_EXPECT(d_hash_fnv1a64_u32(D_HASH_FNV1A64_BASIS,
                                     0x04030201u) ==
                  UINT64_C(0xbe7a5e775165785d));
    D_TEST_EXPECT(d_hash_fnv1a64_u32(D_HASH_FNV1A64_BASIS,
                                     0x04030201u) ==
                  d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                       four,
                                       4u));
    D_TEST_EXPECT(d_hash_fnv1a64_u64(D_HASH_FNV1A64_BASIS,
                                     UINT64_C(0x0807060504030201)) ==
                  UINT64_C(0x7eb5108b368a78ed));
    D_TEST_EXPECT(d_hash_fnv1a64_u64(D_HASH_FNV1A64_BASIS,
                                     UINT64_C(0x0807060504030201)) ==
                  d_hash_fnv1a64_bytes(D_HASH_FNV1A64_BASIS,
                                       eight,
                                       8u));

    return true;
}

/*
d_tests_dhash_fnv_fold
  The word-at-a-time fold.
  Tests the following:
  - one exclusive or of the whole value, then one multiply by the prime
  - a value below 256 folds as its byte would
*/
bool
d_tests_dhash_fnv_fold(void)
{
    D_TEST_EXPECT(d_hash_fnv1a64_fold(D_HASH_FNV1A64_BASIS,
                                      0x1234u) ==
                  UINT64_C(0xaf71a94c86195fe3));
    D_TEST_EXPECT(d_hash_fnv1a64_fold(D_HASH_FNV1A64_BASIS,
                                      0x61u) ==
                  d_hash_fnv1a64_byte(D_HASH_FNV1A64_BASIS,
                                      0x61u));

    return true;
}

/*
d_tests_dhash_fnv_fields
  Folding fields.
  Tests the following:
  - a field is its length's four bytes, then its bytes
  - adjacent fields that join to one text digest apart
  - a NULL text is the empty field, a length of 0
*/
bool
d_tests_dhash_fnv_fields(void)
{
    const uint64_t ab_c = d_hash_fnv1a64_text_field32(
                              d_hash_fnv1a64_text_field32(D_HASH_FNV1A64_BASIS,
                                                          "ab"),
                              "c");
    const uint64_t a_bc = d_hash_fnv1a64_text_field32(
                              d_hash_fnv1a64_text_field32(D_HASH_FNV1A64_BASIS,
                                                          "a"),
                              "bc");

    D_TEST_EXPECT(d_hash_fnv1a64_field32(D_HASH_FNV1A64_BASIS,
                                         "xyz",
                                         3u) ==
                  d_hash_fnv1a64_text(d_hash_fnv1a64_u32(D_HASH_FNV1A64_BASIS,
                                                         3u),
                                      "xyz"));
    D_TEST_EXPECT(ab_c != a_bc);
    D_TEST_EXPECT(d_hash_fnv1a64_text_field32(D_HASH_FNV1A64_BASIS,
                                              NULL) ==
                  d_hash_fnv1a64_u32(D_HASH_FNV1A64_BASIS,
                                     0u));

    return true;
}

/*
d_tests_dhash_splitmix
  splitmix64's finaliser.
  Tests the following:
  - splitmix64's first output from seed 0, the finaliser of its golden step
  - the finaliser of 1, and its fixed point at 0
*/
bool
d_tests_dhash_splitmix(void)
{
    D_TEST_EXPECT(d_hash_splitmix64_finalize(UINT64_C(0x9e3779b97f4a7c15)) ==
                  UINT64_C(0xe220a8397b1dcdaf));
    D_TEST_EXPECT(d_hash_splitmix64_finalize(1u) ==
                  UINT64_C(0x5692161d100b05e5));
    D_TEST_EXPECT(d_hash_splitmix64_finalize(0u) == 0u);

    return true;
}

/*
d_tests_dhash_combine
  The combine.
  Tests the following:
  - known values worked out apart from this header
  - the order of seed and value matters
*/
bool
d_tests_dhash_combine(void)
{
    D_TEST_EXPECT(d_hash_combine64(0u,
                                   0u) ==
                  UINT64_C(0xd67411c46c86742d));
    D_TEST_EXPECT(d_hash_combine64(1u,
                                   2u) ==
                  UINT64_C(0x6bde3478c2a4c826));
    D_TEST_EXPECT(d_hash_combine64(UINT64_C(0xdeadbeef),
                                   42u) ==
                  UINT64_C(0x028fbebd46f7576d));
    D_TEST_EXPECT(d_hash_combine64(1u,
                                   2u) !=
                  d_hash_combine64(2u,
                                   1u));

    return true;
}

/*
d_tests_dhash_splitmix_next
  splitmix64's generator.
  Tests the following:
  - from a state of 0, the first three outputs of splitmix64's published
    sequence
  - the state advances by the golden step each call
*/
bool
d_tests_dhash_splitmix_next(void)
{
    uint64_t state = 0u;

    D_TEST_EXPECT(d_hash_splitmix64_next(&state) ==
                  UINT64_C(0xe220a8397b1dcdaf));
    D_TEST_EXPECT(state == UINT64_C(0x9e3779b97f4a7c15));
    D_TEST_EXPECT(d_hash_splitmix64_next(&state) ==
                  UINT64_C(0x6e789e6aa1b965f4));
    D_TEST_EXPECT(d_hash_splitmix64_next(&state) ==
                  UINT64_C(0x06c45d188009454f));

    return true;
}

/*
d_tests_dhash_fnv32
  FNV-1a 32 against its published values.
  Tests the following:
  - the basis is the empty text's digest
  - "a" and "foobar" give the digests FNV's authors publish
  - a run folded in two pieces gives the digest of the whole
  - a NULL text folds nothing
*/
bool
d_tests_dhash_fnv32(void)
{
    const uint32_t foo = d_hash_fnv1a32_text(D_HASH_FNV1A32_BASIS,
                                             "foo");

    D_TEST_EXPECT(d_hash_fnv1a32_text(D_HASH_FNV1A32_BASIS,
                                      "") == 0x811c9dc5u);
    D_TEST_EXPECT(d_hash_fnv1a32_text(D_HASH_FNV1A32_BASIS,
                                      "a") == 0xe40c292cu);
    D_TEST_EXPECT(d_hash_fnv1a32_text(D_HASH_FNV1A32_BASIS,
                                      "foobar") == 0xbf9cf968u);
    D_TEST_EXPECT(d_hash_fnv1a32_bytes(foo,
                                       "bar",
                                       3u) == 0xbf9cf968u);
    D_TEST_EXPECT(d_hash_fnv1a32_text(D_HASH_FNV1A32_BASIS,
                                      NULL) == D_HASH_FNV1A32_BASIS);

    return true;
}
