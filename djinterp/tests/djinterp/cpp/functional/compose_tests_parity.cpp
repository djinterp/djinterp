/*******************************************************************************
* djinterp [functional]                                 compose_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   test_parity_c_kernel - one table of inputs, run through
*                           c/functional/compose.h's composed transformer and
*                           through compose.hpp's three spellings of the same
*                           composition (pipe, compose and compose_transformer),
*                           compared answer for answer. Composing two
*                           transformers is the operation both faces have.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/compose_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
// djinterp
#include "./compose_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/compose.h"  // the C kernel


NS_DJINTERP
NS_TESTING

namespace
{

    const int k_compose_inputs[] = { -4, 0, 3, 10, 1000 };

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

    // c_add
    //   helper: adds the int its context points at; each step of a C
    // composition keeps its own context.
    bool
    c_add(
        const void* _input,
        void*       _output,
        void*       _context
    )
    {
        *static_cast<int*>(_output) = *static_cast<const int*>(_input) +
                                      *static_cast<const int*>(_context);

        return true;
    }

}   // namespace

/*
test_parity_c_kernel
  Each input through the C composition and the three C++ spellings.
  Tests the following:
  - the C kernel runs its first transformer, then its second (double, then
    add 3), as pipe(double, add3), compose(add3, double) and
    compose_transformer(double, add3) do
  - the reverse order (add 3, then double) agrees too, so the test is not
    blind to order
  - each step keeps its own context
*/
bool
test_parity_c_kernel()
{
    bool verdict = true;
    int  three   = 3;

    struct dj_composed_transformer* double_then_add =
        d_functional_compose_new(&c_double,
                                 NULL,
                                 &c_add,
                                 &three,
                                 sizeof(int));
    struct dj_composed_transformer* add_then_double =
        d_functional_compose_new(&c_add,
                                 &three,
                                 &c_double,
                                 NULL,
                                 sizeof(int));

    auto twice = [](int _v)
    {
        return _v * 2;
    };
    auto add3  = [](int _v)
    {
        return _v + 3;
    };

    record_assertion(verdict,
                     ( (double_then_add != NULL) &&
                       (add_then_double != NULL) ),
                     "the C compositions are made");

    if ( (double_then_add) &&
         (add_then_double) )
    {
        for (std::size_t i = 0;
             i < sizeof(k_compose_inputs) / sizeof(k_compose_inputs[0]);
             ++i)
        {
            const int x  = k_compose_inputs[i];
            int       c1 = 0;
            int       c2 = 0;

            record_assertion(verdict,
                             d_functional_compose_apply(double_then_add,
                                                        &x,
                                                        &c1),
                             "the C composition applies");
            record_assertion(verdict,
                             d_functional_compose_apply(add_then_double,
                                                        &x,
                                                        &c2),
                             "the C composition applies, reversed");

            record_assertion(verdict,
                             c1 == pipe(twice,
                                        add3)(x),
                             "double then add: pipe alike");
            record_assertion(verdict,
                             c1 == ::djinterp::compose(add3,
                                                       twice)(x),
                             "double then add: compose alike");
            record_assertion(verdict,
                             c1 == compose_transformer(twice,
                                                       add3)(x),
                             "double then add: compose_transformer alike");
            record_assertion(verdict,
                             c2 == pipe(add3,
                                        twice)(x),
                             "add then double: pipe alike");
            record_assertion(verdict,
                             ( (c1 != c2) ||
                               (x == -3) ),
                             "the two orders differ, as they should");
        }
    }

    d_functional_compose_free(double_then_add);
    d_functional_compose_free(add_then_double);

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
