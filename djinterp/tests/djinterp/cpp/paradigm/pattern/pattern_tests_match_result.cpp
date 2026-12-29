/*******************************************************************************
* djinterp [paradigm]                             pattern_tests_match_result.cpp
*
*   The match result (section 3): DPatternMatchResult carries the matched
* flag, a status code, and the capture map. Covers its three constructors
* (default, success, failure) and the explicit bool conversion.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/paradigm/pattern/pattern_tests_match_result.cpp
* link(s):   TBA
* author(s): TBA                                             created: 2026.07.11
*                                                            revised: 2026.12.28
*******************************************************************************/

// std
#include <string>   // std::string
#include <utility>  // std::move
// djinterp
#include "pattern_tests.hpp"  // the suite's declarations


NS_DJINTERP
NS_TESTING

namespace
{
    using DCmap = DPatternCaptureMap<std::string, int>;
    using DMres = DPatternMatchResult<std::string, int>;
}

/*
tests_match_result_default
  Verifies the default-constructed result.
  Tests the following:
  - matched is false, status is NoMatch, captures are empty
*/
bool
tests_match_result_default()
{
    DMres r;

    bool ok = true;

    ok = ( (ok) &&
           (!r.m_matched) );
    ok = ( (ok) &&
           (r.m_status == DPatternStatusNoMatch) );
    ok = ( (ok) &&
           (r.m_captures.empty()) );

    return ok;
}

/*
tests_match_result_success
  Verifies the capture-map (success) constructor.
  Tests the following:
  - matched is true and status is Ok
*/
bool
tests_match_result_success()
{
    DCmap c;
    c.set("k",
          1);

    DMres r(std::move(c));

    bool ok = true;

    ok = ( (ok) &&
           (r.m_matched) );
    ok = ( (ok) &&
           (r.m_status == DPatternStatusOk) );

    return ok;
}

/*
tests_match_result_failure
  Verifies the status (failure) constructor.
  Tests the following:
  - matched is false and the supplied status code is stored
  - captures are empty
*/
bool
tests_match_result_failure()
{
    DMres r(DPatternStatusMalformed);

    bool ok = true;

    ok = ( (ok) &&
           (!r.m_matched) );
    ok = ( (ok) &&
           (r.m_status == DPatternStatusMalformed) );
    ok = ( (ok) &&
           (r.m_captures.empty()) );

    return ok;
}

/*
tests_match_result_operator_bool
  Verifies the explicit bool conversion.
  Tests the following:
  - a matched result converts to true
  - an unmatched result converts to false
*/
bool
tests_match_result_operator_bool()
{
    DMres good(DCmap{});
    DMres bad(DPatternStatusNoMatch);

    bool ok = true;

    ok = ( (ok) &&
           (static_cast<bool>(good)) );
    ok = ( (ok) &&
           (!static_cast<bool>(bad)) );

    // usable directly in a boolean context
    if (good)
    {
        ok = ( (ok) &&
               (true) );
    }
    else
    {
        ok = false;
    }

    if (bad)
    {
        ok = false;
    }

    return ok;
}

/*
tests_match_result_captures
  Verifies the capture map is carried by a success result.
  Tests the following:
  - the bindings placed in the success map are retrievable from the result
*/
bool
tests_match_result_captures()
{
    DCmap c;
    c.set("a",
          11).set("b",
                  22);

    DMres r(std::move(c));

    bool ok = true;

    ok = ( (ok) &&
           (r.m_captures.size() == 2) );
    ok = ( (ok) &&
           (*r.m_captures.find("a") == 11) );
    ok = ( (ok) &&
           (*r.m_captures.find("b") == 22) );

    return ok;
}

NS_END  // testing
NS_END  // djinterp
