/*******************************************************************************
* djinterp [utility]                                       swap_tests_exchange.c
*
* The swap suite: the exchange, held to one made a byte at a time.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/swap_tests_exchange.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/
#include "./swap_tests.h"  // corresponding header

// std
#include <string.h>  // memcmp
// djinterp
#include "../../../../inc/djinterp/c/util/swap.h"                // d_memswap
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_TESTS_SWAP_ROOM
//   constant: the bytes each side of an exchange has: the largest size tried,
// the offsets it is tried at, and some to spare after them.
#define D_TESTS_SWAP_ROOM   256u

/*
d_tests_swap_sizes
  Tests the following:
  - at every size from 0 to 200, and so at the two whole widths, at a block of
    64 and at two with a tail, each object ends with the other's bytes
  - it does so at any pair of alignments, and no byte beside either changes
*/
bool
d_tests_swap_sizes(void)
{
    unsigned char left[D_TESTS_SWAP_ROOM]        = {0};
    unsigned char right[D_TESTS_SWAP_ROOM]       = {0};
    unsigned char left_after[D_TESTS_SWAP_ROOM]  = {0};
    unsigned char right_after[D_TESTS_SWAP_ROOM] = {0};

    for (size_t size = 0u; size <= 200u; ++size)
    {
        // eight pairs of alignments, the two apart in all but the first
        for (size_t at = 0u; at < 8u; ++at)
        {
            const size_t other = (at * 3u) % 8u;

            // bytes of each side's own, and what they should come to
            for (size_t i = 0u; i < D_TESTS_SWAP_ROOM; ++i)
            {
                left[i]        = (unsigned char)((i * 7u) + size);
                right[i]       = (unsigned char)((i * 13u) + at + 101u);
                left_after[i]  = left[i];
                right_after[i] = right[i];
            }

            for (size_t i = 0u; i < size; ++i)
            {
                left_after[at + i]     = right[other + i];
                right_after[other + i] = left[at + i];
            }

            d_memswap(left + at,
                      right + other,
                      size);

            D_TEST_REQUIRE(memcmp(left,
                                  left_after,
                                  D_TESTS_SWAP_ROOM) == 0);
            D_TEST_REQUIRE(memcmp(right,
                                  right_after,
                                  D_TESTS_SWAP_ROOM) == 0);
        }
    }

    return true;
}

/*
d_tests_swap_nothing
  Tests the following:
  - a NULL object, either of the two or both, leaves the other as it was
  - no bytes leaves both as they were
  - an object exchanged with itself is as it was
*/
bool
d_tests_swap_nothing(void)
{
    unsigned char left[]  = { 1u, 2u, 3u, 4u };
    unsigned char right[] = { 5u, 6u, 7u, 8u };

    d_memswap(NULL,
              right,
              sizeof(right));
    d_memswap(left,
              NULL,
              sizeof(left));
    d_memswap(NULL,
              NULL,
              sizeof(left));
    d_memswap(left,
              right,
              0u);
    d_memswap(left,
              left,
              sizeof(left));

    D_TEST_EXPECT( (left[0] == 1u)  &&
                   (left[1] == 2u)  &&
                   (left[2] == 3u)  &&
                   (left[3] == 4u) );
    D_TEST_EXPECT( (right[0] == 5u)  &&
                   (right[1] == 6u)  &&
                   (right[2] == 7u)  &&
                   (right[3] == 8u) );

    return true;
}
