/*******************************************************************************
* djinterp [test]                                    test_suite_tests_throws.cpp
*
* test_suite.h from C++, section 6: the exception checks of test_throws.hpp,
* each form run in an inner C suite, by the C++ face's run_test, and against
* a suite given.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_throws.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <map>        // std::map
#include <stdexcept>  // std::out_of_range, std::runtime_error, std::logic_error
#include <string>     // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test
#include "djinterp/modules/test/cpp/test_throws.hpp"    // under test


NS_DJINTERP
NS_TESTING

// the inner tests' helpers: each throws one kind of thing, or nothing
//------------------------------------------------------------------------------

// the type a test throws that is not a std::exception
struct suite_throws_odd
{
    int code;
};

static int
suite_throws_range(
    int _at
)
{
    const std::map<int, int> map{ { 1, 10 } };

    return map.at(_at);
}

static int
suite_throws_runtime()
{
    throw std::runtime_error("not a number: x");
}

static int
suite_throws_odd_one()
{
    throw suite_throws_odd{ 7 };
}

static int
suite_throws_none()
{
    return 3;
}

// suite_throws_reached
//   variable: how far the expecting inner test went.
static int suite_throws_reached = 0;

/*
suite_inner_throws_pass
  An inner test each of whose exception checks holds.
*/
static bool
suite_inner_throws_pass()
{
    D_TEST_REQUIRE_THROWS(suite_throws_range(2));
    D_TEST_REQUIRE_THROWS(suite_throws_odd_one());
    D_TEST_REQUIRE_THROWS_AS(suite_throws_range(2), std::out_of_range);
    D_TEST_REQUIRE_THROWS_AS(suite_throws_range(2), std::logic_error);
    D_TEST_REQUIRE_THROWS_AS(suite_throws_runtime(), std::exception);
    D_TEST_REQUIRE_THROWS_AS(suite_throws_odd_one(), suite_throws_odd);
    D_TEST_REQUIRE_THROWS_WITH(suite_throws_runtime(), "not a number: x");
    D_TEST_REQUIRE_NOTHROW(suite_throws_range(1));
    D_TEST_REQUIRE_NOTHROW(suite_throws_none());

    return true;
}

/*
suite_inner_throws_fail
  An inner test each of whose exception checks fails, a different way each;
it goes on to the end.
*/
static bool
suite_inner_throws_fail()
{
    const bool none  = D_TEST_EXPECT_THROWS(suite_throws_none());
    const bool other = D_TEST_EXPECT_THROWS_AS(suite_throws_runtime(),
                                               std::out_of_range);
    const bool odd   = D_TEST_EXPECT_THROWS_AS(suite_throws_odd_one(),
                                               std::exception);
    const bool what  = D_TEST_EXPECT_THROWS_WITH(suite_throws_runtime(),
                                                 "a number");
    const bool threw = D_TEST_EXPECT_NOTHROW(suite_throws_range(5));

    suite_throws_reached = ( (!none)   &&
                             (!other)  &&
                             (!odd)    &&
                             (!what)   &&
                             (!threw) ) ? 5 : -1;

    return true;
}

/*
suite_inner_throws_stop
  An inner test whose first REQUIRE fails, so its second is never made.
*/
static bool
suite_inner_throws_stop()
{
    D_TEST_REQUIRE_THROWS(suite_throws_none());
    D_TEST_REQUIRE_NOTHROW(suite_throws_none());

    return true;
}

/*
tests_suite_throws_pass
  Exception checks that hold.
  Tests the following:
  - THROWS catches a std::exception and something that is not one
  - THROWS_AS takes the type, a base of it, std::exception, and a type that
    is not a std::exception
  - THROWS_WITH compares what(); NOTHROW holds when nothing is thrown
  - nine checks, none failed, the test passed
*/
bool
tests_suite_throws_pass()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_throws_pass,
                                                     "checks that hold");

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_REQUIRE(summary.checks == 9);
    D_TEST_REQUIRE(summary.checks_failed == 0);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);

    return true;
}

