/*******************************************************************************
* djinterp [test.output]                      test_report_runner_tests_builder.c
*
* The builder block of test_report_runner_tests.h: making and configuring a
* builder, what each recording call puts in the report, a unit with no
* module, a check with no unit, results lost to memory, and NULL.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_runner_tests_builder.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_runner_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <stdio.h>   // stderr
#include <string.h>  // strcmp, strstr


/*
d_internal_tests_report_runner_passes
  A test for d_test_report_builder_run: it passes.
*/
static bool
d_internal_tests_report_runner_passes(void)
{
    return true;
}

/*
d_internal_tests_report_runner_fails
  A test for d_test_report_builder_run: it fails.
*/
static bool
d_internal_tests_report_runner_fails(void)
{
    return false;
}

/*
d_tests_test_report_runner_init
  A new builder has the suites' defaults, the console on and an empty
report; seeded, it keeps the caller's options; its setters set the
report's texts, NULL leaving them; free empties the report and keeps the
options.
*/
bool
d_tests_test_report_runner_init(void)
{
    struct dj_test_report_builder b;
    struct dj_test_suite_options  defaults;
    struct dj_test_suite_options  mine;

    d_test_suite_options_init(&defaults);
    d_test_report_builder_init(&b);

    D_TEST_REQUIRE(b.console);
    D_TEST_REQUIRE(!b.have_module);
    D_TEST_REQUIRE(!b.lost);
    D_TEST_REQUIRE(b.file == NULL);
    D_TEST_REQUIRE(b.opened == NULL);
    D_TEST_REQUIRE(b.report.module_count == 0);
    D_TEST_REQUIRE(b.options.show == defaults.show);
    D_TEST_REQUIRE(b.options.color == defaults.color);
    D_TEST_REQUIRE(b.options.time_unit == defaults.time_unit);
    D_TEST_REQUIRE(b.options.stream == defaults.stream);

    D_TEST_REQUIRE(d_test_report_builder_set_title(&b,
                                                   "nightly"));
    D_TEST_REQUIRE(d_test_report_builder_set_subtitle(&b,
                                                      "all modules"));
    D_TEST_REQUIRE(d_test_report_builder_set_author(&b,
                                                    "ci"));
    D_TEST_REQUIRE(d_test_report_builder_set_description(&b,
                                                         "the run"));
    D_TEST_REQUIRE(d_test_report_builder_set_notes(&b,
                                                   "none"));
    D_TEST_REQUIRE(d_test_report_builder_set_title(&b,
                                                   NULL));
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.title),
                          "nightly") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.subtitle),
                          "all modules") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.author),
                          "ci") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.description),
                          "the run") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.notes),
                          "none") == 0);

    d_test_report_builder_set_console(&b,
                                      false);
    d_test_report_builder_set_file(&b,
                                   stderr);
    D_TEST_REQUIRE(!b.console);
    D_TEST_REQUIRE(b.file == stderr);

    d_test_report_builder_free(&b);

    // free empties the report, and the console and file are as new
    D_TEST_REQUIRE(b.console);
    D_TEST_REQUIRE(b.file == NULL);
    D_TEST_REQUIRE(b.report.title.size == 0);

    // seeded with the caller's options
    mine           = defaults;
    mine.color     = D_TEST_SUITE_COLOR_ALWAYS;
    mine.time_unit = D_TEST_SUITE_TIME_MS;
    mine.output    = D_TEST_SUITE_OUTPUT_NONE;

    d_test_report_builder_init_with(&b,
                                    &mine);
    D_TEST_REQUIRE(b.options.color == D_TEST_SUITE_COLOR_ALWAYS);
    D_TEST_REQUIRE(b.options.time_unit == D_TEST_SUITE_TIME_MS);
    D_TEST_REQUIRE(b.options.output == mine.output);

    d_test_report_builder_free(&b);

    // free keeps the options
    D_TEST_REQUIRE(b.options.color == D_TEST_SUITE_COLOR_ALWAYS);
    D_TEST_REQUIRE(b.options.output == mine.output);

    d_test_report_builder_init_with(&b,
                                    NULL);
    D_TEST_REQUIRE(b.options.color == defaults.color);

    d_test_report_builder_free(&b);

    return true;
}

