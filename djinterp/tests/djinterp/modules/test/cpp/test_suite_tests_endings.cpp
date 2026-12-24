/*******************************************************************************
* djinterp [test]                                   test_suite_tests_endings.cpp
*
* test_suite.h from C++, section 7: a test's output and how an expression
* ends, from C++: std::cout captured as stdout is, std::exit and std::abort
* judged in a child, and an exception that leaves the expression ending the
* child, in an inner C suite and by the C++ face's run_test.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_endings.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <csignal>    // SIGABRT
#include <cstdio>     // std::fflush
#include <cstdlib>    // std::exit, std::abort
#include <iostream>   // std::cout, std::cerr
#include <stdexcept>  // std::runtime_error
#include <string>     // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

// the inner tests' helpers
//------------------------------------------------------------------------------

// leaves by std::exit, after a line on std::cerr
static int
suite_end_exit(
    int _code
)
{
    std::cerr << "leaving with " << _code << '\n';
    std::exit(_code);
}

// aborts, after a line on std::cout, flushed
static int
suite_end_abort()
{
    std::cout << "about to abort" << std::endl;
    std::abort();
}

// throws, which no ending is
static int
suite_end_throw()
{
    throw std::runtime_error("thrown in the child");
}

/*
suite_inner_end_capture
  An inner test that captures std::cout and std::cerr.
*/
static bool
suite_inner_end_capture()
{
    D_TEST_REQUIRE(d_test_capture(D_TEST_STDOUT | D_TEST_STDERR));
    std::cout << "out " << 1 << '\n';
    std::cerr << "err\n";
    D_TEST_REQUIRE_TEXT(d_test_captured(D_TEST_STDOUT),
                        d_test_text_cstr("out 1\n"));
    D_TEST_REQUIRE_TEXT(d_test_captured(D_TEST_STDERR),
                        d_test_text_cstr("err\n"));

    return true;
}

/*
suite_inner_end_hold
  An inner test each of whose ending checks holds.
*/
static bool
suite_inner_end_hold()
{
    D_TEST_REQUIRE_EXIT(4, suite_end_exit(4));
    D_TEST_REQUIRE_TEXT(d_test_ending_output(D_TEST_STDERR),
                        d_test_text_cstr("leaving with 4\n"));
    D_TEST_REQUIRE_SIGNAL(SIGABRT, suite_end_abort());
    D_TEST_REQUIRE_TEXT(d_test_ending_output(D_TEST_STDOUT),
                        d_test_text_cstr("about to abort\n"));

    return true;
}

/*
suite_inner_end_throw
  An inner test whose ending check's expression throws. It asks for an exit
with 0: a child that went on into the test and the runner would end so, and
the check would hold.
*/
static bool
suite_inner_end_throw()
{
    (void)D_TEST_EXPECT_EXIT(0, suite_end_throw());

    return true;
}

/*
tests_suite_endings_capture
  std::cout and std::cerr, captured.
  Tests the following:
  - what C++'s streams write reaches the captured stdout and stderr, each
    apart, as C's does
*/
bool
tests_suite_endings_capture()
{
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_end_capture,
                                                     "streams captured");
    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_REQUIRE(summary.checks == 3);
    D_TEST_REQUIRE(summary.checks_failed == 0);

    return true;
}

/*
tests_suite_endings_hold
  std::exit and std::abort, judged in a child.
  Tests the following:
  - std::exit(4) is an exit with 4, and what went to std::cerr is the
    ending's stderr
  - std::abort is SIGABRT, and what was flushed to std::cout its stdout
*/
bool
tests_suite_endings_hold()
{
#if !defined(_WIN32)
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_end_hold,
                                                     "endings as asked");
    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_EXPECT(summary.checks == 4);
    D_TEST_EXPECT(summary.checks_failed == 0);
#else
    D_TEST_SKIP("an ending check needs fork");
#endif  // !defined(_WIN32)

    return true;
}

/*
tests_suite_endings_throw
  An exception that leaves the expression.
  Tests the following:
  - the check fails, saying "it threw an exception": the child ended at the
    throw, rather than going on into the test and the runner and exiting
    with 0, as asked
*/
bool
tests_suite_endings_throw()
{
#if !defined(_WIN32)
    const struct dj_test_case_spec row = D_TEST_CASE(suite_inner_end_throw,
                                                     "a throw in the child");
    struct dj_test_summary summary = {};
    int                    code    = 0;
    std::string            report;

    D_TEST_REQUIRE(suite_run_row(row,
                                 summary,
                                 code,
                                 report));
    D_TEST_EXPECT(summary.checks == 1);
    D_TEST_EXPECT(summary.checks_failed == 1);
    D_TEST_EXPECT(report.find("suite_end_throw() exits with 0") !=
                  std::string::npos);
    D_TEST_EXPECT(report.find("it threw an exception") != std::string::npos);
#else
    D_TEST_SKIP("an ending check needs fork");
#endif  // !defined(_WIN32)

    return true;
}

/*
tests_suite_endings_cpp_run
  The checks under the C++ face's runner, through its check sink.
  Tests the following:
  - run_test counts the capturing test's three checks and the ending test's
    four, and passes both
*/
bool
tests_suite_endings_cpp_run()
{
    ::djinterp::test::DTestSpec capture;
    ::djinterp::test::DTestSpec hold;

    capture.name = "capture";
    capture.fn   = &suite_inner_end_capture;
    hold.name    = "hold";
    hold.fn      = &suite_inner_end_hold;

    const ::djinterp::test::DTestRun kept = ::djinterp::test::run_test(capture);

    D_TEST_EXPECT(kept.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(kept.checks == 3);
#if !defined(_WIN32)
    const ::djinterp::test::DTestRun ended = ::djinterp::test::run_test(hold);

    D_TEST_EXPECT(ended.status == ::djinterp::test::DTestStatus::passed);
    D_TEST_EXPECT(ended.checks == 4);
#endif  // !defined(_WIN32)

    return true;
}

NS_END  // testing
NS_END  // djinterp
