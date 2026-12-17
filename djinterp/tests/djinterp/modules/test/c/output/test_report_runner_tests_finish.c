/*******************************************************************************
* djinterp [test.output]                       test_report_runner_tests_finish.c
*
* The finishing block of test_report_runner_tests.h: a passing run's whole
* console, a failing run's boxes and tallies, the table runner, and the
* checks of a value.
*
*
* path:      /tests/djinterp/modules/test/c/output/test_report_runner_tests_finish.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.12
*******************************************************************************/

#include "./test_report_runner_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // strcmp, strstr


/*
d_tests_report_runner_finish_passes
  A test for the table runner: it passes.
*/
static bool
d_tests_report_runner_finish_passes(void)
{
    return true;
}

/*
d_tests_report_runner_finish_fails
  A test for the table runner: it fails.
*/
static bool
d_tests_report_runner_finish_fails(void)
{
    return false;
}

/*
d_tests_test_report_runner_finish_passed
  A run of one module, a unit and a unit of two checks, all passing: its
whole console, character for character, and exit code 0.
*/
bool
d_tests_test_report_runner_finish_passed(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));

    (void)d_test_report_builder_module(&b,
                                       "alpha",
                                       "first");
    d_test_report_builder_unit(&b,
                               "one",
                               true);
    d_test_report_builder_open_unit(&b,
                                    "two",
                                    NULL);
    d_test_report_builder_check(&b,
                                "x == 1",
                                "1",
                                "1",
                                true);
    d_test_report_builder_check_test(&b,
                                     "named",
                                     "does a thing",
                                     true);
    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "\n"
                          D_TESTS_RULE_EQ
                          "TESTING MODULE: alpha\n"
                          D_TESTS_RULE_EQ
                          "description: first\n"
                          D_TESTS_RULE_EQ
                          "\n"
                          "  [PASS] one\n"
                          "  --- Testing two ---\n"
                          "    [PASS] x == 1  (expected 1, got 1)\n"
                          "    [PASS] named  does a thing\n"
                          "    [PASS] two unit test passed\n"
                          "\n"
                          D_TESTS_RULE_DASH
                          "MODULE RESULTS: alpha\n"
                          D_TESTS_RULE_DASH
                          "Assertions: 3/3 passed (100.00%)\n"
                          "Unit Tests: 2/2 passed (100.00%)\n"
                          "Status: [PASS] alpha MODULE PASSED\n"
                          D_TESTS_RULE_DASH
                          "\n"
                          D_TESTS_RULE_EQ
                          "COMPREHENSIVE TEST RESULTS\n"
                          D_TESTS_RULE_EQ
                          "MODULE SUMMARY:\n"
                          "  Modules Tested: 1\n"
                          "  Modules Passed: 1\n"
                          "  Module Success Rate: 100.00%\n"
                          "\n"
                          "ASSERTION SUMMARY:\n"
                          "  Total Assertions: 3\n"
                          "  Assertions Passed: 3\n"
                          "  Assertions Failed: 0\n"
                          "  Assertion Success Rate: 100.00%\n"
                          "\n"
                          "UNIT TEST SUMMARY:\n"
                          "  Total Unit Tests: 2\n"
                          "  Unit Tests Passed: 2\n"
                          "  Unit Tests Failed: 0\n"
                          "  Unit Test Success Rate: 100.00%\n"
                          D_TESTS_RULE_EQ
                          "\n"
                          D_TESTS_RULE_EQ
                          "OVERALL ASSESSMENT:\n"
                          "  [PASS] ALL TESTS PASSED\n"
                          D_TESTS_RULE_EQ
                          "\n"
                          "passed: 2   failed: 0\n") == 0);

    // finishing again prints the same ending, and answers the same
    d_tests_report_capture_clear(&cap);
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 0);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "MODULE RESULTS: alpha\n") != NULL);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "TESTING MODULE") == NULL);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_report_runner_finish_row
  Takes a counted row into the builder's open unit.
