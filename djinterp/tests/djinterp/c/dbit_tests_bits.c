/*******************************************************************************
* djinterp [core]                                              dbit_tests_bits.c
*
* The dbit suite: every block. Each test checks one tier, the one the build
* chose; the leaf builds the suite at both.
*
*
* requires:  C17
* path:      /tests/djinterp/c/dbit_tests_bits.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dbit_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp, memset
// djinterp
#include "../../../inc/djinterp/c/dbit.h"                     // d_bit_*
#include "../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


/*
d_tests_dbit_count_ones
  Counting set bits.
  Tests the following:
  - 0 has none, 1 has one, and every bit set gives the width
  - alternating bits give half the width
  - each bit alone gives one, and a value's count is its two halves' sum
*/
bool
d_tests_dbit_count_ones(void)
{
    D_TEST_EXPECT(d_bit_count_ones32(0u) == 0u);
    D_TEST_EXPECT(d_bit_count_ones32(1u) == 1u);
    D_TEST_EXPECT(d_bit_count_ones32(0xFFFFFFFFu) == 32u);
    D_TEST_EXPECT(d_bit_count_ones32(0xAAAAAAAAu) == 16u);
    D_TEST_EXPECT(d_bit_count_ones64(0u) == 0u);
    D_TEST_EXPECT(d_bit_count_ones64(UINT64_C(0xFFFFFFFFFFFFFFFF)) == 64u);
    D_TEST_EXPECT(d_bit_count_ones64(UINT64_C(0x5555555555555555)) == 32u);
    D_TEST_EXPECT(d_bit_count_ones64(UINT64_C(0x8000000000000001)) == 2u);

    // each bit on its own
    for (unsigned int bit = 0u; bit < 64u; ++bit)
    {
        D_TEST_EXPECT(d_bit_count_ones64((uint64_t)1u << bit) == 1u);
    }

    D_TEST_EXPECT(d_bit_count_ones64(UINT64_C(0x0123456789ABCDEF)) ==
                  (d_bit_count_ones32(0x01234567u) +
                   d_bit_count_ones32(0x89ABCDEFu)));

    return true;
}

/*
d_tests_dbit_trailing_zeros
  Counting trailing zeros.
  Tests the following:
  - each bit alone gives its index, and so it does with every bit above set
  - 0 gives the width: 32 or 64
*/
bool
d_tests_dbit_trailing_zeros(void)
{
    D_TEST_EXPECT(d_bit_trailing_zeros32(0u) == 32u);
    D_TEST_EXPECT(d_bit_trailing_zeros64(0u) == 64u);

    // each bit on its own, and with every bit above it set
    for (unsigned int bit = 0u; bit < 64u; ++bit)
    {
        const uint64_t alone = (uint64_t)1u << bit;

        D_TEST_EXPECT(d_bit_trailing_zeros64(alone) == bit);
        D_TEST_EXPECT(d_bit_trailing_zeros64(~(alone - 1u)) == bit);
    }

    // each bit of a 32-bit value
    for (unsigned int bit = 0u; bit < 32u; ++bit)
    {
        D_TEST_EXPECT(d_bit_trailing_zeros32((uint32_t)1u << bit) == bit);
    }

    return true;
}

/*
d_tests_dbit_little_endian
  Little-endian loads and stores.
  Tests the following:
  - 16, 32 and 64 bits read least significant byte first
  - each store writes the bytes its load reads, and touches no others
*/
bool
d_tests_dbit_little_endian(void)
{
    const unsigned char bytes[8] = { 0x01u, 0x02u, 0x03u, 0x04u,
                                     0x05u, 0x06u, 0x07u, 0x08u };
    unsigned char       out[10];

    D_TEST_EXPECT(d_load_le16(bytes) == 0x0201u);
    D_TEST_EXPECT(d_load_le32(bytes) == 0x04030201u);
    D_TEST_EXPECT(d_load_le64(bytes) == UINT64_C(0x0807060504030201));

    memset(out,
           0xEE,
           sizeof(out));
    d_store_le64(out + 1,
                 UINT64_C(0x0807060504030201));
    D_TEST_EXPECT(memcmp(out + 1,
                         bytes,
                         8u) == 0);
    D_TEST_EXPECT( (out[0] == 0xEEu) &&
                   (out[9] == 0xEEu) );
    d_store_le32(out,
                 0x04030201u);
    D_TEST_EXPECT(memcmp(out,
                         bytes,
                         4u) == 0);
    d_store_le16(out,
                 0xBEEFu);
    D_TEST_EXPECT( (out[0] == 0xEFu)  &&
                   (out[1] == 0xBEu)  &&
                   (out[2] == 0x03u) );

    return true;
}

/*
d_tests_dbit_big_endian
  Big-endian loads and stores.
  Tests the following:
  - 16, 32 and 64 bits read most significant byte first
  - each store writes the bytes its load reads
*/
bool
d_tests_dbit_big_endian(void)
{
    const unsigned char bytes[8] = { 0x01u, 0x02u, 0x03u, 0x04u,
                                     0x05u, 0x06u, 0x07u, 0x08u };
    unsigned char       out[8];

    D_TEST_EXPECT(d_load_be16(bytes) == 0x0102u);
    D_TEST_EXPECT(d_load_be32(bytes) == 0x01020304u);
    D_TEST_EXPECT(d_load_be64(bytes) == UINT64_C(0x0102030405060708));

    d_store_be64(out,
                 UINT64_C(0x0102030405060708));
    D_TEST_EXPECT(memcmp(out,
                         bytes,
                         8u) == 0);
    d_store_be32(out,
                 0xA1B2C3D4u);
    D_TEST_EXPECT(d_load_be32(out) == 0xA1B2C3D4u);
    d_store_be16(out,
                 0xBEEFu);
    D_TEST_EXPECT( (out[0] == 0xBEu) &&
                   (out[1] == 0xEFu) );

    return true;
}

/*
d_tests_dbit_unaligned
  Loads and stores at an odd address.
  Tests the following:
  - a field one byte past an aligned address writes and reads back whole, in
    both orders
*/
bool
d_tests_dbit_unaligned(void)
{
    uint64_t       words[3] = { 0u, 0u, 0u };
    unsigned char* odd      = (unsigned char*)words + 1;

    d_store_le64(odd,
                 UINT64_C(0xFEDCBA9876543210));
    D_TEST_EXPECT(d_load_le64(odd) == UINT64_C(0xFEDCBA9876543210));
    d_store_be32(odd + 3,
                 0x89ABCDEFu);
    D_TEST_EXPECT(d_load_be32(odd + 3) == 0x89ABCDEFu);
    d_store_le16(odd + 9,
                 0x1234u);
    D_TEST_EXPECT(d_load_le16(odd + 9) == 0x1234u);

    return true;
}
