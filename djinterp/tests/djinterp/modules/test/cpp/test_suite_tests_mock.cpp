/*******************************************************************************
* djinterp [test]                                      test_suite_tests_mock.cpp
*
* test_suite.h from C++, section 19: test_mock.h's mocks from C++, made of the
* C macros' fakes, and the C++ face's runner, which gives each test a frame of
* mocks of its own, checked as the test's body returns, and the run's choice
* for an uninteresting call.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_mock.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <string>  // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


// the fakes, at file scope, as the C macros make them
D_TEST_FAKE_VALUE(int, tests_suite_mock_get, int*)
D_TEST_FAKE_VOID(tests_suite_mock_put, const char*)
D_TEST_FAKE_VOID(tests_suite_mock_idle)

NS_DJINTERP
NS_TESTING

// the inner tests
//------------------------------------------------------------------------------

// an expectation the test's body never meets
static bool
suite_inner_mock_unmet()
{
    struct dj_test_mock_expect* const put =
        D_TEST_MOCK_EXPECT(tests_suite_mock_put);

    D_TEST_MOCK_ARG_STR(put, 0, "line");
    D_TEST_EXPECT(true);

    return true;
}

// a call its mock has no expectation of
static bool
suite_inner_mock_stray()
{
    struct dj_test_mock* const board = D_TEST_MOCK(tests_suite_mock_idle);

    (void)board;
    tests_suite_mock_idle();
    D_TEST_EXPECT(true);

    return true;
}

// a call the outer test's expectation would meet, which this one does not
// see
static bool
suite_inner_mock_unseen()
{
    tests_suite_mock_put("outer");
    D_TEST_EXPECT(tests_suite_mock_put_fake.call_count == 1u);

    return true;
}

/**
 * @brief The inner tests' module.
 *
 * @return the module.
 */
static ::djinterp::test::DModuleSpec
suite_inner_mock_module()
{
    ::djinterp::test::DBlockSpec  block;
    ::djinterp::test::DModuleSpec module;

    block.name    = "b";
    block.tests   = { D_TEST_CASE(suite_inner_mock_unmet,
                                  "an expectation never met"),
                      D_TEST_CASE(suite_inner_mock_stray,
                                  "a call with none"),
                      D_TEST_CASE(suite_inner_mock_unseen,
                                  "a call the outer one would meet") };
    module.name   = "m";
    module.blocks = { block };

    return module;
}

/**
 * @brief Runs the inner tests as a module under the C++ face's runner.
 *
 * @param[in] _calls  the run's D_TEST_MOCK_CALLS_*.
 * @return the run.
 */
static ::djinterp::test::DModuleRun
suite_inner_mock_run(
    int _calls
)
{
    static const ::djinterp::test::DModuleSpec module =
        suite_inner_mock_module();
    ::djinterp::test::DTestOptionSet           opts   =
        ::djinterp::test::default_test_options();
    ::djinterp::test::DTestRunControl          control;

    opts.mock_calls = _calls;

    return ::djinterp::test::run_module_tests(module,
                                              opts,
                                              control);
}

/**
 * @brief Whether a run said a line holding `_part`.
 *
 * @param[in] _run   the run.
 * @param[in] _part  the text.
 * @return `true` when a line holds it.
 */
static bool
suite_inner_mock_said(
    const ::djinterp::test::DTestRun& _run,
    const std::string&                _part
)
{
    for (const std::string& line : _run.said)
    {
        if (line.find(_part) != std::string::npos)
        {
            return true;
        }
    }

    return false;
}

/*
tests_suite_mock_cpp_calls
  The C macros' mocks from C++.
  Tests the following:
  - an expectation met answers with its result and sets what an argument
    points to; the fake still records the call
  - a test's own function of the fake's kind answers
*/
bool
tests_suite_mock_cpp_calls()
{
    struct dj_test_mock_expect* const got =
        D_TEST_MOCK_EXPECT(tests_suite_mock_get);
    int                               value = 0;

    D_TEST_REQUIRE(got != nullptr);
    D_TEST_MOCK_ARG_NOT_NULL(got, 0);
    D_TEST_MOCK_SETS(got, 0, int, 11);
    D_TEST_MOCK_RETURNS(got, int, 3);
    D_TEST_EXPECT(tests_suite_mock_get(&value) == 3);
    D_TEST_EXPECT(value == 11);
    D_TEST_EXPECT(tests_suite_mock_get_fake.call_count == 1u);

    return true;
}

/*
tests_suite_mock_cpp_runner
  The C++ face's runner and the mocks.
  Tests the following:
  - an expectation a test's body leaves short fails the test as its body
    returns
  - an uninteresting call is noted by default, and fails the test when the
    run's mock_calls is fail
  - a test run inside another sees none of the outer test's expectations,
    which meet the outer test's calls after it
*/
bool
tests_suite_mock_cpp_runner()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestStatus;

    struct dj_test_mock_expect* const outer =
        D_TEST_MOCK_EXPECT(tests_suite_mock_put);

    D_TEST_MOCK_ARG_STR(outer, 0, "outer");

    const DModuleRun noted = suite_inner_mock_run(D_TEST_MOCK_CALLS_NOTE);

    D_TEST_REQUIRE(noted.blocks.size() == 1u);
    D_TEST_REQUIRE(noted.blocks[0].size() == 3u);
    D_TEST_EXPECT(noted.blocks[0][0].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(noted.blocks[0][0],
                                        "tests_suite_mock_put(arg0 == "
                                        "\"line\") was called less often "
                                        "than expected - 0 calls of its 1"));
    D_TEST_EXPECT(noted.blocks[0][1].passed());
    D_TEST_EXPECT(suite_inner_mock_said(noted.blocks[0][1],
                                        "an uninteresting call: "
                                        "tests_suite_mock_idle()"));
    D_TEST_EXPECT(noted.blocks[0][2].passed());

    const DModuleRun failed = suite_inner_mock_run(D_TEST_MOCK_CALLS_FAIL);

    D_TEST_REQUIRE( (failed.blocks.size() == 1u) &&
                    (failed.blocks[0].size() == 3u) );
    D_TEST_EXPECT(failed.blocks[0][1].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_mock_said(failed.blocks[0][1],
                                        "tests_suite_mock_idle() was "
                                        "called, uninteresting - its mock "
                                        "has no expectation of it, and the "
                                        "run fails such calls"));

    // the outer test's own, met after the inner runs
    tests_suite_mock_put("outer");

    return true;
}

NS_END  // testing
NS_END  // djinterp