/*
d_tests_test_report_runner_records
  A module, a run unit, a known unit, and a unit of a check with values, a
named test and a counted row: each is in the report as the C++ builder
would have it.
*/
bool
d_tests_test_report_runner_records(void)
{
    struct d_tests_report_capture       cap;
    struct dj_test_report_builder       b;
    struct dj_test_report_check         row;
    const struct dj_test_report_module* m = NULL;
    const struct dj_test_report_unit*   u = NULL;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    D_TEST_REQUIRE(d_test_report_builder_module(&b,
                                                "parse",
                                                "the parser") != NULL);
    D_TEST_REQUIRE(d_test_report_builder_run(
                       &b,
                       "runs",
                       &d_internal_tests_report_runner_passes));
    D_TEST_REQUIRE(!d_test_report_builder_run(
                        &b,
                        "fails",
                        &d_internal_tests_report_runner_fails));
    D_TEST_REQUIRE(!d_test_report_builder_run(&b,
                                              "none",
                                              NULL));
    d_test_report_builder_unit(&b,
                               "known",
                               true);

    d_test_report_builder_open_unit(&b,
                                    "rich",
                                    "a unit of several checks");
    d_test_report_builder_check(&b,
                                "n == 4",
                                "4",
                                "3",
                                false);
    d_test_report_builder_check_test(&b,
                                     "tests_empty",
                                     "an empty input parses",
                                     true);

    d_test_report_check_init(&row);
    D_TEST_REQUIRE(d_test_report_check_init_detail(&row,
                                                   "counts its checks",
                                                   D_TEST_STATUS_PASSED,
                                                   "tests_counted",
                                                   NULL,
                                                   NULL));
    row.counted      = true;
    row.count        = 12;
    row.count_failed = 0;
    D_TEST_REQUIRE(d_test_report_check_say(&row,
                                           "a note"));
    d_test_report_builder_take_row(&b,
                                   &row);

    // the row was taken: it is empty and pending
    D_TEST_REQUIRE(row.expression.size == 0);
    D_TEST_REQUIRE(row.said_count == 0);
    D_TEST_REQUIRE(row.status == D_TEST_STATUS_PENDING);

    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(!b.lost);
    D_TEST_REQUIRE(b.report.module_count == 1);

    m = &b.report.modules[0];
    D_TEST_REQUIRE(strcmp(d_test_report_text(&m->name),
                          "parse") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&m->description),
                          "the parser") == 0);
    D_TEST_REQUIRE(m->unit_count == 5);

    // a run unit is a unit of one check, named as the test
    u = &m->units[0];
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->name),
                          "runs") == 0);
    D_TEST_REQUIRE(u->check_count == 1);
    D_TEST_REQUIRE(u->checks[0].status == D_TEST_STATUS_PASSED);
    D_TEST_REQUIRE(m->units[1].checks[0].status == D_TEST_STATUS_FAILED);
    D_TEST_REQUIRE(m->units[2].checks[0].status == D_TEST_STATUS_FAILED);
    D_TEST_REQUIRE(m->units[3].checks[0].status == D_TEST_STATUS_PASSED);

    // the rich unit: its descriptor and its three rows
    u = &m->units[4];
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->name),
                          "rich") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->description),
                          "a unit of several checks") == 0);
    D_TEST_REQUIRE(u->check_count == 3);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->checks[0].expression),
                          "n == 4") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->checks[0].expected),
                          "4") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->checks[0].actual),
                          "3") == 0);
    D_TEST_REQUIRE(u->checks[0].status == D_TEST_STATUS_FAILED);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->checks[1].expression),
                          "tests_empty") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->checks[1].description),
                          "an empty input parses") == 0);
    D_TEST_REQUIRE(u->checks[1].expected.size == 0);
    D_TEST_REQUIRE(u->checks[1].status == D_TEST_STATUS_PASSED);
    D_TEST_REQUIRE(u->checks[2].counted);
    D_TEST_REQUIRE(u->checks[2].count == 12);
    D_TEST_REQUIRE(u->checks[2].said_count == 1);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&u->checks[2].said[0]),
                          "a note") == 0);

    // the tallies the model derives: 4 + 1 + 1 + 12 checks, 2 + 1 failed
    D_TEST_REQUIRE(d_test_report_total_checks(&b.report) == 18);
    D_TEST_REQUIRE(d_test_report_failed_checks(&b.report) == 3);
    D_TEST_REQUIRE(d_test_report_passed_units(&b.report) == 2);
    D_TEST_REQUIRE(d_test_report_failed_units(&b.report) == 3);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_default_module
  A unit with no module open opens "tests", with no description, and the
