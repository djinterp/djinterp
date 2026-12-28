/*******************************************************************************
* djinterp [test]                                     test_suite_tests_flaky.cpp
*
* test_suite.h from C++, section 14: retries, flaky tests and quarantine
* under the C++ face's runner, as the C face's suite has them: a failing
* test run again, each attempt with its own hooks, flaky when it then
* passes, and a failure in quarantine told as skipped.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_flaky.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <string>  // std::string
// djinterp
#include "djinterp/modules/test/cpp/test_defaults.hpp"  // run_module_tests


NS_DJINTERP
NS_TESTING

// the inner tests
//------------------------------------------------------------------------------

// suite_inner_flaky_runs
//   variable: each inner test's runs, and the hooks', since the run began.
static unsigned suite_inner_flaky_runs[4] = {0u, 0u, 0u, 0u};

static bool
suite_inner_flaky_second()
{
    ++suite_inner_flaky_runs[0];
    D_TEST_EXPECT(suite_inner_flaky_runs[0] >= 2u);

    return true;
}

static bool
suite_inner_flaky_always()
{
    ++suite_inner_flaky_runs[1];
    D_TEST_EXPECT(suite_inner_flaky_runs[1] == 0u);

    return true;
}

/**
 * @brief The inner module: a test that fails once, one that fails each
 *        time, and the block's hooks, counted.
 *
 * @return the module.
 */
static ::djinterp::test::DModuleSpec
suite_inner_flaky_module()
{
    ::djinterp::test::DTestSpec  second;
    ::djinterp::test::DTestSpec  always;
    ::djinterp::test::DBlockSpec block;
    ::djinterp::test::DModuleSpec module;

    second.name       = "second";
    second.fn         = &suite_inner_flaky_second;
    always.name       = "always";
    always.fn         = &suite_inner_flaky_always;
    block.name        = "tries";
    block.tests       = { second, always };
    block.before_each = []() -> bool
    {
        ++suite_inner_flaky_runs[2];

        return true;
    };
    block.after_each  = []() -> bool
    {
        ++suite_inner_flaky_runs[3];

        return true;
    };
    module.name   = "flaky";
    module.blocks = { block };

    return module;
}

/**
 * @brief Runs the inner module with the options given.
 *
 * @param[in] _opts  the options.
 * @return its runs.
 */
