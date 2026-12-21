/*******************************************************************************
* djinterp [core]                                               t_dckdint_wide.c
*
*   The checked-arithmetic kit's harness for its wider types (c/dckdint.h):
* d_ckd_add_u64, d_ckd_sub_u64 and d_ckd_mul_u64, their intmax_t kin, and the
* saturating d_sat_add_u64, d_sat_sub_u64 and d_sat_mul_u64, against a table
* of edge cases and a sweep of random operands. Each is held to a reference
* that works out the exact result as a sign and a magnitude in two halves, so
* that it never relies on the arithmetic under test. A standalone program, as
* t_dckdint.c is: it prints a line per failed check, ends with "N checks, M
* failed", and exits 0 only when nothing failed.
*   It compiles as C (C99 to C23) and as C++ (C++98 to C++26), and runs at
* whichever tier the build reaches; check_ckd.sh builds it at all three, as it
* builds t_dckdint.c.
*
*
* requires:  C99 <--> C23
* path:      /tests/unintegrated/c/t_dckdint_wide.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>  // printf
// djinterp
#include "../../../inc/djinterp/c/dckdint.h"  // d_ckd_*_u64, d_ckd_*_imax


// D_TESTS_WIDE_SWEEP
//   constant: the random operand pairs the sweep tries, per type.
#define D_TESTS_WIDE_SWEEP    200000u

// dj_tests_wide_checks
//   variable: the checks made.
static unsigned long dj_tests_wide_checks = 0u;

// dj_tests_wide_failed
//   variable: the checks that failed.
static unsigned long dj_tests_wide_failed = 0u;

/**
 * @brief Counts one check, and reports it where it failed.
 *
 * @param[in] _passed     whether it passed.
 * @param[in] _operation  the operation's name.
 * @param[in] _line       the line that made the check.
 */
static void
d_internal_expect(
    bool        _passed,
    const char* _operation,
    int         _line
)
{
    ++dj_tests_wide_checks;

    // a failed check is printed with its place
    if (!_passed)
    {
        ++dj_tests_wide_failed;
        printf("FAIL line %d: %s\n",
               _line,
               _operation);
    }

    return;
}

/**
 * @brief The exact product of two magnitudes, in two words.
 *
 * @param[in]  _a     the first magnitude.
 * @param[in]  _b     the second magnitude.
 * @param[out] _high  receives the word above the low one.
 * @return the low word.
 *
 * Works in halves of a uintmax_t, whose partial products each fit, so that it
 * shares nothing with the code under test.
 */
static uintmax_t
d_internal_ref_mul(
    uintmax_t  _a,
    uintmax_t  _b,
    uintmax_t* _high
)
{
    const unsigned  half = (unsigned)(sizeof(uintmax_t) * 4u);
    const uintmax_t mask = (((uintmax_t)1u) << half) - 1u;
    const uintmax_t ll   = (_a & mask) * (_b & mask);
    const uintmax_t lh   = (_a & mask) * (_b >> half);
    const uintmax_t hl   = (_a >> half) * (_b & mask);
    const uintmax_t hh   = (_a >> half) * (_b >> half);
    const uintmax_t mid  = (ll >> half) + (lh & mask) + (hl & mask);

    *_high = hh + (lh >> half) + (hl >> half) + (mid >> half);

    return (ll & mask) | ((mid & mask) << half);
}

/**
 * @brief Checks the three unsigned 64-bit operations on one pair.
 *
 * @param[in] _a     the first operand.
 * @param[in] _b     the second operand.
 * @param[in] _line  the line that asked.
 */