/*
tests_suite_throws_fail
  Exception checks that fail, and what each says.
  Tests the following:
  - EXPECT gives each check's result and goes on: five made, five failed
  - each failure's text is the expression and what was asked, and its
    message what was found: no exception, another std::exception's what(),
    something that is not a std::exception, the what() that differs
*/
bool
tests_suite_throws_fail()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_throws_fail,
                                                     "checks that fail");

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    suite_throws_reached = 0;
    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_REQUIRE(suite_throws_reached == 5);
    D_TEST_REQUIRE(summary.checks == 5);
    D_TEST_REQUIRE(summary.checks_failed == 5);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(report.find("suite_throws_none() throws") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("no exception was thrown") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("suite_throws_runtime() throws "
                              "std::out_of_range") != std::string::npos);
    D_TEST_EXPECT(report.find("whose what() is \"not a number: x\"") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("something that is not a std::exception") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("its what() is \"not a number: x\", not "
                              "\"a number\"") != std::string::npos);
    D_TEST_EXPECT(report.find("suite_throws_range(5) does not throw") !=
                  std::string::npos);

    return true;
}

/*
tests_suite_throws_require
  REQUIRE returns from the test.
  Tests the following:
  - the failed REQUIRE is the test's one check; the one after it is never
    made
*/
bool
tests_suite_throws_require()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_throws_stop,
                                                     "a REQUIRE that fails");

    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_REQUIRE(summary.checks == 1);
    D_TEST_REQUIRE(summary.checks_failed == 1);

    return true;
}

/*
tests_suite_throws_cpp_run
  The checks under the C++ face's runner, through its check sink.
  Tests the following:
  - run_test counts the passing test's nine checks, and fails the failing
    test with its five, each failure's message in what it said
*/
bool
tests_suite_throws_cpp_run()
{
    ::djinterp::test::DTestSpec pass;
    ::djinterp::test::DTestSpec fail;

    pass.name = "pass";
    pass.fn   = &suite_inner_throws_pass;
    fail.name = "fail";
    fail.fn   = &suite_inner_throws_fail;

    const ::djinterp::test::DTestRun held = ::djinterp::test::run_test(pass);
    const ::djinterp::test::DTestRun lost = ::djinterp::test::run_test(fail);
    bool                             said = false;

    // the message reached what the run said
    for (const std::string& line : lost.said)
    {
        if (line.find("no exception was thrown") != std::string::npos)
        {
            said = true;
        }
    }

    D_TEST_EXPECT(held.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(held.checks == 9);
    D_TEST_EXPECT(lost.status == ::djinterp::test::DTestStatus::failed);
    D_TEST_EXPECT( (lost.checks == 5) &&
                   (lost.checks_failed == 5) );
    D_TEST_EXPECT(said);

    return true;
}

/*
tests_suite_throws_in_suite
  The CHECK forms, recorded in a suite given.
  Tests the following:
  - each records in that suite, giving its result: four checks, two failed
*/
bool
tests_suite_throws_in_suite()
{
    struct dj_test_suite* const  suite   = d_test_suite_new();
    std::FILE* const             stream  = suite_scratch();
    struct dj_test_suite_options options = {};
    struct dj_test_summary       summary = {};

    D_TEST_REQUIRE( (suite) &&
                    (stream) );

    d_test_suite_options_init(&options);
    options.table  = false;
    options.stream = stream;
    d_test_suite_set_options(suite,
                             &options);
    (void)d_test_suite_test(suite,
                            "in a suite");

    const bool a = D_TEST_CHECK_THROWS(suite, suite_throws_runtime());
    const bool b = D_TEST_CHECK_THROWS_AS(suite,
                                          suite_throws_none(),
                                          std::exception);
    const bool c = D_TEST_CHECK_THROWS_WITH(suite,
                                            suite_throws_runtime(),
                                            "not a number: x");
    const bool d = D_TEST_CHECK_NOTHROW(suite, suite_throws_odd_one());

    (void)d_test_suite_run(suite,
                           &summary);
    d_test_suite_free(suite);
    std::fclose(stream);

    D_TEST_EXPECT( (a) && (!b) && (c) && (!d) );
    D_TEST_EXPECT(summary.checks == 4);
    D_TEST_EXPECT(summary.checks_failed == 2);

    return true;
}

NS_END  // testing
NS_END  // djinterp
