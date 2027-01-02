/*******************************************************************************
* djinterp [functional]                               result_tests_transform.cpp
*
* Transform / fluent method tests for DResult<T, E> (section 1 methods that
* map or thread the active branch).
*
*   test_map      - value-side map: applies on ok, propagates error on err,
*                    incl. type-changing map.
*   test_map_err  - error-side map: applies on err, propagates value on ok,
*                    incl. type-changing map.
*   test_and_then - monadic bind on ok; err short-circuits without invoking;
*                    inner err propagates.
*   test_or_else  - ok passes through; err invokes recovery (to ok or to a
*                    different err).
*   test_match    - pattern-match dispatch across ok / err arms.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/result_tests_transform.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "./result_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using ri = DResult<int, std::string>;

/*
test_map
  Value-side map: applies on ok, propagates error on err, incl. type-changing
map.
*/
bool
test_map()
{
    bool verdict = true;

    // ok: function applied
    ri ok_in = ok<int, std::string>(5);
    DResult<int, std::string> doubled = ok_in.map(DFnDouble());
    record_assertion(verdict,
                     ( (doubled.is_ok()) &&
                       (doubled.value() == 10) ),
                     "map: applies to the ok value");

    // err: error propagates unchanged, value type still changes
    ri err_in = err<int, std::string>("bad");
    DResult<int, std::string> mapped_err = err_in.map(DFnDouble());
    record_assertion(verdict,
                     ( (mapped_err.is_err()) &&
                       (mapped_err.error() == "bad") ),
                     "map: propagates the error unchanged");

    // type-changing map (int -> std::string)
    DResult<std::string, std::string> as_str = ok_in.map(fn_to_string());
    record_assertion(verdict,
                     ( (as_str.is_ok()) &&
                       (as_str.value() == "5") ),
                     "map: changes the value type");

    return verdict;
}

/*
test_map_err
  Error-side map: applies on err, propagates value on ok, incl. type-changing
map.
*/
bool
test_map_err()
{
    bool verdict = true;

    // err: function applied, type-changing (std::string -> std::size_t)
    ri err_in = err<int, std::string>("hello");
    DResult<int, std::size_t> mapped = err_in.map_err(DFnErrLen());
    record_assertion(verdict,
                     ( (mapped.is_err()) &&
                       (mapped.error() == 5u) ),
                     "map_err: transforms the error side");

    // ok: value propagates unchanged
    ri ok_in = ok<int, std::string>(3);
    DResult<int, std::size_t> ok_through = ok_in.map_err(DFnErrLen());
    record_assertion(verdict,
                     ( (ok_through.is_ok()) &&
                       (ok_through.value() == 3) ),
                     "map_err: propagates the ok value unchanged");

    // same-type error transform
    DResult<int, std::string> tagged = err_in.map_err(DFnErrPrefix());
    record_assertion(verdict,
                     ( (tagged.is_err()) &&
                       (tagged.error() == "E:hello") ),
                     "map_err: same-type error transform");

    return verdict;
}

/*
test_and_then
  Monadic bind on ok; err short-circuits without invoking; inner err
propagates.
*/
bool
test_and_then()
{
    bool verdict = true;

    // ok + inner ok
    ri even = ok<int, std::string>(8);
    ri r1 = even.and_then(DFnSafeHalve());
    record_assertion(verdict,
                     ( (r1.is_ok()) &&
                       (r1.value() == 4) ),
                     "and_then: ok threads through to inner ok");

    // ok + inner err
    ri odd = ok<int, std::string>(7);
    ri r2 = odd.and_then(DFnSafeHalve());
    record_assertion(verdict,
                     ( (r2.is_err()) &&
                       (r2.error() == "odd") ),
                     "and_then: inner err propagates");

    // err short-circuits (function not invoked, original error preserved)
    ri start_err = err<int, std::string>("start");
    ri r3 = start_err.and_then(DFnSafeHalve());
    record_assertion(verdict,
                     ( (r3.is_err()) &&
                       (r3.error() == "start") ),
                     "and_then: err short-circuits with original error");

    return verdict;
}

/*
test_or_else
  Ok passes through; err invokes recovery (to ok or to a different err).
*/
bool
test_or_else()
{
    bool verdict = true;

    // ok passes through unchanged (recovery not consulted)
    ri ok_in = ok<int, std::string>(5);
    ri r1 = ok_in.or_else(DFnRecoverZero());
    record_assertion(verdict,
                     ( (r1.is_ok()) &&
                       (r1.value() == 5) ),
                     "or_else: ok passes through unchanged");

    // err recovers to ok
    ri err_in = err<int, std::string>("fail");
    ri r2 = err_in.or_else(DFnRecoverZero());
    record_assertion(verdict,
                     ( (r2.is_ok()) &&
                       (r2.value() == 0) ),
                     "or_else: err recovers to an ok value");

    // err maps to a different err
    ri r3 = err_in.or_else(DFnRewrapErr());
    record_assertion(verdict,
                     ( (r3.is_err()) &&
                       (r3.error() == "wrapped:fail") ),
                     "or_else: err can map to a different error");

    return verdict;
}

/*
test_match
  Pattern-match dispatch across ok / err arms.
*/
bool
test_match()
{
    bool verdict = true;

    // ok arm
    ri          ok_in = ok<int, std::string>(42);
    std::string a = ok_in.match(DFnOkShow(),
                                DFnErrShow());
    record_assertion(verdict,
                     a == "ok:42",
                     "match: ok dispatches to the ok arm");

    // err arm
    ri          err_in = err<int, std::string>("nope");
    std::string b = err_in.match(DFnOkShow(),
                                 DFnErrShow());
    record_assertion(verdict,
                     b == "err:nope",
                     "match: err dispatches to the err arm");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