next unit goes in it too; a module opened later is a module of its own.
*/
bool
d_tests_test_report_runner_default_module(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));

    d_test_report_builder_unit(&b,
                               "first",
                               true);
    (void)d_test_report_builder_run(&b,
                                    "second",
                                    &d_internal_tests_report_runner_passes);
    d_test_report_builder_open_unit(&b,
                                    "third",
                                    NULL);

    D_TEST_REQUIRE(b.report.module_count == 1);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&b.report.modules[0].name),
                          "tests") == 0);
    D_TEST_REQUIRE(b.report.modules[0].description.size == 0);
    D_TEST_REQUIRE(b.report.modules[0].unit_count == 3);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "TESTING MODULE: tests\n") != NULL);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "description:") == NULL);

    (void)d_test_report_builder_module(&b,
                                       "next",
                                       NULL);
    d_test_report_builder_unit(&b,
                               "fourth",
                               false);

    D_TEST_REQUIRE(b.report.module_count == 2);
    D_TEST_REQUIRE(b.report.modules[1].unit_count == 1);
    D_TEST_REQUIRE(b.module_index == 1);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_no_unit
  With no module open, or a module with no unit, a check of any kind neither
records nor prints, and a row stays the caller's, as it was.
*/
bool
d_tests_test_report_runner_no_unit(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    struct dj_test_report_check   row;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));

    d_test_report_check_init(&row);
    D_TEST_REQUIRE(d_test_report_check_init_detail(&row,
                                                   "kept",
                                                   D_TEST_STATUS_PASSED,
                                                   "tests_kept",
                                                   NULL,
                                                   NULL));

    // no module at all
    d_test_report_builder_check(&b,
                                "x",
                                "1",
                                "1",
                                true);
    d_test_report_builder_check_test(&b,
                                     "t",
                                     "d",
                                     true);
    d_test_report_builder_take_row(&b,
                                   &row);
    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(b.report.module_count == 0);
    D_TEST_REQUIRE(d_tests_report_capture_text(&cap)[0] == '\0');
    D_TEST_REQUIRE(strcmp(d_test_report_text(&row.expression),
                          "tests_kept") == 0);

    // a module, but no unit
    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    d_tests_report_capture_clear(&cap);

    d_test_report_builder_check(&b,
                                "x",
                                "1",
                                "1",
                                true);
    d_test_report_builder_take_row(&b,
                                   &row);
    d_test_report_builder_close_unit(&b);

    D_TEST_REQUIRE(b.report.modules[0].unit_count == 0);
    D_TEST_REQUIRE(d_tests_report_capture_text(&cap)[0] == '\0');
    D_TEST_REQUIRE(strcmp(d_test_report_text(&row.expression),
                          "tests_kept") == 0);
    D_TEST_REQUIRE(!b.lost);
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 1);

    d_test_report_check_free(&row);
    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_lost
  A unit or module that could not be had (as memory running out leaves the
builder) loses what would go in it: the lines still print, the report does
not grow, the assessment says so, and finish fails a run that otherwise
passed. A later unit or module that is had ends it.
*/
bool
d_tests_test_report_runner_lost(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;
    struct dj_test_report_check   row;

    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));

    (void)d_test_report_builder_module(&b,
                                       "m",
                                       NULL);
    d_test_report_builder_open_unit(&b,
                                    "u",
                                    NULL);
    d_test_report_builder_check(&b,
                                "kept",
                                "1",
                                "1",
                                true);

    // the next unit, as if it could not be had
    b.unit_dropped = true;
    d_tests_report_capture_clear(&cap);

    d_test_report_builder_check(&b,
                                "dropped",
                                "1",
                                "1",
                                true);
    D_TEST_REQUIRE(b.lost);
    D_TEST_REQUIRE(b.report.modules[0].units[0].check_count == 1);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "[PASS] dropped  (expected 1, got 1)\n") != NULL);

    // a row to a dropped unit is printed, and stays the caller's
    d_test_report_check_init(&row);
    D_TEST_REQUIRE(d_test_report_check_init_detail(&row,
                                                   NULL,
                                                   D_TEST_STATUS_PASSED,
                                                   "tests_row",
                                                   NULL,
                                                   NULL));
    d_test_report_builder_take_row(&b,
                                   &row);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "    [PASS] tests_row\n") != NULL);
    D_TEST_REQUIRE(row.expression.size != 0);
    d_test_report_check_free(&row);

    // a unit that is had ends it
    d_test_report_builder_open_unit(&b,
                                    "v",
                                    NULL);
    d_test_report_builder_check(&b,
                                "again",
                                "1",
                                "1",
                                true);
    D_TEST_REQUIRE(!b.unit_dropped);
    D_TEST_REQUIRE(b.report.modules[0].units[1].check_count == 1);

    // the module, as if it could not be had: units are lost too
    b.module_dropped = true;
    d_test_report_builder_unit(&b,
                               "orphan",
                               true);
    D_TEST_REQUIRE(b.report.modules[0].unit_count == 2);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "  [PASS] orphan\n") != NULL);

    // the run passed, but finish fails it and says why
    D_TEST_REQUIRE(d_test_report_passed(&b.report));
    D_TEST_REQUIRE(d_test_report_builder_finish(&b) == 1);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "  [PASS] ALL TESTS PASSED\n"
                          "  [FAIL] Results not recorded: memory ran out\n")
                   != NULL);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}

