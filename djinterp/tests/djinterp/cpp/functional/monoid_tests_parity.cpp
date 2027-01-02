/*******************************************************************************
* djinterp [functional]                                  monoid_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of arrays, folded by
*   c/functional/monoid.h's
*                           stock monoids (d_mempty, d_mconcat) and by
*                           monoid.hpp's newtypes (mempty, mconcat), compared
*                           answer for answer: sum, product, min and max over
*                           intmax_t and double, and all and any over bool.
*                           The empty array is a case: both faces answer the
*                           identity.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/monoid_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "./monoid_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/monoid.h"  // the C kernel
// re_std
#include "../../../../inc/re_std/cpp/cstdint/cstdint.hpp"  // intmax_t


NS_DJINTERP
NS_TESTING

namespace
{

    // the arrays: each run through every instance, its prefixes too, so the
    // empty array and a single element are cases of their own
    const intmax_t k_monoid_ints[]    = { 3, -2, 7, 0, 5, -9 };
    const double        k_monoid_doubles[] = { 1.5, -2.25, 4.0, 0.5, -1.0 };
    const bool          k_monoid_bools[]   = { true, true, false, true };

    // cpp_mconcat
    //   function: the C++ face's fold of the same elements, each in its
    // newtype.
    template<typename Newtype,
             typename Value>
    Value
    cpp_mconcat(
        const Value* _elements,
        std::size_t  _count
    )
    {
        std::vector<Newtype> wrapped;

        for (std::size_t i = 0; i < _count; ++i)
        {
            wrapped.push_back(Newtype(_elements[i]));
        }

        return mconcat(wrapped).m_value;
    }

    // c_mconcat
    //   function: the C face's fold; whether it gave one is told apart from the
    // value.
    template<typename Value>
    Value
    c_mconcat(
        const struct dj_monoid& _monoid,
        const Value*            _elements,
        std::size_t             _count,
        bool&                   _ok
    )
    {
        Value out = Value();

        _ok = ( (_ok) &&
                (d_mconcat(&_monoid,
                           _elements,
                           _count,
                           &out)) );

        return out;
    }

    // c_mempty
    //   function: the C face's identity; whether it gave one is told apart from
    // the value.
    template<typename Value>
    Value
    c_mempty(
        const struct dj_monoid& _monoid,
        bool&                   _ok
    )
    {
        Value out = Value();

        _ok = ( (_ok) &&
                (d_mempty(&_monoid,
                          &out)) );

        return out;
    }

}   // namespace

/*
test_parity_c_kernel
  Every prefix of each array folded on both faces.
  Tests the following:
  - mempty: each instance's identity alike (0, 1, the largest and the
    smallest value, true and false)
  - mconcat: every prefix, the empty one included, alike for sum, product,
    min and max over intmax_t and double, and all and any over bool
  - each C call reports success
*/
bool
test_parity_c_kernel()
{
    bool ok = true;

    const struct dj_monoid sum_i  = d_monoid_sum_intmax();
    const struct dj_monoid prod_i = d_monoid_product_intmax();
    const struct dj_monoid min_i  = d_monoid_min_intmax();
    const struct dj_monoid max_i  = d_monoid_max_intmax();
    const struct dj_monoid sum_d  = d_monoid_sum_double();
    const struct dj_monoid prod_d = d_monoid_product_double();
    const struct dj_monoid min_d  = d_monoid_min_double();
    const struct dj_monoid max_d  = d_monoid_max_double();
    const struct dj_monoid all_b  = d_monoid_all();
    const struct dj_monoid any_b  = d_monoid_any();

    // mempty
    ok = ( (ok) &&
           (c_mempty<intmax_t>(sum_i,
                               ok)  == mempty<DSum<intmax_t> >().m_value) );
    ok =
        ( (ok) &&
          (c_mempty<intmax_t>(prod_i,
                              ok) == mempty<DProduct<intmax_t> >().m_value) );
    ok = ( (ok) &&
           (c_mempty<intmax_t>(min_i,
                               ok)  == mempty<DMin<intmax_t> >().m_value) );
    ok = ( (ok) &&
           (c_mempty<intmax_t>(max_i,
                               ok)  == mempty<DMax<intmax_t> >().m_value) );
    ok =
        ( (ok) &&
          (c_mempty<double>(sum_d,
                            ok)         == mempty<DSum<double> >().m_value) );
    ok =
        ( (ok) &&
          (c_mempty<double>(
               prod_d,
               ok)        == mempty<DProduct<double> >().m_value) );
    ok =
        ( (ok) &&
          (c_mempty<double>(min_d,
                            ok)         == mempty<DMin<double> >().m_value) );
    ok =
        ( (ok) &&
          (c_mempty<double>(max_d,
                            ok)         == mempty<DMax<double> >().m_value) );
    ok = ( (ok) &&
           (c_mempty<bool>(all_b,
                           ok)           == mempty<DAll>().m_value) );
    ok = ( (ok) &&
           (c_mempty<bool>(any_b,
                           ok)           == mempty<DAny>().m_value) );

    // mconcat, over every prefix
    for (std::size_t n = 0;
         n <=
         (sizeof(k_monoid_ints) / sizeof(k_monoid_ints[0]));
         ++n)
    {
        ok = ( (ok) &&
               (c_mconcat(sum_i,
                          k_monoid_ints,
                          n,
                          ok)  == cpp_mconcat<DSum<intmax_t> >(k_monoid_ints,
                                                               n)) );
        ok = ( (ok) &&
               (c_mconcat(prod_i,
                          k_monoid_ints,
                          n,
                          ok) ==
                cpp_mconcat<DProduct<intmax_t> >(k_monoid_ints,
                                                 n)) );
        ok = ( (ok) &&
               (c_mconcat(min_i,
                          k_monoid_ints,
                          n,
                          ok)  == cpp_mconcat<DMin<intmax_t> >(k_monoid_ints,
                                                               n)) );
        ok = ( (ok) &&
               (c_mconcat(max_i,
                          k_monoid_ints,
                          n,
                          ok)  == cpp_mconcat<DMax<intmax_t> >(k_monoid_ints,
                                                               n)) );
    }

    for (std::size_t n = 0;
         n <=
         (sizeof(k_monoid_doubles) / sizeof(k_monoid_doubles[0]));
         ++n)
    {
        ok = ( (ok) &&
               (close_enough(c_mconcat(sum_d,
                                       k_monoid_doubles,
                                       n,
                                       ok),
                             cpp_mconcat<DSum<double> >(k_monoid_doubles,
                                                        n),
                             1e-12)) );
        ok = ( (ok) &&
               (close_enough(c_mconcat(prod_d,
                                       k_monoid_doubles,
                                       n,
                                       ok),
                             cpp_mconcat<DProduct<double> >(k_monoid_doubles,
                                                            n),
                             1e-12)) );
        ok = ( (ok) &&
               (c_mconcat(min_d,
                          k_monoid_doubles,
                          n,
                          ok) ==
                cpp_mconcat<DMin<double> >(k_monoid_doubles,
                                           n)) );
        ok = ( (ok) &&
               (c_mconcat(max_d,
                          k_monoid_doubles,
                          n,
                          ok) ==
                cpp_mconcat<DMax<double> >(k_monoid_doubles,
                                           n)) );
    }

    for (std::size_t n = 0;
         n <=
         (sizeof(k_monoid_bools) / sizeof(k_monoid_bools[0]));
         ++n)
    {
        ok = ( (ok) &&
               (c_mconcat(all_b,
                          k_monoid_bools,
                          n,
                          ok) == cpp_mconcat<DAll>(k_monoid_bools,
                                                   n)) );
        ok = ( (ok) &&
               (c_mconcat(any_b,
                          k_monoid_bools,
                          n,
                          ok) == cpp_mconcat<DAny>(k_monoid_bools,
                                                   n)) );
    }

    return ok;
}

NS_END  // testing
NS_END  // djinterp
