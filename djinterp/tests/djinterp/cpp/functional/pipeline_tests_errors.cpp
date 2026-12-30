/*******************************************************************************
* djinterp [functional]                                pipeline_tests_errors.cpp
*
* Error-propagation tests. An errored pipeline (from error(code)) carries its
* state through the chainable operations and short-circuits the queries.
*
*   test_error_propagation - map/filter/take/slice/partition/zip_with carry
*                             the error and code; fold returns init; for_each
*                             no-ops; any/all/none/count and group_by take
*                             their documented errored-pipeline values. Note
*                             in particular that all() on an errored pipeline
*                             is false (not vacuously true).
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/pipeline_tests_errors.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <map>      // std::map
#include <utility>  // std::pair
#include <vector>   // std::vector
// djinterp
#include "./pipeline_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using pi = DFunctionPipeline<int>;

/*
test_error_propagation
  Map/filter/take/slice/partition/zip_with carry the error and code; fold
returns init; for_each no-ops; any/all/none/count and group_by take their
documented errored-pipeline values. Note in particular that all() on an
errored pipeline is false (not vacuously true).
*/
bool
test_error_propagation()
{
    bool verdict = true;

    const int code = 99;

    // map propagates the error and code into the new element type
    DFunctionPipeline<int> mapped = pi::error(code).map(DFnDouble{});
    record_assertion(verdict,
                     ( (mapped.has_error()) &&
                       (mapped.error_code() == code) ),
                     "error: map propagates the error and code");

    // filter propagates
    pi filtered = pi::error(code).filter(fn_is_even{});
    record_assertion(verdict,
                     ( (filtered.has_error()) &&
                       (filtered.error_code() == code) ),
                     "error: filter propagates the error");

    // take propagates
    pi taken = pi::error(code).take(3);
    record_assertion(verdict,
                     ( (taken.has_error()) &&
                       (taken.error_code() == code) ),
                     "error: take propagates the error");

    // reversed / sorted / distinct propagate
    record_assertion(verdict,
                     ( (pi::error(code).reversed().has_error())  &&
                       (pi::error(code).sorted().has_error())    &&
                       (pi::error(code).distinct().has_error()) ),
                     "error: reversed / sorted / distinct propagate the error");

    // fold returns the init unchanged
    record_assertion(verdict,
                     pi::error(code).fold(5,
                                          DFnAdd{}) == 5,
                     "error: fold returns the initial value");

    // for_each is a no-op and returns the same (errored) pipeline
    long sink = 0;
    pi errored = pi::error(code);
    const pi& same = errored.for_each(accumulate_into(&sink));
    record_assertion(verdict,
                     ( (sink == 0) &&
                       (&same == &errored) ),
                     "error: for_each performs no work on an errored pipeline");

    // query short-circuits: any=false, all=false (NOT vacuously true),
    // none=true, count=0
    record_assertion(
        verdict,
        ( (pi::error(code).any(fn_is_even{}) == false)  &&
          (pi::error(code).all(fn_is_even{}) == false)  &&
          (pi::error(code).none(fn_is_even{}) == true)  &&
          (pi::error(code).count(fn_is_even{}) == 0u) ),
        "error: any/all/none/count take their errored values (all is false)");

    // group_by yields an empty map
    std::map<int, std::vector<int>> g = pi::error(code).group_by(DFnParity{});
    record_assertion(verdict,
                     g.empty(),
                     "error: group_by yields an empty map");

    // partition_pipe yields a pair of errored pipelines
    std::pair<pi, pi> parts = pi::error(code).partition_pipe(fn_is_even{});
    record_assertion(verdict,
                     ( (parts.first.has_error())           &&
                       (parts.first.error_code() == code)  &&
                       (parts.second.has_error())          &&
                       (parts.second.error_code() == code) ),
                     "error: partition_pipe yields two errored pipelines");

    // zip_with: a healthy pipeline zipped against an errored one inherits the
    // errored operand's code
    DFunctionPipeline<int> zipped = pi::from({ 1, 2 }).zip_with(pi::error(code),
                                                                DFnMul{});
    record_assertion(verdict,
                     ( (zipped.has_error()) &&
                       (zipped.error_code() == code) ),
                     "error: zip_with propagates an errored operand's code");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
