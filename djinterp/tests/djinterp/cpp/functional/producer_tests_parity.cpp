/*******************************************************************************
* djinterp [functional]                                producer_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of producers, built through
*                           c/functional/producer.h and through producer.hpp's
*                           factories and adaptors, drained and compared value
*                           for value. Only the producers both faces have:
*                           range, iota, repeat_n, from_array (C++'s
*                           from_container), take_n and drop_n.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/producer_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "./producer_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/producer.h"  // the C kernel
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // intmax_t, INTMAX_*


NS_DJINTERP
NS_TESTING

namespace
{

    // c_drain
    //   helper: every value a C producer of intmax_t yields, up to a bound
    // far above any case here.
    std::vector<intmax_t>
    c_drain(
        struct dj_producer& _producer
    )
    {
        intmax_t    buffer[64];
        std::size_t n = d_producer_collect(&_producer,
                                           buffer,
                                           64);

        return std::vector<intmax_t>(buffer,
                                     buffer + n);
    }

    struct producer_parity_range
    {
        intmax_t m_start;
        intmax_t m_end;
        intmax_t m_step;
    };

    // ranges: ascending, descending, a step that overshoots, an empty one,
    // a step pointed away from the end, and steps that pass an intmax_t's own
    // ends, the longest there is among them (iota takes each row too, by 1)
    const producer_parity_range k_producer_ranges[] =
    {
        {   0,   5,  1 },
        {   5,   0, -1 },
        {   0,  10,  3 },
        {   3,   3,  1 },
        {   0,  -7, -2 },
        {  10,   0,  3 },
        { INTMAX_MAX - 4, INTMAX_MAX, 3 },
        { INTMAX_MIN + 4, INTMAX_MIN, -3 },
        { INTMAX_MAX - 4, INTMAX_MAX, INTMAX_MAX },
        { INTMAX_MAX, INTMAX_MIN, INTMAX_MIN },
    };

}   // namespace

/*
test_parity_c_kernel
  Each producer built and drained on both faces.
  Tests the following:
  - range: every row (ascending, descending, overshooting, empty, pointed
    away, up to an intmax_t's ends) yields the same values
  - iota: the same as range with a step of 1
  - repeat_n: the value n times, n = 0 included
  - from_array against from_container: the same elements in order
  - take_n and drop_n over a range: the same prefix and suffix, past the
    end included
*/
bool
test_parity_c_kernel()
{
    bool verdict = true;

    for (std::size_t i = 0;
         i < sizeof(k_producer_ranges) / sizeof(k_producer_ranges[0]);
         ++i)
    {
        const producer_parity_range& r = k_producer_ranges[i];
        struct dj_producer_range_state st;  // filled before it is read
        struct dj_producer             p = d_producer_range(&st,
                                                            r.m_start,
                                                            r.m_end,
                                                            r.m_step);

        D_PRODUCER_CHECK(c_drain(p) ==
                         range(r.m_start,
                               r.m_end,
                               r.m_step).collect());

        p = d_producer_iota(&st,
                            r.m_start,
                            r.m_end);
        D_PRODUCER_CHECK(c_drain(p) == iota(r.m_start,
                                            r.m_end).collect());
    }

    // repeat_n
    for (std::size_t n = 0; n < 4; ++n)
    {
        const intmax_t                  v = 7;
        struct dj_producer_repeat_state st;  // filled before it is read
        struct dj_producer              p = d_producer_repeat_n(&st,
                                                                &v,
                                                                sizeof(v),
                                                                n);

        D_PRODUCER_CHECK(c_drain(p) == repeat_n(v,
                                                n).collect());
    }

    // from_array against from_container
    {
        const intmax_t                 a[] = { 4, -1, 9, 0, 2 };
        std::vector<intmax_t>          v(a,
                                         a + 5);
        struct dj_producer_array_state st;  // filled before it is read
        struct dj_producer             p = d_producer_from_array(&st,
                                                                 a,
                                                                 5,
                                                                 sizeof(a[0]));

        D_PRODUCER_CHECK(c_drain(p) == from_container(v).collect());
    }

    // take_n and drop_n over range(0, 6)
    for (std::size_t n = 0; n <= 8; n += 2)
    {
        struct dj_producer_range_state inner_state;  // filled before it is read
        struct dj_producer_take_state  take_state;   // filled before it is read
        struct dj_producer_drop_state  drop_state;   // filled before it is read

        struct dj_producer inner = d_producer_range(&inner_state,
                                                    0,
                                                    6,
                                                    1);
        struct dj_producer p = d_producer_take_n(&take_state,
                                                 &inner,
                                                 n);
        D_PRODUCER_CHECK(c_drain(p) ==
                         take_n(range<intmax_t>(0,
                                                6),
                                n).collect());

        inner = d_producer_range(&inner_state,
                                 0,
                                 6,
                                 1);
        p     = d_producer_drop_n(&drop_state,
                                  &inner,
                                  n);
        D_PRODUCER_CHECK(c_drain(p) ==
                         drop_n(range<intmax_t>(0,
                                                6),
                                n).collect());
    }

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