static void
d_internal_case_u64(
    uint64_t _a,
    uint64_t _b,
    int      _line
)
{
    uint64_t  got     = 0u;
    uintmax_t high    = 0u;
    const uintmax_t low = d_internal_ref_mul((uintmax_t)_a,
                                             (uintmax_t)_b,
                                             &high);
    const bool      over = ( (high != 0u) ||
                             (low > (uintmax_t)(uint64_t)-1) );

    d_internal_expect( (d_ckd_add_u64(&got,
                                      _a,
                                      _b) == ((uint64_t)(_a + _b) < _a))  &&
                       (got == (uint64_t)(_a + _b)),
                       "d_ckd_add_u64",
                       _line);
    d_internal_expect( (d_ckd_sub_u64(&got,
                                      _a,
                                      _b) == (_b > _a))  &&
                       (got == (uint64_t)(_a - _b)),
                       "d_ckd_sub_u64",
                       _line);
    d_internal_expect( (d_ckd_mul_u64(&got,
                                      _a,
                                      _b) == over)  &&
                       (got == (uint64_t)low),
                       "d_ckd_mul_u64",
                       _line);
    d_internal_expect(d_sat_add_u64(_a,
                                    _b) ==
                      (((uint64_t)(_a + _b) < _a)
                       ? (uint64_t)-1
                       : (uint64_t)(_a + _b)),
                      "d_sat_add_u64",
                      _line);
    d_internal_expect(d_sat_sub_u64(_a,
                                    _b) ==
                      ((_b > _a) ? 0u : (uint64_t)(_a - _b)),
                      "d_sat_sub_u64",
                      _line);
    d_internal_expect(d_sat_mul_u64(_a,
                                    _b) ==
                      ((over) ? (uint64_t)-1 : (uint64_t)low),
                      "d_sat_mul_u64",
                      _line);

    return;
}

#if defined(INTMAX_MAX)

/**
 * @brief An intmax_t's magnitude, INTMAX_MIN's included.
 *
 * @param[in] _value  the value.
 * @return its distance from 0, as a uintmax_t.
 */
static uintmax_t
d_internal_magnitude(
    intmax_t _value
)
{
    return (_value < 0)
           ? ((uintmax_t)0u - (uintmax_t)_value)
           : (uintmax_t)_value;
}

/**
 * @brief Whether a sign and a magnitude in two words fit an intmax_t.
 *
 * @param[in] _negative  whether the value is below 0.
 * @param[in] _high      the magnitude's high word.
 * @param[in] _low       its low word.
 * @return true when it does.
 */
static bool
d_internal_fits(
    bool      _negative,
    uintmax_t _high,
    uintmax_t _low
)
{
    const uintmax_t most = (uintmax_t)INTMAX_MAX + ((_negative) ? 1u : 0u);

    return ( (_high == 0u) &&
             (_low <= most) );
}

/**
 * @brief Checks the three signed operations on one pair.
 *
 * @param[in] _a     the first operand.
 * @param[in] _b     the second operand.
 * @param[in] _line  the line that asked.
 */
static void
d_internal_case_imax(
    intmax_t _a,
    intmax_t _b,
    int      _line
)
{
    const uintmax_t a_size = d_internal_magnitude(_a);
    const uintmax_t b_size = d_internal_magnitude(_b);
    const bool      same   = ( (_a < 0) == (_b < 0) );
    uintmax_t       high   = 0u;
    const uintmax_t low    = d_internal_ref_mul(a_size,
                                                b_size,
                                                &high);
    const uintmax_t total  = a_size + b_size;
    const bool      add_ok = ( (!same) ||
                               ( (total >= a_size) &&
                                 (d_internal_fits(_a < 0,
                                                  0u,
                                                  total)) ) );
    const bool      zero   = ( (high == 0u) &&
                               (low == 0u) );
    const bool      mul_ok = d_internal_fits( (!same) &&
                                              (!zero),
                                              high,
                                              low);
    intmax_t        got    = 0;

    d_internal_expect( (d_ckd_add_imax(&got,
                                       _a,
                                       _b) == !add_ok)  &&
                       (got == (intmax_t)((uintmax_t)_a + (uintmax_t)_b)),
                       "d_ckd_add_imax",
                       _line);
    d_internal_expect(d_ckd_mul_imax(&got,
                                     _a,
                                     _b) == !mul_ok,
                      "d_ckd_mul_imax",
                      _line);
    d_internal_expect(got == (intmax_t)((uintmax_t)_a * (uintmax_t)_b),
                      "d_ckd_mul_imax's value",
                      _line);

    // the difference is the sum with the subtrahend's sign turned, where it
    // can be
    if (_b != INTMAX_MIN)
    {
        const bool sub_wraps = d_ckd_add_imax(&got,
                                              _a,
                                              -_b);

        d_internal_expect(d_ckd_sub_imax(&got,
                                         _a,
                                         _b) == sub_wraps,
                          "d_ckd_sub_imax",
                          _line);
    }
    else
    {
        d_internal_expect(d_ckd_sub_imax(&got,
                                         _a,
                                         _b) == (_a >= 0),
                          "d_ckd_sub_imax at INTMAX_MIN",
                          _line);
    }

    return;
}

