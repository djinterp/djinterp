/*******************************************************************************
* djinterp [functional]                                foldable_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of carriers (arrays, maybes and results),
*                           folded by c/functional/foldable.h's instances and by
*                           foldable.hpp's generic folds, compared answer for
*                           answer. Only the operations both faces have:
*                           length, is_empty, fold (fold_left), any and all.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/foldable_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <vector>   // std::vector
// djinterp
#include "foldable_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/cpp/functional/maybe.hpp"   // DMaybe, just
#include "../../../../inc/djinterp/cpp/functional/result.hpp"  // DResult, err
#include "../../../../inc/djinterp/c/functional/foldable.h"    // the C kernel
#include "../../../../inc/djinterp/c/functional/maybe.h"  // D_MAYBE_DECLARE
#include "../../../../inc/djinterp/c/functional/result.h"  // D_RESULT_DECLARE


D_MAYBE_DECLARE(dj_parity_fold_maybe_int,
                int);
D_RESULT_DECLARE(dj_parity_fold_result_int,
                 int,
                 int);

NS_DJINTERP
NS_TESTING

namespace dt = ::djinterp::test;

namespace
{

    // c_add
    //   function: the C face's addition of an int to the accumulator.
    void
    c_add(
        void*       _accumulator,
        const void* _element,
        void*       _context
    )
    {
        (void)_context;
        *static_cast<int*>(_accumulator) += *static_cast<const int*>(_element);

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

    struct fold_answers
    {
        std::size_t m_length;
        bool        m_empty;
        int         m_sum;
        bool        m_any_even;
        bool        m_all_even;

        // operator==
        //   method: whether each answer of the one is the other's.
        bool operator==(
            const fold_answers& _other
        ) const
        {
            return ( (m_length   == _other.m_length)    &&
                     (m_empty    == _other.m_empty)     &&
                     (m_sum      == _other.m_sum)       &&
                     (m_any_even == _other.m_any_even)  &&
                     (m_all_even == _other.m_all_even) );
        }
    };

    // c_answers
    //   helper: the five answers of one C instance over one carrier.
    fold_answers
    c_answers(
        const struct dj_foldable& _foldable,
        const void*               _carrier,
        bool&                     _ok
    )
    {
        fold_answers a;

        a.m_length   = d_foldable_length(&_foldable,
                                         _carrier);
        a.m_empty    = d_foldable_is_empty(&_foldable,
                                           _carrier);
        a.m_sum      = 0;
        _ok          = ( (_ok) &&
                         (d_foldable_fold(&_foldable,
                                          _carrier,
                                          &a.m_sum,
                                          &c_add,
                                          NULL)) );
        a.m_any_even = d_foldable_any(&_foldable,
                                      _carrier,
                                      &c_is_even,
                                      NULL);
        a.m_all_even = d_foldable_all(&_foldable,
                                      _carrier,
                                      &c_is_even,
                                      NULL);

        return a;
    }

    // cpp_answers
    //   helper: the same five answers through foldable.hpp's folds.
    template<typename Foldable>
    fold_answers
    cpp_answers(
        const Foldable& _fa
    )
    {
        fold_answers a;

        a.m_length   = fold_length(_fa);
        a.m_empty    = fold_is_empty(_fa);
        a.m_sum      = fold_left(_fa,
                                 0,
                                 [](int _acc, const int& _v)
                                 {
                                     return _acc + _v;
                                 });
        a.m_any_even = fold_any(_fa,
                                [](const int& _v)
                                {
                                    return (_v % 2) == 0;
                                });
        a.m_all_even = fold_all(_fa,
                                [](const int& _v)
                                {
                                    return (_v % 2) == 0;
                                });

        return a;
    }

}   // namespace

/*
test_parity_c_kernel
  Each carrier through both faces' folds.
  Tests the following:
  - arrays: the empty one, one element, mixed, all odd and all even, alike
    in length, emptiness, sum, any and all (the empty array: any false and
    all true on both)
  - maybes: a held even value, a held odd one and nothing, alike
  - results: an even success, an odd one and an error (which folds as
    nothing), alike
  - each C fold reports success
*/
bool
test_parity_c_kernel()
{
    bool ok = true;

    // arrays
    {
        const struct dj_foldable fa = d_foldable_array(sizeof(int));
        const int                a1[] = { 2 };
        const int                a2[] = { 1, 2, 3, 4 };
        const int                a3[] = { 1, 3, 5 };
        const int                a4[] = { 2, 4, 6 };
        const int*               arrays[] = { NULL, a1, a2, a3, a4 };
        const std::size_t        counts[] = { 0, 1, 4, 3, 3 };

        for (std::size_t i = 0; i < 5; ++i)
        {
            struct dj_array_carrier carrier = dj_array_carrier();
            std::vector<int>        v(arrays[i],
                                      arrays[i] + counts[i]);

            carrier.elements     = arrays[i];
            carrier.count        = counts[i];
            carrier.element_size = sizeof(int);

            ok = ( (ok) &&
                   (c_answers(fa,
                              &carrier,
                              ok) == cpp_answers(v)) );
        }
    }

    // maybes
    {
        const struct dj_foldable fm = d_foldable_maybe(sizeof(int));
        const int                values[] = { 6, 3, 0 };

        for (std::size_t i = 0; i < 3; ++i)
        {
            struct dj_parity_fold_maybe_int cell;  // filled before it is read
            struct dj_maybe                 view = D_MAYBE_VIEW(cell);
            const bool                      held = (i < 2);
            DMaybe<int>                     m    = held ? just(values[i])
                                                        : nothing<int>();

            if (held)
            {
                (void)d_maybe_just(&view,
                                   &values[i]);
            }
            else
            {
                (void)d_maybe_nothing(&view);
            }

            ok = ( (ok) &&
                   (c_answers(fm,
                              &view,
                              ok) == cpp_answers(m)) );
        }
    }

    // results
    {
        const struct dj_foldable fr = d_foldable_result(sizeof(int));
        const int                payloads[] = { 6, 3, 9 };

        for (std::size_t i = 0; i < 3; ++i)
        {
            struct dj_parity_fold_result_int cell;  // filled before it is read
            struct dj_result                 view    = D_RESULT_VIEW(cell);
            const bool                       success = (i < 2);
            DResult<int, int>                r       =
                success ? ::djinterp::ok<int, int>(payloads[i])
                        : ::djinterp::err<int, int>(payloads[i]);

            if (success)
            {
                (void)d_result_ok(&view,
                                  &payloads[i]);
            }
            else
            {
                (void)d_result_err(&view,
                                   &payloads[i]);
            }

            ok = ( (ok) &&
                   (c_answers(fr,
                              &view,
                              ok) == cpp_answers(r)) );
        }
    }

    return ok;
}

// foldable_parity_block
//   function: the parity section as a DTest block.
dt::DBlockSpec
foldable_parity_block()
{
    dt::DBlockSpec block;

    block.name       = "3. parity";
    block.descriptor = "Parity with the C kernel (c/functional/foldable.h)";

    block.tests.push_back(dt::DTestSpec{
        "test_parity_c_kernel",
        "the same carriers fold alike on both faces",
        &test_parity_c_kernel });

    return block;
}

NS_END  // testing
NS_END  // djinterp
