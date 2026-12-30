/*******************************************************************************
* djinterp [functional]                             result_tests_conversions.cpp
*
* maybe-conversion tests for DResult<T, E>: the ok() / err() member accessors
* (section 1) and the free to_maybe (section 6).
*
*   test_conversions - DResult::ok(), DResult::err(), and to_maybe across both
*                       branches.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/result_tests_conversions.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>  // std::string
// djinterp
#include "./result_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using ri = DResult<int, std::string>;

/*
test_conversions
  DResult::ok(), DResult::err(), and to_maybe across both branches.
*/
bool
test_conversions()
{
    bool verdict = true;

    ri okv  = ok<int, std::string>(5);
    ri errv = err<int, std::string>("bad");

    // ok(): ok -> just(value), err -> nothing
    DMaybe<int> ok_just = okv.ok();
    record_assertion(verdict,
                     ( (ok_just.has_value()) &&
                       (ok_just.value() == 5) ),
                     "convert: ok().ok() yields just(value)");

    DMaybe<int> ok_none = errv.ok();
    record_assertion(verdict,
                     !ok_none.has_value(),
                     "convert: err().ok() yields nothing");

    // err(): err -> just(error), ok -> nothing
    DMaybe<std::string> err_just = errv.err();
    record_assertion(verdict,
                     ( (err_just.has_value()) &&
                       (err_just.value() == "bad") ),
                     "convert: err().err() yields just(error)");

    DMaybe<std::string> err_none = okv.err();
    record_assertion(verdict,
                     !err_none.has_value(),
                     "convert: ok().err() yields nothing");

    // free to_maybe: discards the error, mirrors DResult::ok()
    DMaybe<int> tm_ok = to_maybe(okv);
    record_assertion(verdict,
                     ( (tm_ok.has_value()) &&
                       (tm_ok.value() == 5) ),
                     "convert: to_maybe(ok) yields just(value)");

    DMaybe<int> tm_err = to_maybe(errv);
    record_assertion(verdict,
                     !tm_err.has_value(),
                     "convert: to_maybe(err) yields nothing");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
