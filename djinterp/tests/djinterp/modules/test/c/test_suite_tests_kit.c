/*******************************************************************************
* djinterp [test]                                         test_suite_tests_kit.c
*
* test_suite.h's suite, section 16, and test_kit.h: checks over time, over a
* test's whole run, and over an action. An eventually check that holds at
* once, later, or never; a test's plan kept, broken, and handed to a sink;
* and a value's change over an action.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_kit.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_kit_looks
//   variable: how many times the counting predicate has been asked.
static D_TESTS_TEST_SUITE_PER_THREAD int dj_internal_tests_kit_looks = 0;

// holds from its third look on
static bool
d_internal_tests_kit_third(void)
{
    dj_internal_tests_kit_looks++;

    return (dj_internal_tests_kit_looks >= 3);
}

// makes two checks, as it planned
static bool
d_internal_tests_kit_plan_kept(void)
{
    D_TEST_PLAN(2);
    D_TEST_EXPECT(1 == 1);
    D_TEST_EXPECT(2 == 2);

    return true;
}

// plans three checks and makes one
static bool
d_internal_tests_kit_plan_broken(void)
{
    D_TEST_PLAN(3);
    D_TEST_EXPECT(1 == 1);

    return true;
}

// plans two checks, then skips
static bool
d_internal_tests_kit_plan_skipped(void)
{
    D_TEST_PLAN(2);
    D_TEST_SKIP("not here");

    return true;
}

/*
d_tests_test_suite_kit_eventually
  D_TEST_*_EVENTUALLY.
  Tests the following:
  - an expression that holds at once is looked at once, and the check holds
  - one that holds on its third look is looked at three times, and holds
  - one that never holds is looked at until the time is out, the check
    fails, its text says the limit and its message how long and how often
  - each makes one check
*/
bool
d_tests_test_suite_kit_eventually(void)
{
    FILE*                 stream  = NULL;
    char*                 report  = NULL;
    struct dj_test_summary summary = {0};
    struct dj_test_suite* s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "poll"));
    dj_internal_tests_kit_looks = 0;
    D_TEST_CHECK_EVENTUALLY(s, d_internal_tests_kit_third() || true, 100);
    D_TEST_EXPECT(dj_internal_tests_kit_looks == 1);
    dj_internal_tests_kit_looks = 0;
    D_TEST_CHECK_EVENTUALLY(s, d_internal_tests_kit_third(), 2000);
    D_TEST_EXPECT(dj_internal_tests_kit_looks == 3);
    dj_internal_tests_kit_looks = 0;
    D_TEST_CHECK_EVENTUALLY(s, dj_internal_tests_kit_looks++ < 0, 30);
    D_TEST_EXPECT(dj_internal_tests_kit_looks >= 2);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks == 3u);
    D_TEST_EXPECT(summary.checks_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "dj_internal_tests_kit_looks++ "
                                              "< 0, within 30 ms - still "
                                              "false after 30 ms, looked "));
    free(report);

    return true;
}

/*
d_tests_test_suite_kit_plan
  D_TEST_PLAN and D_TEST_SUITE_PLAN.
  Tests the following:
  - a spec test that makes the checks it planned passes, with no more
  - one that makes fewer fails, with a check saying how many it made
  - a skipped test is not held to its plan
  - an imperative test is held to its plan as it ends; a plan with no test
    open, or no suite, is refused
*/
bool
d_tests_test_suite_kit_plan(void)
{
    const struct dj_test_case_spec kept    =
        D_TEST_CASE(d_internal_tests_kit_plan_kept, "kept");
    const struct dj_test_case_spec broken  =
        D_TEST_CASE(d_internal_tests_kit_plan_broken, "broken");
    const struct dj_test_case_spec skipped =
        D_TEST_CASE(d_internal_tests_kit_plan_skipped, "skipped");
    struct dj_test_summary         summary = {0};
    int                            code    = 0;
    FILE*                          stream  = NULL;
    char*                          report  = NULL;
    struct dj_test_suite*          s       = NULL;

    report = d_tests_test_suite_run_row(&kept, NULL, &summary, &code);
    D_TEST_EXPECT( (code == D_TEST_SUITE_EXIT_PASSED) &&
                   (summary.checks == 2u) );
    free(report);
    report = d_tests_test_suite_run_row(&broken, NULL, &summary, &code);
    D_TEST_EXPECT( (code == D_TEST_SUITE_EXIT_FAILED)  &&
                   (summary.checks == 2u)              &&
                   (summary.checks_failed == 1u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "the test planned 3 checks - "
                                              "it made 1"));
    free(report);
    report = d_tests_test_suite_run_row(&skipped, NULL, &summary, &code);
    D_TEST_EXPECT( (summary.tests_skipped == 1u) &&
                   (summary.checks_failed == 0u) );
    free(report);

    // an imperative test, and plans with nowhere to go
    s = d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);
    D_TEST_REQUIRE(s != NULL);
    D_TEST_EXPECT(!d_test_suite_plan(s, 1u));
    D_TEST_REQUIRE(d_test_suite_test(s, "imperative"));
    D_TEST_SUITE_PLAN(s, 2u);
    (void)D_TEST_CHECK(s, true);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       &code,
                                       &summary);
    D_TEST_EXPECT( (code == D_TEST_SUITE_EXIT_FAILED) &&
                   (summary.checks_failed == 1u) );
    free(report);

    return true;
}

/*
d_tests_test_suite_kit_changes
  D_TEST_*_CHANGES_BY and D_TEST_*_UNCHANGED.
  Tests the following:
  - a value that moves by what was asked holds; one that moves by another
    amount, or the wrong way, fails, and shows the change and both readings
  - a value that stays holds UNCHANGED, and one that moves fails it
  - the action runs once, between the two readings
*/
bool
d_tests_test_suite_kit_changes(void)
{
    FILE*                  stream  = NULL;
    char*                  report  = NULL;
    struct dj_test_summary summary = {0};
    int                    count   = 3;
    int                    runs    = 0;
    struct dj_test_suite*  s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "changes"));
    D_TEST_CHECK_CHANGES_BY(s, count, 1, (count++, runs++));
    D_TEST_CHECK_CHANGES_BY(s, count, 2, (count--, runs++));
    D_TEST_CHECK_UNCHANGED(s, count, runs++);
    D_TEST_CHECK_UNCHANGED(s, count, (count += 5, runs++));
    D_TEST_EXPECT(runs == 4);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks == 4u);
    D_TEST_EXPECT(summary.checks_failed == 2u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "count changes by 2 over "
                                              "(count--, runs++)\n"
                                              "               change: -1, "
                                              "from 4 to 3\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "count is unchanged over "
                                              "(count += 5, runs++)\n"
                                              "               change: 5, "
                                              "from 3 to 8\n"));
    free(report);

    return true;
}
