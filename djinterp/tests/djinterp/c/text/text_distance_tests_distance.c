/*******************************************************************************
* djinterp [text]                                 text_distance_tests_distance.c
*
* The text_distance suite: its one block. The sweep holds the band to a full
* table of the optimal string alignment distance, worked out here row by row
* with no band and no limit, then capped as the band caps it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_distance_tests_distance.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./text_distance_tests.h"  // corresponding header

// std
#include <string.h>  // memset, strlen
// djinterp
#include "../../../../inc/djinterp/c/text/text_distance.h"       // d_text_distance
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


// D_INTERNAL_DISTANCE_SWEEP_LENGTH
//   constant: the longest text the sweep draws.
#define D_INTERNAL_DISTANCE_SWEEP_LENGTH  9u

/**
 * @brief The distance between two terminated texts.
 *
 * @param[in] _a      one text.
 * @param[in] _b      the other.
 * @param[in] _flags  the flags.
 * @param[in] _limit  the limit.
 * @return d_text_distance's answer.
 */
static size_t
d_internal_between(
    const char* _a,
    const char* _b,
    unsigned    _flags,
    size_t      _limit
)
{
    return d_text_distance(_a,
                           strlen(_a),
                           _b,
                           strlen(_b),
                           _flags,
                           _limit);
}

/**
 * @brief The optimal string alignment distance by the full table.
 *
 * @param[in] _a         one text.
 * @param[in] _a_length  its length; at most the sweep's.
 * @param[in] _b         the other.
 * @param[in] _b_length  its length; at most the sweep's.
 * @param[in] _swap      whether a swap of neighbours counts one.
 * @return the distance.
 */
static size_t
d_internal_reference(
    const char* _a,
    size_t      _a_length,
    const char* _b,
    size_t      _b_length,
    bool        _swap
)
{
    size_t table[D_INTERNAL_DISTANCE_SWEEP_LENGTH + 1u]
                [D_INTERNAL_DISTANCE_SWEEP_LENGTH + 1u];

    // every cell of the table, first row and column the lengths
    for (size_t i = 0u; i <= _a_length; ++i)
    {
        // each column of the row
        for (size_t j = 0u; j <= _b_length; ++j)
        {
            // the first row and column
            if ( (i == 0u) ||
                 (j == 0u) )
            {
                table[i][j] = i + j;

                continue;
            }

            size_t best = table[i - 1u][j - 1u] +
                          ((_a[i - 1u] == _b[j - 1u]) ? 0u : 1u);

            best = (table[i - 1u][j] + 1u < best) ? table[i - 1u][j] + 1u
                                                  : best;
            best = (table[i][j - 1u] + 1u < best) ? table[i][j - 1u] + 1u
                                                  : best;

            // two neighbours swapped
            if ( (_swap)                     &&
                 (i > 1u)                    &&
                 (j > 1u)                    &&
                 (_a[i - 1u] == _b[j - 2u])  &&
                 (_a[i - 2u] == _b[j - 1u])  &&
                 (table[i - 2u][j - 2u] + 1u < best) )
            {
                best = table[i - 2u][j - 2u] + 1u;
            }

            table[i][j] = best;
        }
    }

    return table[_a_length][_b_length];
}

/*
d_tests_text_distance_known
  Known distances.
  Tests the following:
  - kitten to sitting is 3; a text to itself is 0; to the empty text, its
    length
  - a swap of neighbours is 1; ca to abc is 3, as optimal string alignment
    has it, where Damerau-Levenshtein's unrestricted distance has 2
  - a NULL text is the empty one
*/
bool
d_tests_text_distance_known(void)
{
    D_TEST_EXPECT(d_internal_between("kitten",
                                     "sitting",
                                     0u,
                                     (size_t)-1) == 3u);
    D_TEST_EXPECT(d_internal_between("name",
                                     "name",
                                     0u,
                                     8u) == 0u);
    D_TEST_EXPECT(d_internal_between("",
                                     "abc",
                                     0u,
                                     8u) == 3u);
    D_TEST_EXPECT(d_internal_between("",
                                     "",
                                     0u,
                                     8u) == 0u);
    D_TEST_EXPECT(d_internal_between("verbose",
                                     "verbsoe",
                                     0u,
                                     8u) == 1u);
    D_TEST_EXPECT(d_internal_between("ca",
                                     "abc",
                                     0u,
                                     8u) == 3u);
    D_TEST_EXPECT(d_text_distance(NULL,
                                  4u,
                                  "ab",
                                  2u,
                                  0u,
                                  8u) == 2u);

    return true;
}

