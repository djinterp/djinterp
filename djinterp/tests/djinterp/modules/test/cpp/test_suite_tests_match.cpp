/*******************************************************************************
* djinterp [test]                                     test_suite_tests_match.cpp
*
* test_suite.h from C++, section 13: cpp/test_match.hpp's matcher objects,
* each matcher's verdict and description, and D_TEST_EXPECT_MATCH under the
* C++ face's runner, its value shown, a container's elements included.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_match.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <list>    // std::list
#include <string>  // std::string
#include <vector>  // std::vector
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

/*
tests_suite_match_cpp_matchers
  Each matcher.
  Tests the following:
  - numbers near by an absolute, relative and ULP tolerance; comparisons;
    ranges
  - strings and containers by contains; strings by starts, ends and glob
  - sizes, every element, the elements in order
  - all_of, any_of and not_, and each one's description
*/
bool
tests_suite_match_cpp_matchers()
{
    namespace dt = ::djinterp::test;

    const std::vector<int>       ranks = { 1, 4, 9 };
    const std::list<std::string> names = { "alpha", "beta" };
    const std::string            text  = "a timeout here";

    D_TEST_EXPECT(dt::near_abs(0.3, 1e-12).matches(0.1 + 0.2));
    D_TEST_EXPECT(!dt::near_abs(0.3, 1e-3).matches(0.31));
    D_TEST_EXPECT(dt::near_rel(100.0, 0.01).matches(100.5));
    D_TEST_EXPECT(dt::near_ulps(1.0, 0).matches(1.0));
    D_TEST_EXPECT( (dt::gt(3).matches(4))   &&
                   (!dt::le(3).matches(4))  &&
                   (dt::ne(3).matches(4)) );
    D_TEST_EXPECT( (dt::in_range(1, 10).matches(10)) &&
                   (!dt::in_range(1, 10).matches(11)) );
    D_TEST_EXPECT( (dt::contains("time").matches(text))  &&
                   (dt::contains(4).matches(ranks))      &&
                   (!dt::contains(5).matches(ranks)) );
    D_TEST_EXPECT( (dt::starts_with("a t").matches(text))         &&
                   (dt::ends_with("here").matches(text.c_str()))  &&
                   (dt::matches_glob("a*here").matches(text)) );
    D_TEST_EXPECT( (dt::size_is(3).matches(ranks))          &&
                   (dt::is_empty().matches(std::string()))  &&
                   (!dt::is_empty().matches(names)) );
    D_TEST_EXPECT( (dt::each(dt::gt(0)).matches(ranks)) &&
                   (!dt::each(dt::lt(5)).matches(ranks)) );
    D_TEST_EXPECT( (dt::elements_are("alpha", "beta").matches(names)) &&
                   (!dt::elements_are(1, 4).matches(ranks)) );
    D_TEST_EXPECT( (dt::all_of(dt::gt(0), dt::lt(10)).matches(5))  &&
                   (dt::any_of(dt::lt(0), dt::gt(4)).matches(5))   &&
                   (dt::not_(dt::eq(5)).matches(6)) );
    D_TEST_EXPECT(dt::all_of(dt::gt(0), dt::lt(10)).describe() ==
                  "(is > 0) and (is < 10)");
    D_TEST_EXPECT(dt::each(dt::in_range(1, 10)).describe() ==
                  "each (is in [1, 10])");
    D_TEST_EXPECT(dt::elements_are(1, 4).describe() ==
                  "has elements {1, 4}");

    return true;
}

// the inner test, whose checks fail
static bool
suite_inner_match_fails()
{
    namespace dt = ::djinterp::test;

    const std::vector<int> ranks = { 1, 40, 9 };

    D_TEST_EXPECT_MATCH(ranks, dt::each(dt::in_range(1, 10)));
    D_TEST_REQUIRE_MATCH(std::string("x."), dt::not_(dt::ends_with(".")));
    D_TEST_EXPECT(false);

    return true;
}

/*
tests_suite_match_cpp_run
  D_TEST_EXPECT_MATCH under run_test.
  Tests the following:
  - a failing match fails the test, its line the value's text and what the
    matcher wanted
  - the value is shown beneath it, a container by its elements
  - D_TEST_REQUIRE_MATCH ends the test
*/
bool
tests_suite_match_cpp_run()
{
    ::djinterp::test::DTestSpec spec;

    spec.name = "fails";
    spec.fn   = &suite_inner_match_fails;

    const ::djinterp::test::DTestRun run  = ::djinterp::test::run_test(spec);
    bool                             line = false;
    bool                             each = false;

    // the failure's line, and its value
    for (const std::string& said : run.said)
    {
        line = ( (line) ||
                 (said.find("ranks each (is in [1, 10])") !=
                  std::string::npos) );
        each = ( (each) ||
                 (said.find("{1, 40, 9}") != std::string::npos) );
    }

    D_TEST_EXPECT(run.status == ::djinterp::test::DTestStatus::failed);
    D_TEST_EXPECT( (run.checks == 2) &&
                   (run.checks_failed == 2) );
    D_TEST_EXPECT(line);
    D_TEST_EXPECT(each);

    return true;
}

NS_END  // testing
NS_END  // djinterp
