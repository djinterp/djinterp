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
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector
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
  - an expected failure is skipped, as xfail (DTestStatus::xfail), its
    reason "expected failure:", its outcome xfail, its failed check still
    counted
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

    D_TEST_EXPECT(a.status == ::djinterp::test::DTestStatus::xfail);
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
tests_suite_marks_cpp_verdicts
  A run's status and word, in the C face's verdict order.
  Tests the following:
  - a skip is told by its outcome: xfail, quarantined or unresolved, else
    skipped, a test that does not apply among them
  - a failed check fails the test, whatever its outcome
  - a pass is told by its outcome: xpass or flaky, else passed
  - each status's word in the results table is the C face's, the rest
    FAIL, and a test the run stopped before is NOT RUN
*/
bool
tests_suite_marks_cpp_verdicts()
{
    using ::djinterp::test::DTestRun;
    using ::djinterp::test::DTestStatus;
    using ::djinterp::test::internal::run_verdict_word_helper;
    using ::djinterp::test::internal::test_run_status;

    // a skip, by its outcome
    D_TEST_EXPECT(test_run_status(true,
                                  1u,
                                  D_TEST_OUTCOME_XFAIL) == DTestStatus::xfail);
    D_TEST_EXPECT(test_run_status(true,
                                  1u,
                                  D_TEST_OUTCOME_QUARANTINED) ==
                  DTestStatus::quarantined);
    D_TEST_EXPECT(test_run_status(true,
                                  0u,
                                  D_TEST_OUTCOME_UNRESOLVED) ==
                  DTestStatus::unresolved);
    D_TEST_EXPECT(test_run_status(true,
                                  0u,
                                  D_TEST_OUTCOME_UNSUPPORTED) ==
                  DTestStatus::skipped);
    D_TEST_EXPECT(test_run_status(true,
                                  0u,
                                  D_TEST_OUTCOME_NONE) ==
                  DTestStatus::skipped);

    // a failed check, whatever the outcome
    D_TEST_EXPECT(test_run_status(false,
                                  1u,
                                  D_TEST_OUTCOME_NONE) ==
                  DTestStatus::failed);
    D_TEST_EXPECT(test_run_status(false,
                                  1u,
                                  D_TEST_OUTCOME_XPASS) ==
                  DTestStatus::failed);
    D_TEST_EXPECT(test_run_status(false,
                                  2u,
                                  D_TEST_OUTCOME_FLAKY) ==
                  DTestStatus::failed);
    D_TEST_EXPECT(test_run_status(false,
                                  1u,
                                  D_TEST_OUTCOME_UNRESOLVED) ==
                  DTestStatus::failed);

    // a pass, by its outcome
    D_TEST_EXPECT(test_run_status(false,
                                  0u,
                                  D_TEST_OUTCOME_XPASS) ==
                  DTestStatus::xpass);
    D_TEST_EXPECT(test_run_status(false,
                                  0u,
                                  D_TEST_OUTCOME_FLAKY) ==
                  DTestStatus::flaky);
    D_TEST_EXPECT(test_run_status(false,
                                  0u,
                                  D_TEST_OUTCOME_NONE) ==
                  DTestStatus::passed);

    // each status's word in the results table
    struct
    {
        DTestStatus status;
        const char* word;
    } const rows[] = {
        { DTestStatus::passed,      "PASS"        },
        { DTestStatus::failed,      "FAIL"        },
        { DTestStatus::skipped,     "SKIP"        },
        { DTestStatus::pending,     "FAIL"        },
        { DTestStatus::error,       "FAIL"        },
        { DTestStatus::xfail,       "XFAIL"       },
        { DTestStatus::xpass,       "XPASS"       },
        { DTestStatus::flaky,       "FLAKY"       },
        { DTestStatus::quarantined, "QUARANTINED" },
        { DTestStatus::unresolved,  "UNRESOLVED"  },
    };

    for (const auto& row : rows)
    {
        DTestRun r;

        r.status = row.status;
        D_TEST_EXPECT(std::string(run_verdict_word_helper(r)) == row.word);
    }

    // a test the run stopped before, whatever its status
    {
        DTestRun stopped;

        stopped.status  = DTestStatus::passed;
        stopped.not_run = true;
        D_TEST_EXPECT(std::string(run_verdict_word_helper(stopped)) ==
                      "NOT RUN");
    }

    return true;
}

/*
tests_suite_marks_cpp_words
  The marks under a module's run, as its views see them.
  Tests the following:
  - an expected failure is xfail, which counts as skipped and not passed
  - an unexpected pass the run lets through is xpass, which counts as
    passed, with no failed check
  - a test that does not apply is skipped
  - the results table's words are the C face's: XFAIL, XPASS and SKIP
  - the C face's summary counts the three by verdict and by outcome, as the
    C face counts its own
*/
bool
tests_suite_marks_cpp_words()
{
    using ::djinterp::test::DTestStatus;

    ::djinterp::test::DTestSpec       xfail;
    ::djinterp::test::DTestSpec       xpass;
    ::djinterp::test::DTestSpec       unsup;
    ::djinterp::test::DBlockSpec      block;
    ::djinterp::test::DModuleSpec     module;
    ::djinterp::test::DTestRunControl control;
    dj_test_summary                   summary = {};
    bool                              timed   = false;

    xfail.name    = "xfail";
    xfail.fn      = &suite_inner_marks_xfail;
    xpass.name    = "xpass";
    xpass.fn      = &suite_inner_marks_xpass;
    unsup.name    = "unsupported";
    unsup.fn      = &suite_inner_marks_unsupported;
    block.name    = "b";
    block.tests   = { xfail, xpass, unsup };
    module.name   = "m";
    module.blocks = { block };

    // the run lets an unexpected pass through
    control.xpass_fails = false;

    const ::djinterp::test::DModuleRun run =
        ::djinterp::test::run_module_tests(
            module,
            ::djinterp::test::default_test_options(),
            control);

    D_TEST_REQUIRE(run.blocks.size() == 1u);
    D_TEST_REQUIRE(run.blocks[0].size() == 3u);
    D_TEST_EXPECT(run.blocks[0][0].status == DTestStatus::xfail);
    D_TEST_EXPECT( (::djinterp::test::test_status_skips(
                        run.blocks[0][0].status)) &&
                   (!run.blocks[0][0].passed()) );
    D_TEST_EXPECT(run.blocks[0][1].status == DTestStatus::xpass);
    D_TEST_EXPECT( (run.blocks[0][1].passed()) &&
                   (run.blocks[0][1].checks_failed == 0u) );
    D_TEST_EXPECT(run.blocks[0][2].status == DTestStatus::skipped);

    // the results table's words
    const std::vector<std::vector<std::string>> rows =
        ::djinterp::test::internal::pipe_table_rows_helper(
            run,
            ::djinterp::test::DTestTimeUnit::ms,
            timed);

    D_TEST_REQUIRE(rows.size() == 3u);
    D_TEST_EXPECT( (rows[0][0] == "XFAIL")  &&
                   (rows[1][0] == "XPASS")  &&
                   (rows[2][0] == "SKIP") );

    // the summary, by verdict and by outcome
    ::djinterp::test::internal::tally_run(run,
                                          summary);
    D_TEST_EXPECT( (summary.tests == 3u)          &&
                   (summary.tests_skipped == 2u)  &&
                   (summary.tests_failed == 0u) );
    D_TEST_EXPECT( (summary.tests_xfail == 1u)  &&
                   (summary.tests_xpass == 1u)  &&
                   (summary.tests_unsup == 1u) );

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
