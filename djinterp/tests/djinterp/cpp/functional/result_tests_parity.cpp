/*******************************************************************************
* djinterp [functional]                                  result_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of cases, run through c/functional/result.h
*                           (its cells and views) and through DResult, compared
*                           answer for answer. Only the operations both faces
*                           have: ok and err, value_or, error, map, map_err and
*                           bind (C++'s and_then).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/result_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./result_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/result.h"  // the C kernel


// the C kernel's cell for a result of int, its error an int
D_RESULT_DECLARE(dj_parity_result_int,
                 int,
                 int);

NS_DJINTERP
NS_TESTING


//==============================================================================
// 1.  THE CASES, AND EACH FACE'S CALLABLES
//==============================================================================

namespace
{

    // result_parity_case
    //   struct: one row of the table; a success or an error, each an int.
    struct result_parity_case
    {
        bool m_ok;
        int  m_payload;
    };

    const result_parity_case k_result_cases[] =
    {
        { true,   4 },
        { true,   7 },
        { true,   0 },
        { false,  3 },
        { false, -1 },
    };

    const std::size_t k_result_case_count =
        sizeof(k_result_cases) / sizeof(k_result_cases[0]);

    typedef DResult<int, int> cpp_result;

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

    // c_negate
    //   function: the C face's negation of an int.
    bool
    c_negate(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        (void)_context;
        *static_cast<int*>(_output) = -*static_cast<const int*>(_input);

        return true;
    }

    // c_half_if_even
    //   helper: the Kleisli arrow; an even value halves, an odd one is
    // the error 100 + the value.
    void
    c_half_if_even(
        const void* _value,
        void*       _out_carrier,
        void*       _context
    )
    {
        struct dj_result* out = static_cast<struct dj_result*>(_out_carrier);
        int               v   = *static_cast<const int*>(_value);

        (void)_context;

        if ((v % 2) == 0)
        {
            int half = v / 2;

            (void)d_result_ok(out,
                              &half);
        }
        else
        {
            int code = 100 + v;

            (void)d_result_err(out,
                               &code);
        }

        return;
    }

    // c_cell
    //   function: a case's cell as the C face builds it.
    void
    c_cell(
        const result_parity_case&    _case,
        struct dj_parity_result_int& _cell
    )
    {
        struct dj_result view = D_RESULT_VIEW(_cell);

        if (_case.m_ok)
        {
            (void)d_result_ok(&view,
                              &_case.m_payload);
        }
        else
        {
            (void)d_result_err(&view,
                               &_case.m_payload);
        }

        return;
    }

    // cpp_cell
    //   function: a case's cell as the C++ face builds it.
    cpp_result
    cpp_cell(
        const result_parity_case& _case
    )
    {
        return _case.m_ok ? ok<int, int>(_case.m_payload)
                          : err<int, int>(_case.m_payload);
    }

    // same
    //   helper: whether a C cell and a DResult hold the same arm and payload.
    bool
    same(
        const struct dj_parity_result_int& _cell,
        const cpp_result&                  _r
    )
    {
        if (_cell.is_ok != _r.is_ok())
        {
            return false;
        }

        return _cell.is_ok ? (_cell.payload.value == _r.value_or(0))
                           : (_cell.payload.error == _r.error());
    }

}   // namespace


//==============================================================================
// 2.  THE SECTION
//==============================================================================

/*
test_parity_c_kernel
  Each case through both faces, operation by operation.
  Tests the following:
  - ok and err: both faces hold the same arm and payload
  - value_or: the value or the fallback alike (the C kernel's answer,
    whether it wrote the value, is DResult's is_ok)
  - error: the error alike when the error arm is live
  - map and map_err: each changes its own arm alike and leaves the other
  - bind: an even value halves and an odd one becomes an error alike; an
    error passes through untouched in both
*/
bool
test_parity_c_kernel()
{
    bool verdict = true;

    for (std::size_t i = 0; i < k_result_case_count; ++i)
    {
        const result_parity_case& c = k_result_cases[i];

        struct dj_parity_result_int cell;  // filled before it is read
        struct dj_parity_result_int out;   // filled before it is read
        cpp_result                  r        = cpp_cell(c);
        int                         fallback = -99;
        int                         got      = 0;

        c_cell(c,
               cell);
        struct dj_result in_view = D_RESULT_VIEW(cell);
        struct dj_result out_view = D_RESULT_VIEW(out);

        // ok and err
        D_RESULT_CHECK(same(cell,
                            r));
        D_RESULT_CHECK(d_result_is_ok(&in_view) == r.is_ok());
        D_RESULT_CHECK(d_result_is_err(&in_view) == r.is_err());

        // value_or
        D_RESULT_CHECK(d_result_value_or(&in_view,
                                         &got,
                                         &fallback) ==
                       r.is_ok());
        D_RESULT_CHECK(got == r.value_or(fallback));

        // error
        got = 0;
        D_RESULT_CHECK(d_result_error(&in_view,
                                      &got) == r.is_err());
        D_RESULT_CHECK( (!r.is_err()) ||
                        (got == r.error()) );

        // map
        D_RESULT_CHECK(d_result_map(&in_view,
                                    &out_view,
                                    &c_double,
                                    NULL));
        D_RESULT_CHECK(same(out,
                            r.map([](const int& _v)
                                  {
                                      return _v * 2;
                                  })));

        // map_err
        D_RESULT_CHECK(d_result_map_err(&in_view,
                                        &out_view,
                                        &c_negate,
                                        NULL));
        D_RESULT_CHECK(same(out,
                            r.map_err([](const int& _e)
                                      {
                                          return -_e;
                                      })));

        // bind
        D_RESULT_CHECK(d_result_bind(&in_view,
                                     &out_view,
                                     &c_half_if_even,
                                     NULL));
        D_RESULT_CHECK(same(out,
                            r.and_then([](const int& _v)
                                       {
                                           return ((_v % 2) == 0)
                                                      ? ok<int, int>(_v / 2)
                                                      : err<int, int>(100 + _v);
                                       })));
    }

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
