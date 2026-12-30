/*******************************************************************************
* djinterp [functional]                                 functor_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of maybes and results, mapped through
*                           c/functional/functor.h's dictionaries
*                           (d_functor_maybe, d_functor_result) and through
*                           functor.hpp's functor_map, compared answer for
*                           answer. map is the operation both faces have.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/functor_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./functor_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/cpp/functional/maybe.hpp"   // DMaybe, just
#include "../../../../inc/djinterp/cpp/functional/result.hpp"  // DResult, err
#include "../../../../inc/djinterp/c/functional/functor.h"     // the C kernel
#include "../../../../inc/djinterp/c/functional/maybe.h"  // D_MAYBE_DECLARE
#include "../../../../inc/djinterp/c/functional/result.h"  // D_RESULT_DECLARE


D_MAYBE_DECLARE(dj_parity_functor_maybe_int,
                int);
D_RESULT_DECLARE(dj_parity_functor_result_int,
                 int,
                 int);

NS_DJINTERP
NS_TESTING

namespace
{

    // c_triple_plus_one
    //   function: the C face's 3v + 1.
    bool
    c_triple_plus_one(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;
        *static_cast<int*>(_output) = (*static_cast<const int*>(_input) * 3) + 1;

        return true;
    }

    // cpp_triple_plus_one
    //   function: the C++ face's 3v + 1.
    int
    cpp_triple_plus_one(
        const int& _v
    )
    {
        return (_v * 3) + 1;
    }

}   // namespace

/*
test_parity_c_kernel
  Each carrier mapped on both faces.
  Tests the following:
  - maybe: a held value maps alike; nothing stays nothing on both
  - result: a success maps alike; an error passes through, its payload
    untouched, on both
  - each C map reports success
*/
bool
test_parity_c_kernel()
{
    bool      ok     = true;
    const int vals[] = { 5, -2, 0 };

    const struct dj_functor fm = d_functor_maybe();
    const struct dj_functor fr = d_functor_result();

    for (std::size_t i = 0; i < 3; ++i)
    {
        // maybe: held, then empty
        for (int held = 1; held >= 0; --held)
        {
            struct dj_parity_functor_maybe_int in;   // filled before it is read
            struct dj_parity_functor_maybe_int out;  // filled before it is read
            struct dj_maybe                    in_view  = D_MAYBE_VIEW(in);
            struct dj_maybe                    out_view = D_MAYBE_VIEW(out);
            DMaybe<int> m = held ? ::djinterp::just(vals[i])
                                 : ::djinterp::nothing<int>();
            DMaybe<int> mapped;

            if (held)
            {
                (void)d_maybe_just(&in_view,
                                   &vals[i]);
            }
            else
            {
                (void)d_maybe_nothing(&in_view);
            }

            mapped = functor_map(m,
                                 &cpp_triple_plus_one);

            ok = ( (ok) &&
                   (d_functor_map(&fm,
                                  &in_view,
                                  &out_view,
                                  &c_triple_plus_one,
                                  NULL)) );
            ok = ( (ok) &&
                   (out.has_value == mapped.has_value()) );
            ok = ( (ok) &&
                   ( (!out.has_value) ||
                     (out.value == mapped.value_or(0)) ) );
        }

        // result: success, then error
        for (int success = 1; success >= 0; --success)
        {
            // filled before it is read
            struct dj_parity_functor_result_int in;
            // filled before it is read
            struct dj_parity_functor_result_int out;
            struct dj_result                    in_view  = D_RESULT_VIEW(in);
            struct dj_result                    out_view = D_RESULT_VIEW(out);
            DResult<int, int> r = success ? ::djinterp::ok<int, int>(vals[i])
                                          : ::djinterp::err<int, int>(vals[i]);
            DResult<int, int> mapped = functor_map(r,
                                                   &cpp_triple_plus_one);

            if (success)
            {
                (void)d_result_ok(&in_view,
                                  &vals[i]);
            }
            else
            {
                (void)d_result_err(&in_view,
                                   &vals[i]);
            }

            ok = ( (ok) &&
                   (d_functor_map(&fr,
                                  &in_view,
                                  &out_view,
                                  &c_triple_plus_one,
                                  NULL)) );
            ok = ( (ok) &&
                   (out.is_ok == mapped.is_ok()) );
            ok = ( (ok) &&
                   (out.is_ok ? (out.payload.value == mapped.value_or(0))
                          : (out.payload.error == mapped.error())) );
        }
    }

    return ok;
}

NS_END  // testing
NS_END  // djinterp
