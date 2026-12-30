/*******************************************************************************
* djinterp [functional]                              transducer_tests_traits.cpp
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/transducer_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/
// std
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "transducer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

#if DJINTERP_TEST_TRANSDUCER_ENABLED

/*
test_traits_is_reducing_state
  Verifies is_reducing_state recognises DReducingState specializations (cv/ref
  stripped) and rejects non-states, and that reducing_state_acc_t recovers the
  accumulator type.
  Tests the following:
  - is_reducing_state is true for DReducingState<int>, including const& form
  - is_reducing_state is false for a plain int
  - reducing_state_acc_t<DReducingState<int>> is int
*/
bool
test_traits_is_reducing_state()
{
    D_STATIC_ASSERT(is_reducing_state<DReducingState<int> >::value,
                    "reducing_state<int> is a reducing_state");
    D_STATIC_ASSERT(is_reducing_state<const DReducingState<double>&>::value,
                    "cv/ref-qualified reducing_state still matches");
    D_STATIC_ASSERT(!is_reducing_state<int>::value,
                    "int is not a reducing_state");
    D_STATIC_ASSERT(
        (std::is_same<reducing_state_acc_t<DReducingState<int> >, int>::value),
        "accumulator type is int");

    D_INTERNAL_TRD_CHECK(is_reducing_state<DReducingState<int> >::value);
    D_INTERNAL_TRD_CHECK(!is_reducing_state<int>::value);

    return true;
}

/*
test_traits_is_reducer
  Verifies is_reducer detects the (DReducingState<Acc>&, const Value&) step
  shape.
  Tests the following:
  - DIntReducer models is_reducer<_, int, int>
  - DNotAReducer (a plain struct) does not
  - square (wrong arity / shape) does not
*/
bool
test_traits_is_reducer()
{
    D_STATIC_ASSERT((is_reducer<DIntReducer, int, int>::value),
                    "int_reducer is a reducer over int/int");
    D_STATIC_ASSERT((!is_reducer<DNotAReducer, int, int>::value),
                    "a plain struct is not a reducer");
    D_STATIC_ASSERT((!is_reducer<square, int, int>::value),
                    "square has the wrong call shape for a reducer");

    D_INTERNAL_TRD_CHECK((is_reducer<DIntReducer, int, int>::value));
    D_INTERNAL_TRD_CHECK((!is_reducer<DNotAReducer, int, int>::value));

    return true;
}

/*
test_traits_is_transducer
  Verifies the marker-based is_transducer recognises this module's helpers and
  rejects non-transducers.
  Tests the following:
  - map / filter / a composed pipeline are transducers
  - DIntReducer and int are not
*/
bool
test_traits_is_transducer()
{
    auto m    = djinterp::map(square());
    auto f    = djinterp::filter(is_even());
    auto comp = m | f;

    D_STATIC_ASSERT(is_transducer<decltype(m)>::value,
                    "map is a transducer");
    D_STATIC_ASSERT(is_transducer<decltype(f)>::value,
                    "filter is a transducer");
    D_STATIC_ASSERT(is_transducer<decltype(comp)>::value,
                    "a composed pipeline is a transducer");
    D_STATIC_ASSERT(!is_transducer<DIntReducer>::value,
                    "a reducer is not a transducer");
    D_STATIC_ASSERT(!is_transducer<int>::value,
                    "int is not a transducer");

    D_INTERNAL_TRD_CHECK(is_transducer<decltype(comp)>::value);
    D_INTERNAL_TRD_CHECK(!is_transducer<int>::value);

    return true;
}

/*
test_traits_transduces_reducer
  Verifies the behavioural transduces_reducer trait: a transducer applied to a
  concrete reducer yields a callable.
  Tests the following:
  - map / filter / composed all transduce an DIntReducer
  - a non-transducer (int) does not
*/
bool
test_traits_transduces_reducer()
{
    auto m    = djinterp::map(square());
    auto f    = djinterp::filter(is_even());
    auto comp = m | f;

    D_STATIC_ASSERT((transduces_reducer<decltype(m), DIntReducer>::value),
                    "map transduces an int_reducer");
    D_STATIC_ASSERT((transduces_reducer<decltype(f), DIntReducer>::value),
                    "filter transduces an int_reducer");
    D_STATIC_ASSERT((transduces_reducer<decltype(comp), DIntReducer>::value),
                    "a composed pipeline transduces an int_reducer");
    D_STATIC_ASSERT((!transduces_reducer<int, DIntReducer>::value),
                    "int does not transduce a reducer");

    D_INTERNAL_TRD_CHECK((transduces_reducer<decltype(comp),
                                             DIntReducer>::value));
    D_INTERNAL_TRD_CHECK((!transduces_reducer<int, DIntReducer>::value));

    return true;
}