#endif  // INTMAX_MAX

/**
 * @brief The next of a sequence of operands, drawn toward the edges.
 *
 * @param[in,out] _state  xorshift's state.
 * @return the next operand: a quarter of them shifted down to a random width,
 *         so small values come up as often as large ones.
 */
static uint64_t
d_internal_next(
    uint64_t* _state
)
{
    uint64_t x = *_state;

    x      ^= x << 13;
    x      ^= x >> 7;
    x      ^= x << 17;
    *_state = x;

    // a quarter shifted down
    if ((x & 3u) == 0u)
    {
        return x >> (unsigned)((x >> 2) % 64u);
    }

    return x;
}

/**
 * @brief Checks every pair of a table of edges, then a sweep of random pairs.
 */
static void
d_internal_run(void)
{
    const uint64_t max      = (uint64_t)-1;
    const uint64_t edges[]  = { 0u, 1u, 2u, 3u, 255u, 256u, 0xFFFFFFFFu,
                                (uint64_t)0xFFFFFFFFu + 1u, max / 2u,
                                max / 2u + 1u, max / 3u, max - 1u, max };
    uint64_t       state    = (uint64_t)0x9E3779B9u << 16;

    // every pair of edges, unsigned
    for (size_t i = 0u; i < D_ARRAY_COUNT(edges); ++i)
    {
        // against each edge
        for (size_t j = 0u; j < D_ARRAY_COUNT(edges); ++j)
        {
            d_internal_case_u64(edges[i],
                                edges[j],
                                __LINE__);
        }
    }

#if defined(INTMAX_MAX)
    {
        const intmax_t signs[] = { 0, 1, -1, 2, -2, 3, -3, INTMAX_MAX,
                                   INTMAX_MIN, INTMAX_MAX / 2,
                                   INTMAX_MIN / 2, INTMAX_MAX - 1,
                                   INTMAX_MIN + 1, INTMAX_MIN / 3 - 1 };

        // every pair of edges, signed
        for (size_t i = 0u; i < D_ARRAY_COUNT(signs); ++i)
        {
            // against each edge
            for (size_t j = 0u; j < D_ARRAY_COUNT(signs); ++j)
            {
                d_internal_case_imax(signs[i],
                                     signs[j],
                                     __LINE__);
            }
        }
    }
#endif  // INTMAX_MAX

    // random pairs, both types
    for (unsigned long n = 0u; n < D_TESTS_WIDE_SWEEP; ++n)
    {
        const uint64_t a = d_internal_next(&state);
        const uint64_t b = d_internal_next(&state);

        d_internal_case_u64(a,
                            b,
                            __LINE__);
#if defined(INTMAX_MAX)
        d_internal_case_imax((intmax_t)a,
                             (intmax_t)b,
                             __LINE__);
#endif  // INTMAX_MAX
    }

    return;
}

/*
main
  The harness: the tier, the edges and the sweep, then the count.
*/
int
main(void)
{
    printf("dckdint wide: tier %d\n",
           (int)D_CKD_TIER);
    d_internal_run();
    printf("dckdint wide: %lu checks, %lu failed\n",
           dj_tests_wide_checks,
           dj_tests_wide_failed);

    return (dj_tests_wide_failed == 0u) ? 0 : 1;
}
