/*******************************************************************************
* djinterp [functional]                       functional_common_tests_parity.cpp
*
* Parity tests: the C++ face against the C kernel.
*   tests_parity_c_kernel - functional_common.hpp is a vocabulary of traits
*                            with no run-time operations, so the parity is of
*                            types: each callback type of
*                            c/functional/functional_common.h is classified
*                            by is_callable, callable_result_t, is_predicate
*                            and is_predicate_contextual as what it is, with
*                            the arguments the C kernel passes it and not with
*                            fewer or with a const where the kernel writes;
*                            and each of the header's ready-made callbacks has
*                            exactly the type it is documented to fill.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/functional_common_tests_parity.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
// djinterp
#include "./functional_common_tests.hpp"  // the suite's declarations
#include "../../../../inc/djinterp/c/functional/functional_common.h"  // C core


NS_DJINTERP
NS_TESTING

/*
tests_parity_c_kernel
  The C callback types read through the C++ vocabulary.
  Tests the following:
  - predicates (unary and binary) are predicates over the kernel's arguments
  - transformers, producers, accumulators, reducers and copiers return their
    success flag as bool; comparators return int, hashers size_t, consumers
    void (so a consumer is never a predicate)
  - a callback is not callable without its context, and one that writes is
    not callable through a pointer to const
  - the ready-made callbacks are of their typedefs exactly
*/
bool
tests_parity_c_kernel()
{
    typedef const void* in_t;
    typedef void*       out_t;
    bool                ok = true;

    // predicates
    ok = ( (ok) &&
           (is_predicate<fn_predicate, in_t, out_t>::value) );
    ok = ( (ok) &&
           (is_predicate<fn_binary_predicate, in_t, in_t, out_t>::value) );
    ok = ( (ok) &&
           (!is_callable<fn_predicate, in_t>::value) );
    ok = ( (ok) &&
           (!is_callable<fn_binary_predicate, in_t, in_t>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_predicate, in_t, out_t>,
                     bool>::value) );

    // success flags
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_transformer,
                                       in_t,
                                       out_t,
                                       out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_producer, out_t, out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_accumulator,
                                       out_t,
                                       in_t,
                                       out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_reducer,
                                       in_t,
                                       in_t,
                                       out_t,
                                       out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_unary_operation,
                                       in_t,
                                       out_t,
                                       out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_binary_operation,
                                       in_t,
                                       in_t,
                                       out_t,
                                       out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_copy, out_t, in_t, out_t>,
                     bool>::value) );
    ok = ( (ok) &&
           (std::is_same<dj_mapper, fn_transformer>::value) );

    // the other results
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_comparator_context,
                                       in_t, in_t, out_t>,
                     int>::value) );
    ok = ( (ok) &&
           (is_predicate_contextual<fn_comparator_context,
                                in_t, in_t, out_t>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_hasher, in_t, out_t>,
                     std::size_t>::value) );
    ok = ( (ok) &&
           (std::is_same<callable_result_t<fn_consumer, out_t, out_t>,
                     void>::value) );
    ok = ( (ok) &&
           (is_callable<fn_consumer, out_t, out_t>::value) );
    ok = ( (ok) &&
           (!is_predicate<fn_consumer, out_t, out_t>::value) );
    ok = ( (ok) &&
           (!is_predicate_contextual<fn_consumer, out_t, out_t>::value) );

    // where the kernel writes, a pointer to const will not do
    ok = ( (ok) &&
           (!is_callable<fn_transformer, in_t, in_t, out_t>::value) );
    ok = ( (ok) &&
           (!is_callable<fn_consumer, in_t, out_t>::value) );
    ok = ( (ok) &&
           (is_callable<fn_consumer_const, in_t, out_t>::value) );
    ok = ( (ok) &&
           (!is_callable<fn_accumulator, in_t, in_t, out_t>::value) );
    ok = ( (ok) &&
           (!is_callable<fn_copy, in_t, in_t, out_t>::value) );

    // the ready-made callbacks
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_identity_transformer),
                     fn_transformer>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_identity_predicate),
                     fn_predicate>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_constant_true),
                     fn_predicate>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_constant_false),
                     fn_predicate>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_is_null),
                     fn_predicate>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_is_not_null),
                     fn_predicate>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_compare_int),
                     fn_comparator_context>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_compare_size_t),
                     fn_comparator_context>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_compare_double),
                     fn_comparator_context>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_equal_int),
                     fn_binary_predicate>::value) );
    ok = ( (ok) &&
           (std::is_same<decltype(&d_functional_equal_size_t),
                     fn_binary_predicate>::value) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
