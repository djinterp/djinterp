/*******************************************************************************
* djinterp [functional]                                  filter_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of filter operations, each made through
*                           c/functional/filter.h and applied with
*                           d_filter_apply_operation, and through filter.hpp's
*                           DFilterBuilder, over the same inputs (the empty one
*                           included), compared element for element. Only the
*                           operations both faces have: the positional ones
*                           (head, tail, init, rest, take and skip from either
*                           end, take_nth, at, at_indices, range, slice and
*                           reverse), where, where_not and distinct.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/filter_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <cstdlib>  // std::free, std::size_t
#include <vector>   // std::vector
// djinterp
#include "./filter_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/filter.h"  // the C kernel


NS_DJINTERP
NS_TESTING

namespace
{

    // c_is_odd
    //   function: the C face's test for an odd int.
    bool
    c_is_odd(
        const void* _element,
        void*       _context
    )
    {
        (void)_context;

        return (*static_cast<const int*>(_element) % 2) != 0;
    }

    // c_compare
    //   function: the C face's three-way order of two ints.
    int
    c_compare(
        const void* _a,
        const void* _b,
        void*       _context
    )
    {
        (void)_context;

        const int a = *static_cast<const int*>(_a);
        const int b = *static_cast<const int*>(_b);

        return (a > b) - (a < b);
    }

    // c_apply
    //   helper: one C operation over an input, its result as a vector; the
    // operation and the result are freed, each in filter.h's two steps: its
    // contents by the kernel's free function, then the struct itself. A NULL
    // operation or result is an answer of its own, the empty vector with ok
    // cleared.
    std::vector<int>
    c_apply(
        struct dj_filter_operation* _op,
        const std::vector<int>&     _in,
        bool&                       _ok
    )
    {
        static const int none = 0;
        std::vector<int> out;

        if (!_op)
        {
            _ok = false;

            return out;
        }

        struct dj_filter_result* r =
            d_filter_apply_operation(_op,
                                     _in.empty() ? &none : &_in[0],
                                     _in.size(),
                                     sizeof(int));

        if (r)
        {
            const int* e = static_cast<const int*>(r->elements);

            out.assign(e,
                       e + r->count);
            d_filter_result_free(r);
            std::free(r);
        }
        else
        {
            _ok = false;
        }

        d_filter_operation_free(_op);
        std::free(_op);

        return out;
    }

    // same
    //   helper: one operation on both faces over one input; true when they
    // keep the same elements.
    template<typename _Builder>
    bool
    same(
        struct dj_filter_operation* _c,
        const _Builder&             _cpp,
        const std::vector<int>&     _in,
        bool&                       _ok
    )
    {
        return c_apply(_c,
                       _in,
                       _ok) == _cpp.apply(_in).elements();
    }

}   // namespace

/*
test_parity_c_kernel
  Each operation over each input on both faces.
  Tests the following:
  - the inputs: one with repeats, a single element, and the empty one
  - the positional operations, with counts past the end included
  - where and where_not over odd values, distinct by the same equality
  - each C operation is made and applied
*/
bool
test_parity_c_kernel()
{
    typedef DFilterBuilder<int> B;

    const int        a1[] = { 5, 3, 8, 3, 1, 8, 9, 2, 5 };
    const int        a2[] = { 4 };
    std::vector<int> inputs[3];
    const std::size_t idx[] = { 0, 2, 4 };
    std::vector<std::size_t> idx_v(idx,
                                   idx + 3);
    bool             ok = true;

    inputs[0].assign(a1,
                     a1 + 9);
    inputs[1].assign(a2,
                     a2 + 1);

    for (std::size_t i = 0; i < 3; ++i)
    {
        const std::vector<int>& in = inputs[i];

        auto odd = [](const int& _v)
        {
            return (_v % 2) != 0;
        };
        auto eq  = [](const int& _a, const int& _b)
        {
            return _a == _b;
        };

        D_INTERNAL_FLT_CHECK(same(d_filter_take_first(3),
                                  B::build().take_first(3),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_take_first(20),
                                  B::build().take_first(20),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_take_last(3),
                                  B::build().take_last(3),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_take_nth(2),
                                  B::build().take_nth(2),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_skip_first(2),
                                  B::build().skip_first(2),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_skip_first(20),
                                  B::build().skip_first(20),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_skip_last(2),
                                  B::build().skip_last(2),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_head(),
                                  B::build().head(),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_tail(),
                                  B::build().tail(),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_init(),
                                  B::build().init(),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_rest(),
                                  B::build().rest(),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_range(2,
                                                 5),
                                  B::build().range(2,
                                                   5),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_slice(1,
                                                 8,
                                                 3),
                                  B::build().slice(1,
                                                   8,
                                                   3),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_at(4),
                                  B::build().at(4),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_at_indices(idx,
                                                      3),
                                  B::build().at_indices(idx_v),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_reverse(),
                                  B::build().reverse(),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_where(&c_is_odd),
                                  B::build().where(odd),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_where_not(&c_is_odd),
                                  B::build().where_not(odd),
                                  in,
                                  ok));
        D_INTERNAL_FLT_CHECK(same(d_filter_distinct(&c_compare),
                                  B::build().distinct(eq),
                                  in,
                                  ok));
    }

    D_INTERNAL_FLT_CHECK(ok);

    return true;
}

NS_END  // testing
NS_END  // djinterp
