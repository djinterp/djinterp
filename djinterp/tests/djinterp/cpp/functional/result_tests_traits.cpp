/*******************************************************************************
* djinterp [functional]                                  result_tests_traits.cpp
*
* SFINAE structural trait tests for result.hpp section 2:
*   is_result<T>, result_value_type<R> / result_error_type<R>,
*   is_result_value_mapper<F, T>, is_result_error_mapper<F, E>, the
*   variable-template shorthands, and the C++20 concept parallels
*   (result_type / result_value_mapper_for / result_error_mapper_for).
*
*   Compile-time guarantees are asserted at file scope via static_assert; the
* runtime section mirrors them so the counts roll into the report and the
* gated variable-template / concept paths are exercised when available.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/result_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./result_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using ri = DResult<int, std::string>;

// ---- is_result (structural), always available ----
D_STATIC_ASSERT(is_result<ri>::value,
                "is_result: result<int,string> is a result");
D_STATIC_ASSERT(is_result<const ri&>::value,
                "is_result: cv/ref-qualified result is still a result");
D_STATIC_ASSERT((is_result<DResult<std::string, int>>::value),
                "is_result: order-swapped result is a result");
D_STATIC_ASSERT(!is_result<int>::value,
                "is_result: int is not a result");
D_STATIC_ASSERT(!is_result<std::string>::value,
                "is_result: string is not a result");

// ---- type extractors ----
D_STATIC_ASSERT((std::is_same<result_value_type_t<ri>, int>::value),
                "result_value_type_t: yields the success type");
D_STATIC_ASSERT((std::is_same<result_error_type_t<ri>, std::string>::value),
                "result_error_type_t: yields the error type");
D_STATIC_ASSERT((std::is_same<result_value_type_t<const ri&>, int>::value),
                "result_value_type_t: decays cv/ref before extracting");

// ---- mapper traits ----
D_STATIC_ASSERT((is_result_value_mapper<DFnDouble, int>::value),
                "is_result_value_mapper: int->int callable is a value mapper");
D_STATIC_ASSERT((is_result_value_mapper<fn_to_string, int>::value),
                "is_result_value_mapper: int->string callable is a value "
                "mapper");
D_STATIC_ASSERT(
    (!is_result_value_mapper<DFnStringOnly, int>::value),
    "is_result_value_mapper: string-only callable is not callable with int");
D_STATIC_ASSERT((!is_result_value_mapper<int, int>::value),
                "is_result_value_mapper: a non-callable is not a value mapper");

D_STATIC_ASSERT(
    (is_result_error_mapper<DFnErrLen, std::string>::value),
    "is_result_error_mapper: string->size_t callable is an error mapper");
D_STATIC_ASSERT(
    (is_result_error_mapper<DFnErrPrefix, std::string>::value),
    "is_result_error_mapper: string->string callable is an error mapper");
D_STATIC_ASSERT(
    (!is_result_error_mapper<DFnDouble, std::string>::value),
    "is_result_error_mapper: int-only callable is not callable with string");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
D_STATIC_ASSERT(is_result_v<ri>,
                "is_result_v: positive");
D_STATIC_ASSERT(!is_result_v<int>,
                "is_result_v: negative");
D_STATIC_ASSERT((is_result_value_mapper_v<DFnDouble, int>),
                "is_result_value_mapper_v: positive");
D_STATIC_ASSERT((!is_result_value_mapper_v<DFnStringOnly, int>),
                "is_result_value_mapper_v: negative");
D_STATIC_ASSERT((is_result_error_mapper_v<DFnErrLen, std::string>),
                "is_result_error_mapper_v: positive");
D_STATIC_ASSERT((!is_result_error_mapper_v<DFnDouble, std::string>),
                "is_result_error_mapper_v: negative");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
D_STATIC_ASSERT(result_type<ri>,
                "result_type: positive");
D_STATIC_ASSERT(!result_type<int>,
                "result_type: negative");
D_STATIC_ASSERT((result_value_mapper_for<DFnDouble, int>),
                "result_value_mapper_for: positive");
D_STATIC_ASSERT((!result_value_mapper_for<DFnStringOnly, int>),
                "result_value_mapper_for: negative");
D_STATIC_ASSERT((result_error_mapper_for<DFnErrLen, std::string>),
                "result_error_mapper_for: positive");
D_STATIC_ASSERT((!result_error_mapper_for<DFnDouble, std::string>),
                "result_error_mapper_for: negative");
#endif

/*
test_traits
  The traits of a result, on results and on types that are none.
*/
bool
test_traits()
{
    bool verdict = true;

    // ---- is_result ----
    record_assertion(verdict,
                     is_result<ri>::value,
                     "trait: is_result true for result<int,string>");
    record_assertion(verdict,
                     is_result<const ri&>::value,
                     "trait: is_result strips cv/ref before matching");
    record_assertion(verdict,
                     !is_result<int>::value,
                     "trait: is_result false for a plain value type");

    // ---- extractors ----
    record_assertion(verdict,
                     std::is_same<result_value_type_t<ri>, int>::value,
                     "trait: result_value_type_t yields the success type");
    record_assertion(verdict,
                     std::is_same<result_error_type_t<ri>, std::string>::value,
                     "trait: result_error_type_t yields the error type");

    // ---- mappers ----
    record_assertion(
        verdict,
        is_result_value_mapper<DFnDouble, int>::value,
        "trait: is_result_value_mapper true for an int->int callable");
    record_assertion(
        verdict,
        !is_result_value_mapper<DFnStringOnly, int>::value,
        "trait: is_result_value_mapper false when not callable with int");
    record_assertion(
        verdict,
        is_result_error_mapper<DFnErrLen, std::string>::value,
        "trait: is_result_error_mapper true for a string->size_t callable");
    record_assertion(
        verdict,
        !is_result_error_mapper<DFnDouble, std::string>::value,
        "trait: is_result_error_mapper false when not callable with string");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    record_assertion(verdict,
                     ( (is_result_v<ri>) &&
                       (!is_result_v<int>) ),
                     "trait: is_result_v matches the struct form");
    record_assertion(verdict,
                     ( (is_result_value_mapper_v<DFnDouble, int>) &&
                       (!is_result_value_mapper_v<DFnStringOnly, int>) ),
                     "trait: is_result_value_mapper_v matches the struct form");
    record_assertion(verdict,
                     ( (is_result_error_mapper_v<DFnErrLen, std::string>) &&
                       (!is_result_error_mapper_v<DFnDouble, std::string>) ),
                     "trait: is_result_error_mapper_v matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    record_assertion(verdict,
                     ( (result_type<ri>) &&
                       (!result_type<int>) ),
                     "trait: result_type concept matches is_result");
    record_assertion(
        verdict,
        ( (result_value_mapper_for<DFnDouble, int>) &&
          (!result_value_mapper_for<DFnStringOnly, int>) ),
        "trait: result_value_mapper_for concept matches the trait");
    record_assertion(
        verdict,
        ( (result_error_mapper_for<DFnErrLen, std::string>) &&
          (!result_error_mapper_for<DFnDouble, std::string>) ),
        "trait: result_error_mapper_for concept matches the trait");
#endif

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
