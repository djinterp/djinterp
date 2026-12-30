/*******************************************************************************
* djinterp [functional]                                   maybe_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of cases, run through c/functional/maybe.h
*                           (its cells and views) and through DMaybe, compared
*                           answer for answer. Only the operations both faces
*                           have: just and nothing, value_or, map, bind (C++'s
*                           and_then), filter and alt (C++'s or_else).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/maybe_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./maybe_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/maybe.h"  // the C kernel


// the C kernel's cell for an int, declared once at file scope
D_MAYBE_DECLARE(dj_parity_maybe_int,
                int);

NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  THE CASES, AND EACH FACE'S CALLABLES
//==============================================================================

namespace
{

    // maybe_parity_case
    //   struct: one row of the table; a maybe of int, held or not.
    struct maybe_parity_case
    {
        bool m_held;
        int  m_value;
    };

    const maybe_parity_case k_maybe_cases[] =
    {
        { true,   4 },
        { true,   7 },
        { true,  -2 },
        { true,   0 },
        { false,  0 },
    };

    const std::size_t k_maybe_case_count =
        sizeof(k_maybe_cases) / sizeof(k_maybe_cases[0]);

    // the C face's callables, one per operation; the C++ face's are lambdas
    // beside each check, doing the same

    // c_double
    //   function: the C face's doubling of an int.
    bool
    c_double(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;
        *static_cast<int*>(_output) = *static_cast<const int*>(_input) * 2;

        return true;
    }

    // c_half_if_even
    //   function: the C face's step that can give nothing: half of an even int,
    // and nothing of an odd one.
    void
    c_half_if_even(
        const void* _value,
        void*       _out_carrier,
        void*       _context
    )
    {
        struct dj_maybe* out = static_cast<struct dj_maybe*>(_out_carrier);
        int              v   = *static_cast<const int*>(_value);

        (void)_context;

        if ((v % 2) == 0)
        {
            int half = v / 2;

            (void)d_maybe_just(out,
                               &half);
        }
        else
        {
            (void)d_maybe_nothing(out);
        }

        return;
    }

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

    // c_cell
    //   helper: a C cell holding the case, and the view onto it.
    void
    c_cell(
        const maybe_parity_case&    _case,
        struct dj_parity_maybe_int& _cell
    )
    {
        struct dj_maybe view = D_MAYBE_VIEW(_cell);

        if (_case.m_held)
        {
            (void)d_maybe_just(&view,
                               &_case.m_value);
        }
        else
        {
            (void)d_maybe_nothing(&view);
        }

        return;
    }

    // cpp_maybe
    //   helper: the same case as a DMaybe.
    DMaybe<int>
    cpp_maybe(
        const maybe_parity_case& _case
    )
    {
        return _case.m_held ? just(_case.m_value) : nothing<int>();
    }

    // same
    //   helper: whether a C cell and a DMaybe hold the same thing.
    bool
    same(
        const struct dj_parity_maybe_int& _cell,
        const DMaybe<int>&                _m
    )
    {
        if (_cell.has_value != _m.has_value())
        {
            return false;
        }

        return ( (!_cell.has_value) ||
                 (_cell.value == _m.value_or(0)) );
    }

}   // namespace


//==============================================================================
// 2.  THE SECTION
//==============================================================================

/*
test_parity_c_kernel
  Each case through both faces, operation by operation.
  Tests the following:
  - just and nothing: both faces hold the same, and value_or gives the
    value or the fallback alike (the C kernel's answer, whether it wrote
    the held value, is DMaybe's has_value)
  - map: doubling gives the same cell, and nothing stays nothing
  - bind: halving an even value gives the same cell; an odd one or nothing
    gives nothing in both
  - filter: keeping even values gives the same cell
  - alt: every pair of cases gives the same cell, the first when it holds
*/
bool
test_parity_c_kernel()
{
    bool verdict = true;

    for (std::size_t i = 0; i < k_maybe_case_count; ++i)
    {
        const maybe_parity_case& c = k_maybe_cases[i];

        struct dj_parity_maybe_int cell;  // filled before it is read
        struct dj_parity_maybe_int out;   // filled before it is read
        DMaybe<int>                m = cpp_maybe(c);
        int                        fallback = -99;
        int                        got      = 0;

        c_cell(c,
               cell);
        struct dj_maybe in_view = D_MAYBE_VIEW(cell);
        struct dj_maybe out_view = D_MAYBE_VIEW(out);

        // just and nothing, and value_or
        D_MAYBE_CHECK(same(cell,
                           m));
        D_MAYBE_CHECK(d_maybe_is_just(&in_view) == m.has_value());
        // the C kernel answers whether the held value was written
        D_MAYBE_CHECK(d_maybe_value_or(&in_view,
                                       &got,
                                       &fallback) ==
                      m.has_value());
        D_MAYBE_CHECK(got == m.value_or(fallback));

        // map
        D_MAYBE_CHECK(d_maybe_map(&in_view,
                                  &out_view,
                                  &c_double,
                                  NULL));
        D_MAYBE_CHECK(same(out,
                           m.map([](const int& _v)
                                 {
                                     return _v * 2;
                                 })));

        // bind
        D_MAYBE_CHECK(d_maybe_bind(&in_view,
                                   &out_view,
                                   &c_half_if_even,
                                   NULL));
        D_MAYBE_CHECK(same(out,
                           m.and_then([](const int& _v)
                           {
                               return ((_v % 2) == 0) ? just(_v / 2)
                                                      : nothing<int>();
                           })));

        // filter, in place on a copy of the cell
        {
            DMaybe<int> kept = m.filter([](const int& _v)
                                        {
                                            return (_v % 2) == 0;
                                        });

            // the C kernel answers whether a value was held and admitted
            out = cell;
            D_MAYBE_CHECK(d_maybe_filter(&out_view,
                                         &c_is_even,
                                         NULL) ==
                          kept.has_value());
            D_MAYBE_CHECK(same(out,
                               kept));
        }

        // alt, against every case as the second
        for (std::size_t j = 0; j < k_maybe_case_count; ++j)
        {
            struct dj_parity_maybe_int second;  // filled before it is read
            DMaybe<int>                m2 = cpp_maybe(k_maybe_cases[j]);

            c_cell(k_maybe_cases[j],
                   second);
            struct dj_maybe second_view = D_MAYBE_VIEW(second);

            DMaybe<int> either = m.or_else([&m2]()
                                           {
                                               return m2;
                                           });

            // the C kernel answers whether the result holds a value
            D_MAYBE_CHECK(d_maybe_alt(&in_view,
                                      &second_view,
                                      &out_view) ==
                          either.has_value());
            D_MAYBE_CHECK(same(out,
                               either));
        }
    }

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
