/*******************************************************************************
* djinterp [functional]                                producer_tests_traits.cpp
*
*   Tests for the producer detection traits: is_producer_step, is_producer,
* producer_value_type, and the C++20 concepts producer_step_type / producer.
* Also defines the suite aggregator run_all_producer_tests().
*
*   The detection is compile-time, so the bulk of these checks are
* static_assert (which fire at build time). A representative subset is also
* re-checked at runtime so the harness registry reflects this section.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/producer_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.06.02
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>      // std::size_t
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./producer_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// Helper types used in the negative trait checks below.

// step_returning_no_value_type
//   a const-nullary callable returning a DProducerStep but lacking the
// nested value_type member -> not a producer.
struct step_returning_no_value_type
{
    // operator()
    //   method: a step, though the fixture names no value_type.
    DProducerStep<int> operator()() const
    {
        return no_step<int>();
    }
};

// DWrongReturnProducer
//   has value_type and is const-nullary, but returns a non-step -> not a
// producer.
struct DWrongReturnProducer
{
    typedef int value_type;

    // operator()
    //   method: an int, where a producer gives a step.
    int operator()() const
    {
        return 0;
    }
};

// DNeedsArgumentProducer
//   has value_type and returns a step, but requires an argument (not
// nullary) -> not a producer.
struct DNeedsArgumentProducer
{
    typedef int value_type;

    // operator()
    //   method: a step, but only for an argument, which no producer is given.
    DProducerStep<int> operator()(
        int
    ) const
    {
        return no_step<int>();
    }
};

// DNonConstCallProducer
//   has value_type and returns a step from a nullary call operator, but the
// operator is non-const; the protocol pulls through a const reference, so
// this must NOT qualify.
struct DNonConstCallProducer
{
    typedef int value_type;

    // operator()
    //   method: a step, but only of a producer that is not const.
    DProducerStep<int> operator()()
    {
        return no_step<int>();
    }
};

#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// Concrete real producer types.
typedef decltype(range(1,
                       4))                            range_t;
typedef decltype(single(0))                              single_t;
typedef decltype(repeat(0))                              repeat_t;
typedef decltype(empty<int>())                           empty_t;
typedef decltype(take_n(repeat(0),
                        1))                   take_n_t;
typedef decltype(transform(range(1,
                                 2),
                           times_two()))    transform_t;

// ---- is_producer_step ----
D_STATIC_ASSERT(is_producer_step<DProducerStep<int> >::value,
                "producer_step<int> is a step");
D_STATIC_ASSERT(is_producer_step<DProducerStep<std::vector<int> > >::value,
                "producer_step of a vector is a step");
D_STATIC_ASSERT(is_producer_step<const DProducerStep<int>& >::value,
                "cv/ref forms decay to the same answer");
D_STATIC_ASSERT(!is_producer_step<int>::value,
                "int is not a step");
D_STATIC_ASSERT(!is_producer_step<range_t>::value,
                "a producer is not itself a step");

// ---- is_producer (positive) ----
D_STATIC_ASSERT(is_producer<range_t>::value,
                "range is a producer");
D_STATIC_ASSERT(is_producer<single_t>::value,
                "single is a producer");
D_STATIC_ASSERT(is_producer<repeat_t>::value,
                "repeat is a producer");
D_STATIC_ASSERT(is_producer<empty_t>::value,
                "empty is a producer");
D_STATIC_ASSERT(is_producer<take_n_t>::value,
                "take_n is a producer");
D_STATIC_ASSERT(is_producer<transform_t>::value,
                "transform is a producer");
D_STATIC_ASSERT(is_producer<const range_t&>::value,
                "cv/ref forms decay to the same answer");

// ---- is_producer (negative) ----
D_STATIC_ASSERT(!is_producer<int>::value,
                "int is not a producer");
D_STATIC_ASSERT(!is_producer<DProducerStep<int> >::value,
                "a step is not a producer");
D_STATIC_ASSERT(!is_producer<step_returning_no_value_type>::value,
                "missing value_type -> not a producer");
D_STATIC_ASSERT(!is_producer<DWrongReturnProducer>::value,
                "non-step return -> not a producer");
D_STATIC_ASSERT(!is_producer<DNeedsArgumentProducer>::value,
                "non-nullary -> not a producer");
D_STATIC_ASSERT(!is_producer<DNonConstCallProducer>::value,
                "non-const call operator -> not a producer");

// ---- producer_value_type ----
D_STATIC_ASSERT((std::is_same<producer_value_type<range_t>::type, int>::value),
                "range emits int");
D_STATIC_ASSERT((std::is_same<producer_value_type<transform_t>::type,
                              int>::value),
                "transform of times_two over int emits int");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
D_STATIC_ASSERT(is_producer_v<range_t>,
                "is_producer_v range");
D_STATIC_ASSERT(!is_producer_v<int>,
                "is_producer_v int");
D_STATIC_ASSERT(is_producer_step_v<DProducerStep<int> >,
                "is_producer_step_v");
D_STATIC_ASSERT(!is_producer_step_v<range_t>,
                "is_producer_step_v neg");
#endif  // D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
// ---- C++20 concepts mirror the traits ----
D_STATIC_ASSERT(producer<range_t>,
                "producer concept: range");
D_STATIC_ASSERT(!producer<int>,
                "producer concept: int rejected");
D_STATIC_ASSERT(!producer<DProducerStep<int> >,
                "producer concept: a step is not a producer");
D_STATIC_ASSERT(producer_step_type<DProducerStep<int> >,
                "producer_step_type concept");
D_STATIC_ASSERT(!producer_step_type<range_t>,
                "producer_step_type concept: producer rejected");

/*
length_of
  Concept usable as a constraint.
*/
template<producer _P>
std::size_t
length_of(
    _P _p
)
{
    std::size_t n = 0;

    while (_p().has_value)
    {
        ++n;
    }

    return n;
}
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