/*
test_traits_result_type
  Verifies transducer_result_t yields a concrete (non-nonesuch) reducer type
  for a valid transducer / reducer pairing.
  Tests the following:
  - transducer_result_t<map, DIntReducer> is not the call_nonesuch sentinel
*/
bool
test_traits_result_type()
{
    auto m = djinterp::map(square());
    using produced = transducer_result_t<decltype(m), DIntReducer>;

    D_STATIC_ASSERT((!std::is_same<produced, internal::call_nonesuch>::value),
                    "applying map to a reducer yields a real reducer type");

    D_INTERNAL_TRD_CHECK(
        (!std::is_same<produced, internal::call_nonesuch>::value));

    return true;
}

/*
test_traits_value_aliases
  Verifies the variable-template _v shorthands agree with their trait classes.
  Available only when variable templates are supported (C++14+), which the
  module already requires.
  Tests the following:
  - is_reducing_state_v, is_reducer_v, is_transducer_v, transduces_reducer_v
    match the corresponding ::value
*/
bool
test_traits_value_aliases()
{
#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    auto m = djinterp::map(square());

    D_STATIC_ASSERT(is_reducing_state_v<DReducingState<int> >,
                    "is_reducing_state_v matches");
    D_STATIC_ASSERT(!is_reducing_state_v<int>,
                    "is_reducing_state_v false for int");
    D_STATIC_ASSERT((is_reducer_v<DIntReducer, int, int>),
                    "is_reducer_v matches");
    D_STATIC_ASSERT(is_transducer_v<decltype(m)>,
                    "is_transducer_v matches");
    D_STATIC_ASSERT((transduces_reducer_v<decltype(m), DIntReducer>),
                    "transduces_reducer_v matches");

    D_INTERNAL_TRD_CHECK(is_transducer_v<decltype(m)>);
    D_INTERNAL_TRD_CHECK((is_reducer_v<DIntReducer, int, int>));
#endif

    return true;
}

/*
test_traits_concepts
  Verifies the C++20 concepts accept the right shapes and reject the wrong
  ones. Compiled only under C++20+.
  Tests the following:
  - reducing_state_c accepts DReducingState<int>
  - reducer_c accepts DIntReducer, rejects DNotAReducer
  - transducer_c accepts map over DIntReducer, rejects a bare reducer
*/
bool
test_traits_concepts()
{
#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    auto m = djinterp::map(square());

    D_STATIC_ASSERT(reducing_state_c<DReducingState<int> >,
                    "concept: reducing_state");
    D_STATIC_ASSERT((reducer_c<DIntReducer, int, int>),
                    "concept: reducer accepts int_reducer");
    D_STATIC_ASSERT((!reducer_c<DNotAReducer, int, int>),
                    "concept: reducer rejects a plain struct");
    D_STATIC_ASSERT((transducer_c<decltype(m), DIntReducer>),
                    "concept: transducer accepts map over int_reducer");
    D_STATIC_ASSERT((!transducer_c<DIntReducer, DIntReducer>),
                    "concept: a bare reducer is not a transducer");

    D_INTERNAL_TRD_CHECK((transducer_c<decltype(m), DIntReducer>));
    D_INTERNAL_TRD_CHECK((!reducer_c<DNotAReducer, int, int>));
#endif

    return true;
}

/*
run_traits_tests
  Aggregates every structural-trait and concept test.
*/
bool
run_traits_tests()
{
    return ( (test_traits_is_reducing_state())   &&
             (test_traits_is_reducer())          &&
             (test_traits_is_transducer())       &&
             (test_traits_transduces_reducer())  &&
             (test_traits_result_type())         &&
             (test_traits_value_aliases())       &&
             (test_traits_concepts()) );
}

#else  // !DJINTERP_TEST_TRANSDUCER_ENABLED

/*
run_traits_tests
  Nothing to check without the C++ level the module needs.
*/
bool
run_traits_tests()
{
    return true;
}

#endif  // DJINTERP_TEST_TRANSDUCER_ENABLED

NS_END  // testing
NS_END  // djinterp