/*
d_tests_text_distance_flags
  The flags.
  Tests the following:
  - ASCII case is folded where asked, and only where asked
  - underscores are left out of both texts where asked
  - a swap counts two where asked
*/
bool
d_tests_text_distance_flags(void)
{
    D_TEST_EXPECT(d_internal_between("Verbose",
                                     "vERBOSE",
                                     0u,
                                     8u) == 7u);
    D_TEST_EXPECT(d_internal_between("Verbose",
                                     "vERBOSE",
                                     D_TEXT_DISTANCE_FOLD_CASE,
                                     8u) == 0u);
    D_TEST_EXPECT(d_internal_between("dry_run",
                                     "dryrun",
                                     0u,
                                     8u) == 1u);
    D_TEST_EXPECT(d_internal_between("dry_run",
                                     "d_ryrun_",
                                     D_TEXT_DISTANCE_IGNORE_UNDERSCORE,
                                     8u) == 0u);
    D_TEST_EXPECT(d_internal_between("DRY_RUN",
                                     "dryrnu",
                                     D_TEXT_DISTANCE_IGNORE_UNDERSCORE |
                                     D_TEXT_DISTANCE_FOLD_CASE,
                                     8u) == 1u);
    D_TEST_EXPECT(d_internal_between("verbose",
                                     "verbsoe",
                                     D_TEXT_DISTANCE_NO_SWAP,
                                     8u) == 2u);

    return true;
}

/*
d_tests_text_distance_limit
  The limit.
  Tests the following:
  - a distance within the limit is given as it is
  - one past it is the limit plus one, at once for lengths too far apart
  - a limit of 0 tells only whether the texts are the same
*/
bool
d_tests_text_distance_limit(void)
{
    D_TEST_EXPECT(d_internal_between("kitten",
                                     "sitting",
                                     3u,
                                     3u) == 3u);
    D_TEST_EXPECT(d_internal_between("kitten",
                                     "sitting",
                                     0u,
                                     2u) == 3u);
    D_TEST_EXPECT(d_internal_between("a",
                                     "abcdefgh",
                                     0u,
                                     2u) == 3u);
    D_TEST_EXPECT(d_internal_between("same",
                                     "same",
                                     0u,
                                     0u) == 0u);
    D_TEST_EXPECT(d_internal_between("same",
                                     "sane",
                                     0u,
                                     0u) == 1u);

    return true;
}

/*
d_tests_text_distance_long
  A reach past the stack's band.
  Tests the following:
  - two texts of 300 bytes differing in every third byte are 100 apart,
    measured through a band on the heap
  - with underscores left out of texts past the stack's copy, likewise
*/
bool
d_tests_text_distance_long(void)
{
    char a[300];  // filled before it is read
    char b[300];  // filled before it is read
    char c[600];  // filled before it is read

    memset(a,
           'x',
           sizeof(a));
    memset(b,
           'x',
           sizeof(b));

    // every third byte different
    for (size_t at = 0u; at < sizeof(b); at += 3u)
    {
        b[at] = 'y';
    }

    // the same bytes with an underscore after each
    for (size_t at = 0u; at < sizeof(b); ++at)
    {
        c[2u * at]      = b[at];
        c[2u * at + 1u] = '_';
    }

    D_TEST_EXPECT(d_text_distance(a,
                                  sizeof(a),
                                  b,
                                  sizeof(b),
                                  0u,
                                  (size_t)-1) == 100u);
    D_TEST_EXPECT(d_text_distance(a,
                                  sizeof(a),
                                  c,
                                  sizeof(c),
                                  D_TEXT_DISTANCE_IGNORE_UNDERSCORE,
                                  (size_t)-1) == 100u);

    return true;
}

/*
d_tests_text_distance_sweep
  Random texts against a full table.
  Tests the following:
  - every pair of a sweep of short random texts over a small alphabet, at
    limits 0 to 4 and with no limit, under both swap rules, matches the full
    table, capped at the limit plus one
*/
bool
d_tests_text_distance_sweep(void)
{
    unsigned long state = 12345ul;
    bool          same  = true;

    // each pair of texts
    for (unsigned pair = 0u; pair < 4000u; ++pair)
    {
        // filled before it is read
        char         a[D_INTERNAL_DISTANCE_SWEEP_LENGTH];
        // filled before it is read
        char         b[D_INTERNAL_DISTANCE_SWEEP_LENGTH];
        const size_t a_length = (size_t)(pair % 10u) %
                                (D_INTERNAL_DISTANCE_SWEEP_LENGTH + 1u);
        const size_t b_length = (size_t)((pair / 10u) % 10u) %
                                (D_INTERNAL_DISTANCE_SWEEP_LENGTH + 1u);

        // three letters, so that repeats and swaps come up often
        for (size_t at = 0u; at < D_INTERNAL_DISTANCE_SWEEP_LENGTH; ++at)
        {
            state = (state * 1103515245ul) + 12345ul;
            a[at] = (char)('a' + ((state >> 16) % 3u));
            state = (state * 1103515245ul) + 12345ul;
            b[at] = (char)('a' + ((state >> 16) % 3u));
        }

        // both rules, and each limit
        for (unsigned rule = 0u; rule < 2u; ++rule)
        {
            const size_t full = d_internal_reference(a,
                                                     a_length,
                                                     b,
                                                     b_length,
                                                     (rule == 0u));

            // limits 0 to 4, then none
            for (size_t limit = 0u; limit <= 5u; ++limit)
            {
                const size_t cap  = (limit == 5u) ? (size_t)-1 : limit;
                const size_t want = (full > cap) ? (cap + 1u) : full;

                same = ( (same) &&
                         (d_text_distance(a,
                                          a_length,
                                          b,
                                          b_length,
                                          (rule == 0u)
                                          ? 0u
                                          : D_TEXT_DISTANCE_NO_SWAP,
                                          cap) == want) );
            }
        }
    }

    D_TEST_EXPECT(same);

    return true;
}