static ::djinterp::test::DModuleRun
suite_inner_flaky_run(
    const ::djinterp::test::DTestOptionSet& _opts
)
{
    static const ::djinterp::test::DModuleSpec module =
        suite_inner_flaky_module();
    ::djinterp::test::DTestRunControl          control;

    for (unsigned& runs : suite_inner_flaky_runs)
    {
        runs = 0u;
    }

    return ::djinterp::test::run_module_tests(module,
                                              _opts,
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
suite_inner_flaky_said(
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
tests_suite_flaky_cpp_retries
  Retries under the C++ face's runner.
  Tests the following:
  - without retries a failing test runs once
  - with retries, one that fails once and then passes passes as flaky
    (DTestStatus::flaky, which counts as passed), its attempts counted, its
    note naming its first failure; each attempt has its own before_each and
    after_each
  - one that fails each time runs every attempt, and fails, saying so
  - with flaky_fails, the flaky test fails with a check of its own
*/
bool
tests_suite_flaky_cpp_retries()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestOptionSet;
    using ::djinterp::test::DTestStatus;

    DTestOptionSet opts = ::djinterp::test::default_test_options();

    const DModuleRun once = suite_inner_flaky_run(opts);

    D_TEST_REQUIRE(once.blocks.size() == 1u);
    D_TEST_REQUIRE(once.blocks[0].size() == 2u);
    D_TEST_EXPECT(once.blocks[0][0].status == DTestStatus::failed);
    D_TEST_EXPECT(suite_inner_flaky_runs[0] == 1u);

    opts.retries = 2u;

    const DModuleRun again = suite_inner_flaky_run(opts);

    D_TEST_EXPECT(again.blocks[0][0].status == DTestStatus::flaky);
    D_TEST_EXPECT(again.blocks[0][0].passed());
    D_TEST_EXPECT(again.blocks[0][0].outcome == D_TEST_OUTCOME_FLAKY);
    D_TEST_EXPECT(again.blocks[0][0].attempts == 1u);
    D_TEST_EXPECT(suite_inner_flaky_said(again.blocks[0][0],
                                         "flaky: the test failed, then "
                                         "passed on attempt 2 of 3; its "
                                         "first failure: "
                                         "suite_inner_flaky_runs[0] >= 2u "
                                         "at "));
    D_TEST_EXPECT(again.blocks[0][1].status == DTestStatus::failed);
    D_TEST_EXPECT(again.blocks[0][1].attempts == 2u);
    D_TEST_EXPECT(again.blocks[0][1].checks_failed == 1u);
    D_TEST_EXPECT(suite_inner_flaky_said(again.blocks[0][1],
                                         "failed on each of its 3 "
                                         "attempts"));
    D_TEST_EXPECT( (suite_inner_flaky_runs[0] == 2u) &&
                   (suite_inner_flaky_runs[1] == 3u) );
    D_TEST_EXPECT( (suite_inner_flaky_runs[2] == 5u) &&
                   (suite_inner_flaky_runs[3] == 5u) );

    opts.flaky_fails = true;

    const DModuleRun strict = suite_inner_flaky_run(opts);

    D_TEST_EXPECT(strict.blocks[0][0].status == DTestStatus::failed);
    D_TEST_EXPECT(strict.blocks[0][0].outcome == D_TEST_OUTCOME_FLAKY);
    D_TEST_EXPECT(suite_inner_flaky_said(strict.blocks[0][0],
                                         "FAIL the test failed, then passed "
                                         "on attempt 2 of 3 - "));

    return true;
}

/*
tests_suite_flaky_cpp_quarantine
  A quarantine under the C++ face's runner.
  Tests the following:
  - a failure in quarantine is skipped as quarantined
    (DTestStatus::quarantined), "quarantined:" and its first failed check,
    its outcome quarantined, its failed check still counted
  - a test in quarantine that passes, passes
  - the C face's options carry the three settings both ways
*/
bool
tests_suite_flaky_cpp_quarantine()
{
    using ::djinterp::test::DModuleRun;
    using ::djinterp::test::DTestOptionSet;
    using ::djinterp::test::DTestStatus;

    DTestOptionSet opts = ::djinterp::test::default_test_options();

    opts.quarantine = "flaky/tries/*";

    const DModuleRun held = suite_inner_flaky_run(opts);

    D_TEST_EXPECT(held.blocks[0][1].status == DTestStatus::quarantined);
    D_TEST_EXPECT(held.blocks[0][1].outcome == D_TEST_OUTCOME_QUARANTINED);
    D_TEST_EXPECT(held.blocks[0][1].skip_reason.rfind(
                      "quarantined: suite_inner_flaky_runs[1] == 0u at ",
                      0) == 0u);
    D_TEST_EXPECT(held.blocks[0][1].checks_failed == 1u);

    opts.retries = 1u;

    const DModuleRun both = suite_inner_flaky_run(opts);

    D_TEST_EXPECT(both.blocks[0][0].status == DTestStatus::flaky);
    D_TEST_EXPECT(both.blocks[0][0].outcome == D_TEST_OUTCOME_FLAKY);
    D_TEST_EXPECT(both.blocks[0][1].outcome == D_TEST_OUTCOME_QUARANTINED);

    opts.flaky_fails = true;

    const dj_test_suite_options c    =
        ::djinterp::test::internal::c_options_from(opts);
    DTestOptionSet              back = ::djinterp::test::default_test_options();

    ::djinterp::test::internal::take_c_options(c,
                                               back,
                                               nullptr,
                                               false);
    D_TEST_EXPECT( (c.retries == 1u)     &&
                   (c.flaky_fails)       &&
                   (back.retries == 1u)  &&
                   (back.flaky_fails)    &&
                   (back.quarantine == "flaky/tries/*") );

    return true;
}

NS_END  // testing
NS_END  // djinterp
