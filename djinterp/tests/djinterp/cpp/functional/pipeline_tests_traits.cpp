/*******************************************************************************
* djinterp [functional]                                pipeline_tests_traits.cpp
*
* SFINAE structural trait & concept tests for pipeline.hpp section 3:
*   is_pipeline, pipeline_value_type, is_pipeline_mapper, is_pipeline_predicate,
*   the variable-template shorthands, and the C++20 concept parallels
*   (pipeline_type / pipeline_mapper_for / pipeline_predicate_for).
*
*   Compile-time guarantees are asserted at file scope via static_assert; the
* runtime section mirrors them so the counts roll into the report and the
* gated variable-template / concept paths are exercised when available.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/pipeline_tests_traits.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>       // std::string
#include <type_traits>  // std::is_same
#include <vector>       // std::vector
// djinterp
#include "../../../../inc/djinterp/cpp/djinterp.hpp"  // framework root
#include "./pipeline_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using pi = DFunctionPipeline<int>;

// ---- is_pipeline (structural) ----
D_STATIC_ASSERT(is_pipeline<pi>::value,
                "is_pipeline: function_pipeline<int> is a pipeline");
D_STATIC_ASSERT(is_pipeline<const pi&>::value,
                "is_pipeline: cv/ref-qualified pipeline is still a pipeline");
D_STATIC_ASSERT(is_pipeline<DFunctionPipeline<std::string>>::value,
                "is_pipeline: pipeline over another element type is a "
                "pipeline");
D_STATIC_ASSERT(!is_pipeline<int>::value,
                "is_pipeline: int is not a pipeline");
D_STATIC_ASSERT(!is_pipeline<std::vector<int>>::value,
                "is_pipeline: a vector is not a pipeline");

// ---- pipeline_value_type ----
D_STATIC_ASSERT((std::is_same<pipeline_value_type_t<pi>, int>::value),
                "pipeline_value_type_t: yields the element type");
D_STATIC_ASSERT((std::is_same<pipeline_value_type_t<const pi&>, int>::value),
                "pipeline_value_type_t: decays cv/ref before extracting");
D_STATIC_ASSERT(
    (std::is_same<pipeline_value_type_t<DFunctionPipeline<std::string>>,
                  std::string>::value),
    "pipeline_value_type_t: tracks the element type");

// ---- is_pipeline_mapper ----
D_STATIC_ASSERT((is_pipeline_mapper<DFnDouble, int>::value),
                "is_pipeline_mapper: int->int callable is a mapper over int");
D_STATIC_ASSERT((is_pipeline_mapper<fn_to_string, int>::value),
                "is_pipeline_mapper: int->string callable is a mapper over "
                "int");
D_STATIC_ASSERT(
    (!is_pipeline_mapper<DFnStringOnly, int>::value),
    "is_pipeline_mapper: string-only callable is not a mapper over int");
D_STATIC_ASSERT((!is_pipeline_mapper<int, int>::value),
                "is_pipeline_mapper: a non-callable is not a mapper");

// ---- is_pipeline_predicate ----
D_STATIC_ASSERT((is_pipeline_predicate<fn_is_even, int>::value),
                "is_pipeline_predicate: bool-returning callable is a "
                "predicate");
D_STATIC_ASSERT(
    (!is_pipeline_predicate<fn_to_string, int>::value),
    "is_pipeline_predicate: non-bool-convertible result is not a predicate");
D_STATIC_ASSERT(
    (!is_pipeline_predicate<DFnStringOnly, int>::value),
    "is_pipeline_predicate: not callable with int is not a predicate");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
D_STATIC_ASSERT(( is_pipeline_v<pi> &&
                  !is_pipeline_v<int> ),
                "is_pipeline_v: matches the struct form");
D_STATIC_ASSERT(( is_pipeline_mapper_v<DFnDouble, int> &&
                  !is_pipeline_mapper_v<DFnStringOnly, int> ),
                "is_pipeline_mapper_v: matches the struct form");
D_STATIC_ASSERT(( is_pipeline_predicate_v<fn_is_even, int> &&
                  !is_pipeline_predicate_v<fn_to_string, int> ),
                "is_pipeline_predicate_v: matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
D_STATIC_ASSERT(( pipeline_type<pi> &&
                  !pipeline_type<int> ),
                "pipeline_type: concept matches is_pipeline");
D_STATIC_ASSERT(( pipeline_mapper_for<DFnDouble, int> &&
                  !pipeline_mapper_for<DFnStringOnly, int> ),
                "pipeline_mapper_for: concept matches is_pipeline_mapper");
D_STATIC_ASSERT(( pipeline_predicate_for<fn_is_even, int> &&
                  !pipeline_predicate_for<fn_to_string, int> ),
                "pipeline_predicate_for: concept matches "
                "is_pipeline_predicate");
#endif

/*
test_traits
  The traits of a pipeline, on pipelines and on types that are none.
*/
bool
test_traits()
{
    bool verdict = true;

    // is_pipeline
    record_assertion(verdict,
                     ( (is_pipeline<pi>::value) &&
                       (!is_pipeline<int>::value) ),
                     "trait: is_pipeline distinguishes pipelines from scalars");
    record_assertion(verdict,
                     is_pipeline<const pi&>::value,
                     "trait: is_pipeline strips cv/ref before matching");

    // pipeline_value_type
    record_assertion(verdict,
                     std::is_same<pipeline_value_type_t<pi>, int>::value,
                     "trait: pipeline_value_type_t extracts the element type");

    // mapper
    record_assertion(verdict,
                     ( (is_pipeline_mapper<DFnDouble, int>::value) &&
                       (!is_pipeline_mapper<DFnStringOnly, int>::value) ),
                     "trait: is_pipeline_mapper detects valid mappers");

    // predicate
    record_assertion(
        verdict,
        ( (is_pipeline_predicate<fn_is_even, int>::value) &&
          (!is_pipeline_predicate<fn_to_string, int>::value) ),
        "trait: is_pipeline_predicate requires a bool-convertible result");

#if D_ENV_CPP_FEATURE_LANG_VARIABLE_TEMPLATES
    record_assertion(verdict,
                     ( (is_pipeline_v<pi>) &&
                       (!is_pipeline_v<double>) ),
                     "trait: is_pipeline_v matches the struct form");
    record_assertion(verdict,
                     ( (is_pipeline_predicate_v<fn_is_even, int>) &&
                       (!is_pipeline_predicate_v<DFnStringOnly, int>) ),
                     "trait: is_pipeline_predicate_v matches the struct form");
#endif

#if D_ENV_CPP_FEATURE_LANG_CONCEPTS
    record_assertion(verdict,
                     ( (pipeline_type<pi>) &&
                       (!pipeline_type<int>) ),
                     "trait: pipeline_type concept matches is_pipeline");
    record_assertion(verdict,
                     ( pipeline_mapper_for<DFnDouble, int> &&
                       pipeline_predicate_for<fn_is_even, int> ),
                     "trait: mapper/predicate concepts match their traits");
#endif

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
