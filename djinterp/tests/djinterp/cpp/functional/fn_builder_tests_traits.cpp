/*******************************************************************************
* djinterp [functional]                              fn_builder_tests_traits.cpp
*
* SFINAE structural trait & concept tests for fn_builder.hpp section 5:
*   is_fn_builder, is_boxed_fn_builder, fn_builder_input_type,
*   fn_builder_current_type, is_fn_builder_mapper, is_fn_builder_predicate,
*   the variable-template shorthands, and the C++20 concept parallels.
*
*   Compile-time guarantees are asserted at file scope via static_assert; the
* runtime section mirrors them so the counts roll into the report and the
* gated variable-template / concept paths are exercised when available.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/fn_builder_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./fn_builder_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

// representative builder types (unevaluated decltype of factory expressions)
using seed_t      = decltype(DFnBuilder<int>::create());
using mapped_t    = decltype(DFnBuilder<int>::create().map(DFnDouble{}));
using restyled_t  = decltype(DFnBuilder<int>::create().map(fn_to_string{}));
using boxed_t     = DBoxedFnBuilder<int, int>;

// ---- is_fn_builder ----
D_STATIC_ASSERT(is_fn_builder<seed_t>::value,
                "is_fn_builder: a seeded builder is a builder");
D_STATIC_ASSERT(is_fn_builder<mapped_t>::value,
                "is_fn_builder: a composed builder is a builder");
D_STATIC_ASSERT(is_fn_builder<const seed_t&>::value,
                "is_fn_builder: cv/ref-qualified builder is still a builder");
D_STATIC_ASSERT(!is_fn_builder<int>::value,
                "is_fn_builder: int is not a builder");
D_STATIC_ASSERT(!is_fn_builder<boxed_t>::value,
                "is_fn_builder: a boxed builder is not a typed fn_builder");

// ---- is_boxed_fn_builder ----
D_STATIC_ASSERT(is_boxed_fn_builder<boxed_t>::value,
                "is_boxed_fn_builder: a boxed builder is detected");
D_STATIC_ASSERT(!is_boxed_fn_builder<seed_t>::value,
                "is_boxed_fn_builder: a typed builder is not boxed");
D_STATIC_ASSERT(!is_boxed_fn_builder<int>::value,
                "is_boxed_fn_builder: int is not boxed");

// ---- input / current type extractors ----
D_STATIC_ASSERT((std::is_same<fn_builder_input_type_t<seed_t>, int>::value),
                "fn_builder_input_type_t: seed input type is int");
D_STATIC_ASSERT((std::is_same<fn_builder_current_type_t<seed_t>, int>::value),
                "fn_builder_current_type_t: seed current type is int");
D_STATIC_ASSERT(
    (std::is_same<fn_builder_input_type_t<restyled_t>, int>::value),
    "fn_builder_input_type_t: a type-changing chain keeps the input type");
D_STATIC_ASSERT(
    (std::is_same<fn_builder_current_type_t<restyled_t>, std::string>::value),
    "fn_builder_current_type_t: tracks the current (output) element type");

// ---- mapper / predicate ----
D_STATIC_ASSERT((is_fn_builder_mapper<DFnDouble, int>::value),
                "is_fn_builder_mapper: int->int callable is a mapper over int");
D_STATIC_ASSERT(
    (is_fn_builder_mapper<fn_to_string, int>::value),
    "is_fn_builder_mapper: int->string callable is a mapper over int");
D_STATIC_ASSERT(
    (!is_fn_builder_mapper<DFnStringOnly, int>::value),
    "is_fn_builder_mapper: string-only callable is not a mapper over int");
D_STATIC_ASSERT((!is_fn_builder_mapper<int, int>::value),
                "is_fn_builder_mapper: a non-callable is not a mapper");

D_STATIC_ASSERT(
    (is_fn_builder_predicate<fn_is_even, int>::value),
    "is_fn_builder_predicate: bool-returning callable is a predicate");
D_STATIC_ASSERT(
    (!is_fn_builder_predicate<fn_to_string, int>::value),
    "is_fn_builder_predicate: non-bool-convertible result is not a predicate");
D_STATIC_ASSERT(
    (!is_fn_builder_predicate<DFnStringOnly, int>::value),
    "is_fn_builder_predicate: not callable with int is not a predicate");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
D_STATIC_ASSERT(( is_fn_builder_v<seed_t> &&
                  !is_fn_builder_v<int> ),
                "is_fn_builder_v: matches the struct form");
D_STATIC_ASSERT(( is_boxed_fn_builder_v<boxed_t> &&
                  !is_boxed_fn_builder_v<seed_t> ),
                "is_boxed_fn_builder_v: matches the struct form");
D_STATIC_ASSERT(( is_fn_builder_mapper_v<DFnDouble, int> &&
                  !is_fn_builder_mapper_v<DFnStringOnly, int> ),
                "is_fn_builder_mapper_v: matches the struct form");
D_STATIC_ASSERT(( is_fn_builder_predicate_v<fn_is_even, int> &&
                  !is_fn_builder_predicate_v<fn_to_string, int> ),
                "is_fn_builder_predicate_v: matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
D_STATIC_ASSERT(( fn_builder_type<seed_t> &&
                  !fn_builder_type<int> ),
                "fn_builder_type: concept matches is_fn_builder");
D_STATIC_ASSERT(( boxed_fn_builder_type<boxed_t> &&
                  !boxed_fn_builder_type<seed_t> ),
                "boxed_fn_builder_type: concept matches is_boxed_fn_builder");
D_STATIC_ASSERT(( fn_builder_mapper_for<DFnDouble, int> &&
                  !fn_builder_mapper_for<DFnStringOnly, int> ),
                "fn_builder_mapper_for: concept matches is_fn_builder_mapper");
D_STATIC_ASSERT(
    ( fn_builder_predicate_for<fn_is_even, int> &&
      !fn_builder_predicate_for<fn_to_string, int> ),
    "fn_builder_predicate_for: concept matches is_fn_builder_predicate");
#endif

/*
test_traits
  The traits of a builder and of a boxed one, on builders and on types that
are none.
*/
bool
test_traits()
{
    bool verdict = true;

    // structural detectors
    record_assertion(
        verdict,
        ( (is_fn_builder<seed_t>::value) &&
          (!is_fn_builder<int>::value) ),
        "trait: is_fn_builder distinguishes builders from scalars");
    record_assertion(
        verdict,
        ( (is_boxed_fn_builder<boxed_t>::value) &&
          (!is_boxed_fn_builder<seed_t>::value) ),
        "trait: is_boxed_fn_builder distinguishes boxed from typed builders");

    // extractors
    record_assertion(
        verdict,
        ( std::is_same<fn_builder_input_type_t<restyled_t>, int>::value &&
          std::is_same<
               fn_builder_current_type_t<restyled_t>, std::string>::value ),
        "trait: input/current type extractors track a type-changing chain");

    // mapper / predicate
    record_assertion(verdict,
                     ( (is_fn_builder_mapper<DFnDouble, int>::value) &&
                       (!is_fn_builder_mapper<DFnStringOnly, int>::value) ),
                     "trait: is_fn_builder_mapper detects valid mappers");
    record_assertion(
        verdict,
        ( (is_fn_builder_predicate<fn_is_even, int>::value) &&
          (!is_fn_builder_predicate<fn_to_string, int>::value) ),
        "trait: is_fn_builder_predicate requires a bool-convertible result");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    record_assertion(verdict,
                     ( (is_fn_builder_v<mapped_t>) &&
                       (!is_fn_builder_v<double>) ),
                     "trait: is_fn_builder_v matches the struct form");
    record_assertion(
        verdict,
        ( (is_fn_builder_predicate_v<fn_is_even, int>) &&
          (!is_fn_builder_predicate_v<DFnStringOnly, int>) ),
        "trait: is_fn_builder_predicate_v matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    record_assertion(verdict,
                     ( (fn_builder_type<seed_t>) &&
                       (!fn_builder_type<int>) ),
                     "trait: fn_builder_type concept matches is_fn_builder");
    record_assertion(verdict,
                     ( fn_builder_mapper_for<DFnDouble, int> &&
                       fn_builder_predicate_for<fn_is_even, int> ),
                     "trait: mapper/predicate concepts match their traits");
#endif

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
