/*******************************************************************************
* djinterp [test]                                     test_suite_tests_marks.cpp
*
* test_suite.h from C++, section 10: test_marks.h under the C++ face's
* runner, through its check sink: an expected failure, an unexpected pass, a
* test that does not apply, and tags on specs that the filter picks by.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_marks.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <string>  // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_test


NS_DJINTERP
NS_TESTING

// the inner tests
//------------------------------------------------------------------------------

static bool
suite_inner_marks_xfail()
{
    D_TEST_XFAIL("issue 41");
    D_TEST_EXPECT(1 == 2);

    return true;
}

static bool
suite_inner_marks_xpass()
{
    D_TEST_XFAIL("issue 42");
    D_TEST_EXPECT(1 == 1);

    return true;
}

static bool
suite_inner_marks_unsupported()
{
    D_TEST_REQUIRES(false, "no such device");
    D_TEST_EXPECT(false);

    return true;
}

/*
tests_suite_marks_cpp_run
  Marks under run_test.
  Tests the following:
  - an expected failure is skipped, its reason "expected failure:", its
    outcome xfail, its failed check still counted
  - an unexpected pass fails the test with a check of its own
  - a test that does not apply is skipped as unsupported, and makes no
    check after its condition
*/
bool
tests_suite_marks_cpp_run()
{
    ::djinterp::test::DTestSpec xfail;
    ::djinterp::test::DTestSpec xpass;
    ::djinterp::test::DTestSpec unsup;

    xfail.name = "xfail";
    xfail.fn   = &suite_inner_marks_xfail;
    xpass.name = "xpass";
    xpass.fn   = &suite_inner_marks_xpass;
    unsup.name = "unsupported";
    unsup.fn   = &suite_inner_marks_unsupported;

    const ::djinterp::test::DTestRun a = ::djinterp::test::run_test(xfail);
    const ::djinterp::test::DTestRun b = ::djinterp::test::run_test(xpass);
    const ::djinterp::test::DTestRun c = ::djinterp::test::run_test(unsup);

    D_TEST_EXPECT(a.status == ::djinterp::test::DTestStatus::skipped);
    D_TEST_EXPECT(a.skip_reason == "expected failure: issue 41");
    D_TEST_EXPECT(a.outcome == D_TEST_OUTCOME_XFAIL);
    D_TEST_EXPECT(a.checks_failed == 1);
    D_TEST_EXPECT(b.status == ::djinterp::test::DTestStatus::failed);
    D_TEST_EXPECT(b.outcome == D_TEST_OUTCOME_XPASS);
    D_TEST_EXPECT( (b.checks == 2) &&
                   (b.checks_failed == 1) );
    D_TEST_EXPECT(c.status == ::djinterp::test::DTestStatus::skipped);
    D_TEST_EXPECT(c.skip_reason == "unsupported: no such device");
    D_TEST_EXPECT(c.outcome == D_TEST_OUTCOME_UNSUPPORTED);
    D_TEST_EXPECT(c.checks == 0);

    return true;
}

/*
tests_suite_marks_cpp_tags
  Tags on the C++ face's specs.
  Tests the following:
  - a test's tags are its module's, its block's and its own
  - the filter's tag:NAME picks by them, and -tag:NAME leaves out
*/
bool
tests_suite_marks_cpp_tags()
{
    using ::djinterp::test::internal::test_selected;
    using ::djinterp::test::internal::test_tags;

    const std::string tags = test_tags("core",
                                       "unit",
                                       "fast, math");

    D_TEST_EXPECT(tags == "core unit fast, math ");
    D_TEST_EXPECT(test_selected("tag:math",
                                "m",
                                "b",
                                "t",
                                nullptr,
                                tags.c_str()));
    D_TEST_EXPECT(!test_selected("tag:net",
                                 "m",
                                 "b",
                                 "t",
                                 nullptr,
                                 tags.c_str()));
    D_TEST_EXPECT(!test_selected("-tag:core",
                                 "m",
                                 "b",
                                 "t",
                                 nullptr,
                                 tags.c_str()));
    D_TEST_EXPECT(test_tags(nullptr, nullptr, nullptr).empty());

    return true;
}

NS_END  // testing
NS_END  // djinterp