*/
static bool
d_tests_report_runner_finish_row(
    struct dj_test_report_builder* _builder,
    const char*                    _name,
    dj_test_status                 _status,
    size_t                         _count,
    size_t                         _failed,
    double                         _ns,
    bool                           _not_run
)
{
    struct dj_test_report_check row;

    d_test_report_check_init(&row);

    // its fields
    if (!d_test_report_check_init_detail(&row,
                                         NULL,
                                         _status,
                                         _name,
                                         NULL,
                                         NULL))
    {
        return false;
    }

    row.counted      = true;
    row.count        = _count;
    row.count_failed = _failed;
    row.timed        = (_ns >= 0.0);
    row.elapsed_ns   = (_ns >= 0.0) ? _ns : 0.0;
    row.not_run      = _not_run;

    d_test_report_builder_take_row(_builder,
                                   &row);

    return (row.expression.size == 0);
}

/*
d_tests_test_report_runner_finish_failed
  A run of a passing module and a failing one of two units with timed rows
and a row a stop left: the failing module's box gives the time of all its
units and its status, the assessment the failure and the stop, the last
tally the rows not run and the time; exit code 1.
*/
bool
d_tests_test_report_runner_finish_failed(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    const char*                   text = NULL;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    b.options.time_unit = D_TEST_SUITE_TIME_NS;

    (void)d_test_report_builder_module(&b,
                                       "a",
                                       NULL);
    d_test_report_builder_unit(&b,
                               "fine",
                               true);
    (void)d_test_report_builder_module(&b,
                                       "b",
                                       NULL);
    d_test_report_builder_open_unit(&b,
                                    "spec",
                                    NULL);
    D_TEST_REQUIRE(d_tests_report_runner_finish_row(&b,
                                                    "tests_ok",
                                                    D_TEST_STATUS_PASSED,
                                                    5,
                                                    0,
                                                    2000.0,
                                                    false));
    D_TEST_REQUIRE(d_tests_report_runner_finish_row(&b,
                                                    "tests_bad",
                                                    D_TEST_STATUS_FAILED,
                                                    3,
                                                    1,
                                                    1000.0,
                                                    false));
    D_TEST_REQUIRE(d_tests_report_runner_finish_row(&b,
                                                    "tests_never",
                                                    D_TEST_STATUS_PENDING,
                                                    0,
                                                    0,
                                                    -1.0,
                                                    true));
    d_test_report_builder_close_unit(&b);
    d_test_report_builder_open_unit(&b,
                                    "more",
                                    NULL);
    D_TEST_REQUIRE(d_tests_report_runner_finish_row(&b,
                                                    "tests_more",
                                                    D_TEST_STATUS_PASSED,
                                                    1,
                                                    0,
                                                    500.0,
                                                    false));
    d_test_report_builder_close_unit(&b);
    d_tests_report_capture_clear(&cap);

    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 1);

    text = d_tests_report_capture_text(&cap);
    D_TEST_REQUIRE(strstr(text,
                          "MODULE RESULTS: a\n"
                          D_TESTS_RULE_DASH
                          "Assertions: 1/1 passed (100.00%)\n"
                          "Unit Tests: 1/1 passed (100.00%)\n"
                          "Status: [PASS] a MODULE PASSED\n") != NULL);
    D_TEST_REQUIRE(strstr(text,
                          "Time: 3500 ns\n"
                          "Status: [FAIL] b MODULE FAILED\n") != NULL);
    D_TEST_REQUIRE(strstr(text,
                          "  Modules Tested: 2\n"
                          "  Modules Passed: 1\n"
                          "  Module Success Rate: 50.00%\n") != NULL);
    D_TEST_REQUIRE(strstr(text,
                          "OVERALL ASSESSMENT:\n"
                          "  [FAIL] SOME TESTS FAILED - ATTENTION REQUIRED\n"
                          "  [FAIL] Review failed tests before proceeding\n"
                          "  [FAIL] Stopped early: 1 test not run\n"
                          D_TESTS_RULE_EQ) != NULL);
    D_TEST_REQUIRE(strstr(text,
                          D_TESTS_RULE_EQ
                          "\n"
                          "passed: 2   failed: 1   not run: 1   time: "
                          "3500 ns\n") != NULL);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_named_tests
  A table of tests runs as one module: 0 when all pass, 1 when one fails;