/*
test_producer_traits
  Tests the detection traits and concepts (a runtime mirror of the
  compile-time static_asserts above, so the harness registry reflects this
  section).
  Tests the following:
  - is_producer_step recognizes DProducerStep specializations and rejects
    other types
  - is_producer accepts every real producer type and rejects non-producers,
    including the four structural near-misses (missing value_type, wrong
    return, non-nullary, non-const call)
  - producer_value_type extracts the emitted element type
  - the _v aliases agree with ::value (C++14+)
  - the producer / producer_step_type concepts mirror the traits and are
    usable as constraints (C++20+)
*/
bool
test_producer_traits()
{
    bool verdict = true;

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    // is_producer_step
    D_PRODUCER_CHECK((is_producer_step<DProducerStep<int> >::value));
    D_PRODUCER_CHECK((is_producer_step<int>::value == false));
    D_PRODUCER_CHECK((is_producer_step<range_t>::value == false));

    // is_producer (positive)
    D_PRODUCER_CHECK(is_producer<range_t>::value);
    D_PRODUCER_CHECK(is_producer<single_t>::value);
    D_PRODUCER_CHECK(is_producer<empty_t>::value);
    D_PRODUCER_CHECK(is_producer<take_n_t>::value);
    D_PRODUCER_CHECK(is_producer<transform_t>::value);
    D_PRODUCER_CHECK((is_producer<const range_t&>::value));

    // is_producer (negative)
    D_PRODUCER_CHECK((is_producer<int>::value == false));
    D_PRODUCER_CHECK((is_producer<DProducerStep<int> >::value == false));
    D_PRODUCER_CHECK((is_producer<step_returning_no_value_type>::value ==
                      false));
    D_PRODUCER_CHECK((is_producer<DWrongReturnProducer>::value == false));
    D_PRODUCER_CHECK((is_producer<DNeedsArgumentProducer>::value == false));
    D_PRODUCER_CHECK((is_producer<DNonConstCallProducer>::value == false));

    // producer_value_type
    D_PRODUCER_CHECK((std::is_same<producer_value_type<range_t>::type,
                                   int>::value));

#if D_ENV_LANG_IS_CPP20_OR_HIGHER
    // concept-constrained call compiles and runs
    {
        auto r = range(0,
                       5);
        D_PRODUCER_CHECK(length_of(r) == 5);
    }
#endif  // D_ENV_LANG_IS_CPP20_OR_HIGHER
#else
    #endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
