/*******************************************************************************
* djinterp [functional]                               semigroup_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of pairs, combined by c/functional's
*                           semigroups (d_mappend, through the stock monoids'
*                           semigroups) and by semigroup.hpp's mappend over the
*                           newtypes that name the same operations, compared
*                           answer for answer: sum, product, min and max over
*                           intmax_t, and all and any over bool. C's first and
*                           last have no C++ counterpart and are not here.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/semigroup_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./semigroup_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/cpp/functional/monoid.hpp"  // DSum, DProduct
#include "../../../../inc/djinterp/c/functional/monoid.h"      // the C kernel
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // intmax_t,
                                                           // INTMAX_MAX,
                                                           // INTMAX_MIN


NS_DJINTERP
NS_TESTING

namespace
{

    struct semigroup_parity_pair
    {
        intmax_t m_left;
        intmax_t m_right;
    };

    const semigroup_parity_pair k_semigroup_pairs[] =
    {
        {  3,   4 },
        { -5,   2 },
        {  0,   9 },
        {  7,   7 },
        { -8,  -3 },
        {  INTMAX_MAX,  0 },
        {  INTMAX_MIN, -0 },
    };

    const std::size_t k_semigroup_pair_count =
        sizeof(k_semigroup_pairs) / sizeof(k_semigroup_pairs[0]);

    // c_combine
    //   helper: one combine through a C semigroup over intmax_t.
    intmax_t
    c_combine(
        const struct dj_monoid& _monoid,
        intmax_t                _left,
        intmax_t                _right
    )
    {
        intmax_t out = 0;

        (void)d_mappend(&_monoid.semigroup,
                        &out,
                        &_left,
                        &_right);

        return out;
    }

    // c_combine_bool
    //   function: the C face's combination of two bools.
    bool
    c_combine_bool(
        const struct dj_monoid& _monoid,
        bool                    _left,
        bool                    _right
    )
    {
        bool out = !( (_left) &&
                      (_right) );

        (void)d_mappend(&_monoid.semigroup,
                        &out,
                        &_left,
                        &_right);

        return out;
    }

}   // namespace

/*
test_parity_c_kernel
  Each pair combined on both faces.
  Tests the following:
  - sum and product agree where neither overflows (the pairs that would
    are left to min and max)
  - min and max agree on every pair, the extremes included
  - all and any agree on every pair of booleans
  - each C combine reports success
*/
bool
test_parity_c_kernel()
{
    bool ok = true;

    const struct dj_monoid c_sum     = d_monoid_sum_intmax();
    const struct dj_monoid c_product = d_monoid_product_intmax();
    const struct dj_monoid c_min     = d_monoid_min_intmax();
    const struct dj_monoid c_max     = d_monoid_max_intmax();
    const struct dj_monoid c_all     = d_monoid_all();
    const struct dj_monoid c_any     = d_monoid_any();

    for (std::size_t i = 0; i < k_semigroup_pair_count; ++i)
    {
        const intmax_t l = k_semigroup_pairs[i].m_left;
        const intmax_t r = k_semigroup_pairs[i].m_right;
        const bool          small = ( (l > -1000)  &&
                                      (l < 1000)   &&
                                      (r > -1000)  &&
                                      (r < 1000) );
        intmax_t       out = 0;

        ok = ( (ok) &&
               (d_mappend(&c_sum.semigroup,
                          &out,
                          &l,
                          &r)) );

        if (small)
        {
            ok = ( (ok) &&
                   (c_combine(c_sum,
                              l,
                              r) ==
                    mappend(DSum<intmax_t>(l),
                            DSum<intmax_t>(r)).m_value) );
            ok = ( (ok) &&
                   (c_combine(c_product,
                              l,
                              r) ==
                    mappend(DProduct<intmax_t>(l),
                            DProduct<intmax_t>(r)).m_value) );
        }

        ok = ( (ok) &&
               (c_combine(c_min,
                          l,
                          r) ==
                mappend(DMin<intmax_t>(l),
                        DMin<intmax_t>(r)).m_value) );
        ok = ( (ok) &&
               (c_combine(c_max,
                          l,
                          r) ==
                mappend(DMax<intmax_t>(l),
                        DMax<intmax_t>(r)).m_value) );
    }

    for (int a = 0; a < 2; ++a)
    {
        for (int b = 0; b < 2; ++b)
        {
            const bool l = (a != 0);
            const bool r = (b != 0);

            ok = ( (ok) &&
                   (c_combine_bool(c_all,
                                   l,
                                   r) ==
                    mappend(DAll(l),
                            DAll(r)).m_value) );
            ok = ( (ok) &&
                   (c_combine_bool(c_any,
                                   l,
                                   r) ==
                    mappend(DAny(l),
                            DAny(r)).m_value) );
        }
    }

    return ok;
}

NS_END  // testing
NS_END  // djinterp