an empty table leaves an empty module, which does not pass; a table that
is NULL where it is needed is refused.
*/
bool
d_tests_test_report_runner_named_tests(void)
{
    static const char* const names[3] =
        { "first", "second", "third" };
    static const fn_test_case passing[3] =
        { &d_tests_report_runner_finish_passes,
          &d_tests_report_runner_finish_passes,
          &d_tests_report_runner_finish_passes };
    static const fn_test_case failing[3] =
        { &d_tests_report_runner_finish_passes,
          &d_tests_report_runner_finish_fails,
          &d_tests_report_runner_finish_passes };
    struct dj_test_suite_options options;

    d_test_suite_options_init(&options);
    options.output = D_TEST_SUITE_OUTPUT_NONE;

    D_TEST_REQUIRE(d_test_report_run_named_tests("table",
                                                 "a table of tests",
                                                 names,
                                                 passing,
                                                 3,
                                                 &options) == 0);
    D_TEST_REQUIRE(d_test_report_run_named_tests("table",
                                                 NULL,
                                                 names,
                                                 failing,
                                                 3,
                                                 &options) == 1);
    D_TEST_REQUIRE(d_test_report_run_named_tests("table",
                                                 NULL,
                                                 NULL,
                                                 NULL,
                                                 0,
                                                 &options) == 1);
    D_TEST_REQUIRE(d_test_report_run_named_tests("table",
                                                 NULL,
                                                 NULL,
                                                 passing,
                                                 3,
                                                 &options) == 1);
    D_TEST_REQUIRE(d_test_report_run_named_tests("table",
                                                 NULL,
                                                 names,
                                                 NULL,
                                                 3,
                                                 &options) == 1);

    return true;
}

/*
d_tests_test_report_runner_value_checks
  Each check of a value prints its expression as written, the value expected
and the value found: integers in decimal to their extremes, truth values as
words, strings as they are, NULL as ""; each answers whether they matched.
*/
bool
d_tests_test_report_runner_value_checks(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    const int64_t                 lowest  = (-9223372036854775807LL - 1);
    const uint64_t                highest = (uint64_t)-1;
    int                           value   = 42;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    d_test_report_builder_open_unit(&b,
                                    "values",
                                    NULL);
    d_tests_report_capture_clear(&cap);

    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_INT(&b,
                                           value - 47,
                                           -5));
    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_INT(&b,
                                           lowest,
                                           lowest));
    D_TEST_REQUIRE(!D_TEST_REPORT_CHECK_INT(&b,
                                            lowest + 1,
                                            lowest));
    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_UINT(&b,
                                            highest,
                                            highest));
    D_TEST_REQUIRE(!D_TEST_REPORT_CHECK_UINT(&b,
                                             0u,
                                             10u));
    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_BOOL(&b,
                                            value > 0,
                                            true));
    D_TEST_REQUIRE(!D_TEST_REPORT_CHECK_BOOL(&b,
                                             value,
                                             false));
    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_STR(&b,
                                           "ab",
                                           "ab"));
    D_TEST_REQUIRE(!D_TEST_REPORT_CHECK_STR(&b,
                                            "ab",
                                            "abc"));
    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_STR(&b,
                                           (const char*)NULL,
                                           ""));

    D_TEST_REQUIRE(strcmp(d_tests_report_capture_text(&cap),
                          "    [PASS] value - 47  (expected -5, got -5)\n"
                          "    [PASS] lowest  (expected "
                          "-9223372036854775808, got -9223372036854775808)\n"
                          "    [FAIL] lowest + 1  (expected "
                          "-9223372036854775808, got -9223372036854775807)\n"
                          "    [PASS] highest  (expected "
                          "18446744073709551615, got 18446744073709551615)\n"
                          "    [FAIL] 0u  (expected 10, got 0)\n"
                          "    [PASS] value > 0  (expected true, got true)\n"
                          "    [FAIL] value  (expected false, got true)\n"
                          "    [PASS] \"ab\"  (expected ab, got ab)\n"
                          "    [FAIL] \"ab\"  (expected abc, got ab)\n"
                          "    [PASS] (const char*)NULL  (expected , got )\n")
                   == 0);
    D_TEST_REQUIRE(b.report.modules[0].units[0].check_count == 10);
    D_TEST_REQUIRE(d_test_report_unit_failed_checks(
                       &b.report.modules[0].units[0]) == 4);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}
