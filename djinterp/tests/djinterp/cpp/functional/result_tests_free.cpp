/*******************************************************************************
* djinterp [functional]                                    result_tests_free.cpp
*
* Free-function helper tests for result.hpp section 6:
*   test_collect - container of DResult<T, E> -> DResult<vector<T>, E>: ok iff
*                   every element is ok, else the first err (short-circuit).
*   test_combine - combine two results via a binary function; ok iff both
*                   ok, else the first err.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/functional/result_tests_free.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.07.08
*                                                            revised: 2026.12.29
*******************************************************************************/

// std
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "./result_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

using ri = DResult<int, std::string>;

/*
test_collect
  Container of DResult<T, E> -> DResult<vector<T>, E>: ok iff every element is
ok, else the first err (short-circuit).
*/
bool
test_collect()
{
    bool verdict = true;

    // all ok -> ok(vector) preserving order
    std::vector<ri> all_ok;
    all_ok.push_back(ok<int, std::string>(1));
    all_ok.push_back(ok<int, std::string>(2));
    all_ok.push_back(ok<int, std::string>(3));

    DResult<std::vector<int>, std::string> collected = collect(all_ok);
    bool ok_case = ( (collected.is_ok())              &&
                     (collected.value().size() == 3)  &&
                     (collected.value()[0] == 1)      &&
                     (collected.value()[1] == 2)      &&
                     (collected.value()[2] == 3) );
    record_assertion(verdict,
                     ok_case,
                     "collect: all-ok yields ok(vector) in order");

    // first err short-circuits and is returned
    std::vector<ri> with_err;
    with_err.push_back(ok<int, std::string>(1));
    with_err.push_back(err<int, std::string>("stop"));
    with_err.push_back(ok<int, std::string>(3));

    DResult<std::vector<int>, std::string> short_circuit = collect(with_err);
    record_assertion(verdict,
                     ( (short_circuit.is_err()) &&
                       (short_circuit.error() == "stop") ),
                     "collect: first err short-circuits the collection");

    // empty container -> ok(empty vector) (vacuously all ok)
    std::vector<ri> empty_in;
    DResult<std::vector<int>, std::string> empty_collected = collect(empty_in);
    record_assertion(verdict,
                     ( (empty_collected.is_ok()) &&
                       (empty_collected.value().empty()) ),
                     "collect: empty input yields ok(empty vector)");

    return verdict;
}

/*
test_combine
  Combine two results via a binary function; ok iff both ok, else the first
err.
*/
bool
test_combine()
{
    bool verdict = true;

    ri a = ok<int, std::string>(3);
    ri b = ok<int, std::string>(4);
    ri ea = err<int, std::string>("left");
    ri eb = err<int, std::string>("right");

    // both ok -> ok(f(a, b))
    DResult<int, std::string> sum = combine(a,
                                            b,
                                            DFnAdd());
    record_assertion(verdict,
                     ( (sum.is_ok()) &&
                       (sum.value() == 7) ),
                     "combine: both ok combines via the function");

    // left err -> that err (function not invoked)
    DResult<int, std::string> left_err = combine(ea,
                                                 b,
                                                 DFnAdd());
    record_assertion(verdict,
                     ( (left_err.is_err()) &&
                       (left_err.error() == "left") ),
                     "combine: left err short-circuits");

    // left ok, right err -> right err
    DResult<int, std::string> right_err = combine(a,
                                                  eb,
                                                  DFnAdd());
    record_assertion(verdict,
                     ( (right_err.is_err()) &&
                       (right_err.error() == "right") ),
                     "combine: right err is returned when left is ok");

    // both err -> first (left) err wins
    DResult<int, std::string> both_err = combine(ea,
                                                 eb,
                                                 DFnAdd());
    record_assertion(verdict,
                     ( (both_err.is_err()) &&
                       (both_err.error() == "left") ),
                     "combine: with both err, the left error wins");

    return verdict;
}

NS_END  // testing
NS_END  // djinterp