/*
d_tests_test_report_runner_null_arguments
  Every call takes a NULL builder without harm; NULL texts read as "", and
a NULL row is ignored.
*/
bool
d_tests_test_report_runner_null_arguments(void)
{
    struct d_tests_report_capture cap;
    struct dj_test_report_builder b;

    d_test_report_builder_init(NULL);
    d_test_report_builder_init_with(NULL,
                                    NULL);
    d_test_report_builder_free(NULL);
    D_TEST_REQUIRE(!d_test_report_builder_set_title(NULL,
                                                    "t"));
    D_TEST_REQUIRE(!d_test_report_builder_set_subtitle(NULL,
                                                       "t"));
    D_TEST_REQUIRE(!d_test_report_builder_set_author(NULL,
                                                     "t"));
    D_TEST_REQUIRE(!d_test_report_builder_set_description(NULL,
                                                          "t"));
    D_TEST_REQUIRE(!d_test_report_builder_set_notes(NULL,
                                                    "t"));
    d_test_report_builder_set_console(NULL,
                                      false);
    d_test_report_builder_set_file(NULL,
                                   NULL);
    D_TEST_REQUIRE(d_test_report_builder_module(NULL,
                                                "m",
                                                NULL) == NULL);
    D_TEST_REQUIRE(!d_test_report_builder_run(
                        NULL,
                        "r",
                        &d_internal_tests_report_runner_passes));
    d_test_report_builder_unit(NULL,
                               "u",
                               true);
    d_test_report_builder_open_unit(NULL,
                                    "u",
                                    NULL);
    d_test_report_builder_check(NULL,
                                "x",
                                "1",
                                "1",
                                true);
    d_test_report_builder_check_test(NULL,
                                     "t",
                                     "d",
                                     true);
    d_test_report_builder_take_row(NULL,
                                   NULL);
    d_test_report_builder_close_unit(NULL);
    D_TEST_REQUIRE(d_test_report_builder_finish(NULL) == 1);
    D_TEST_REQUIRE(!D_TEST_REPORT_CHECK_INT(NULL,
                                            1,
                                            2));
    D_TEST_REQUIRE(D_TEST_REPORT_CHECK_UINT(NULL,
                                            2u,
                                            2u));

    // NULL texts in a builder
    D_TEST_REQUIRE(d_tests_report_capture_open(&cap,
                                               &b));
    D_TEST_REQUIRE(d_test_report_builder_module(&b,
                                                NULL,
                                                NULL) != NULL);
    d_test_report_builder_unit(&b,
                               NULL,
                               true);
    d_test_report_builder_open_unit(&b,
                                    NULL,
                                    NULL);
    d_test_report_builder_check(&b,
                                NULL,
                                NULL,
                                NULL,
                                true);
    d_test_report_builder_check_test(&b,
                                     NULL,
                                     NULL,
                                     false);
    d_test_report_builder_take_row(&b,
                                   NULL);

    D_TEST_REQUIRE(b.report.modules[0].unit_count == 2);
    D_TEST_REQUIRE(b.report.modules[0].units[1].check_count == 2);
    D_TEST_REQUIRE(strstr(d_tests_report_capture_text(&cap),
                          "    [PASS]   (expected , got )\n"
                          "    [FAIL]   \n") != NULL);

    d_tests_report_capture_close(&cap,
                                 &b);

    return true;
}
