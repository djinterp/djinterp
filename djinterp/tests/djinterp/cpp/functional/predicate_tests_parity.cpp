/*******************************************************************************
* djinterp [functional]                               predicate_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of elements, run through
*                           c/functional/predicate.h's combinators and through
*                           predicate.hpp's, compared answer for answer. Only
*                           the combinators both faces have: and, or, xor and
*                           not.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/predicate_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./predicate_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/predicate.h"  // the C kernel


NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  THE CASES, AND EACH FACE'S PREDICATES
//==============================================================================

namespace
{

    const int k_predicate_elements[] = { -3, 0, 2, 4, 5, 8, 11 };

    const std::size_t k_predicate_element_count =
        sizeof(k_predicate_elements) / sizeof(k_predicate_elements[0]);

    // c_is_even
    //   function: the C face's test for an even int.
    bool
    c_is_even(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return (*static_cast<const int*>(_element) % 2) == 0;
    }

    // c_is_negative
    //   function: the C face's test for a negative int.
    bool
    c_is_negative(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return *static_cast<const int*>(_element) < 0;
    }

    // c_greater_than
    //   function: the C face's threshold test, its bound read from the context,
    // as a C caller binds one.
    bool
    c_greater_than(
        const void* _element,
        void*       _context
    )
    {
        return *static_cast<const int*>(_element) >
               *static_cast<const int*>(_context);
    }

}   // namespace


//==============================================================================
// 2.  THE SECTION
//==============================================================================

/*
test_parity_c_kernel
  Each element through both faces' combinators.
  Tests the following:
  - and: even and greater than 4 alike
  - or: even or negative alike
  - xor: even or greater than 4, not both, alike
  - not: not even alike
  - the C combinators' contexts are each predicate's own: the bound 4 is
    seen by the threshold and by nothing else
*/
bool
test_parity_c_kernel()
{
    bool verdict = true;
    int  bound   = 4;

    const struct dj_predicate_and c_and =
        { &c_is_even, &c_greater_than, NULL, &bound };
    const struct dj_predicate_or  c_or  =
        { &c_is_even, &c_is_negative, NULL, NULL };
    const struct dj_predicate_xor c_xor =
        { &c_is_even, &c_greater_than, NULL, &bound };
    const struct dj_predicate_not c_not =
        { &c_is_even, NULL };

    auto is_even     = [](int _v)
    {
        return (_v % 2) == 0;
    };
    auto is_negative = [](int _v)
    {
        return _v < 0;
    };
    auto greater     = [bound](int _v)
    {
        return _v > bound;
    };

    auto cpp_and = predicate_and(is_even,
                                 greater);
    auto cpp_or  = predicate_or(is_even,
                                is_negative);
    auto cpp_xor = predicate_xor(is_even,
                                 greater);
    auto cpp_not = predicate_not(is_even);

    for (std::size_t i = 0; i < k_predicate_element_count; ++i)
    {
        const int v = k_predicate_elements[i];

        record_assertion(verdict,
                         d_predicate_and_eval(&c_and,
                                              &v) == cpp_and(v),
                         "and: the same answer on both faces");
        record_assertion(verdict,
                         d_predicate_or_eval(&c_or,
                                             &v) == cpp_or(v),
                         "or: the same answer on both faces");
        record_assertion(verdict,
                         d_predicate_xor_eval(&c_xor,
                                              &v) == cpp_xor(v),
                         "xor: the same answer on both faces");
        record_assertion(verdict,
                         d_predicate_not_eval(&c_not,
                                              &v) == cpp_not(v),
                         "not: the same answer on both faces");
    }

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
