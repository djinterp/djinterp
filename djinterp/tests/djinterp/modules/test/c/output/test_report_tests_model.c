/*******************************************************************************
* djinterp [test.output]                               test_report_tests_model.c
*
* The model block of test_report_tests.h: the check, the unit, the module and
* the report, with their tallies and verdicts, and every call given NULL.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_tests_model.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_tests.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcmp, strcmp


/*
d_internal_tests_test_report_is
  Whether one of the report's texts holds exactly `_expected`.
*/
static bool
d_internal_tests_test_report_is(
    const struct dj_string* _text,
    const char*             _expected
)
{
    return ( (strcmp(d_test_report_text(_text),
                     _expected) == 0) &&
             (_text->size == strlen(_expected)) );
}

/*
d_internal_tests_test_report_unit_of
  Fills a unit with one check of each status given, through add_check, so
its verdict is derived.
*/
static bool
d_internal_tests_test_report_unit_of(
    struct dj_test_report_unit* _unit,
    const dj_test_status*       _statuses,
    size_t                      _count
)
{
    size_t i = 0;

    // each status, a check
    for (i = 0; i < _count; ++i)
    {
        // no memory
        if (d_test_report_unit_add_check(_unit,
                                         "check",
                                         _statuses[i]) == NULL)
        {
            return false;
        }
    }

    return true;
}

/*
d_tests_test_report_check_rows
  A check's texts and status as made; an uncounted row is one check of its
status (skipped and pending neither passed nor failed, error failed); a
counted row is what it counted, and never passes fewer than none.
*/
bool
d_tests_test_report_check_rows(void)
{
    struct dj_test_report_check c;   // filled
    struct dj_test_report_check d;   // filled

    d_test_report_check_init(&c);
    D_TEST_REQUIRE(c.status == D_TEST_STATUS_PENDING);
    D_TEST_REQUIRE(c.description.text == NULL);
    D_TEST_REQUIRE(strcmp(d_test_report_text(&c.description),
                          "") == 0);
    D_TEST_REQUIRE(!d_test_report_check_passed(&c));
    D_TEST_REQUIRE(d_test_report_check_checks_made(&c) == 1u);
    D_TEST_REQUIRE(d_test_report_check_checks_passed(&c) == 0u);
    D_TEST_REQUIRE(d_test_report_check_checks_failed(&c) == 0u);

    D_TEST_REQUIRE(d_test_report_check_init_with(&c,
                                                 "it holds",
                                                 D_TEST_STATUS_PASSED));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&c.description,
                                                   "it holds"));
    D_TEST_REQUIRE(d_test_report_check_passed(&c));
    D_TEST_REQUIRE(d_test_report_check_checks_passed(&c) == 1u);
    d_test_report_check_free(&c);

    D_TEST_REQUIRE(d_test_report_check_init_detail(&d,
                                                   "a equals b",
                                                   D_TEST_STATUS_ERROR,
                                                   "a == b",
                                                   "2",
                                                   "3"));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&d.expression,
                                                   "a == b"));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&d.expected,
                                                   "2"));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&d.actual,
                                                   "3"));
    D_TEST_REQUIRE(d_test_report_check_checks_failed(&d) == 1u);

    d.status = D_TEST_STATUS_SKIPPED;
    D_TEST_REQUIRE(d_test_report_check_checks_made(&d) == 1u);
    D_TEST_REQUIRE(d_test_report_check_checks_passed(&d) == 0u);
    D_TEST_REQUIRE(d_test_report_check_checks_failed(&d) == 0u);

    // a counted row: what it counted
    d.counted      = true;
    d.count        = 5u;
    d.count_failed = 2u;
    D_TEST_REQUIRE(d_test_report_check_checks_made(&d) == 5u);
    D_TEST_REQUIRE(d_test_report_check_checks_passed(&d) == 3u);
    D_TEST_REQUIRE(d_test_report_check_checks_failed(&d) == 2u);

    // more failed than made: none passed, not a wrap
    d.count_failed = 9u;
    D_TEST_REQUIRE(d_test_report_check_checks_passed(&d) == 0u);
    D_TEST_REQUIRE(d_test_report_check_checks_failed(&d) == 9u);

    d_test_report_check_free(&d);
    D_TEST_REQUIRE(d.expression.text == NULL);
    D_TEST_REQUIRE(!d.counted);
    D_TEST_REQUIRE(d.status == D_TEST_STATUS_PENDING);

    return true;
}

/*
d_tests_test_report_check_said
  Lines said are kept in order with their lengths, a NUL among them; a line
of no bytes is a line; freeing leaves nothing said.
*/
bool
d_tests_test_report_check_said(void)
{
    struct dj_test_report_check c;   // filled
    const char                  nul[5] = { 'a', '\0', 'b', 'c', '\0' };

    d_test_report_check_init(&c);

    D_TEST_REQUIRE(d_test_report_check_say(&c,
                                           "FAIL x.c:3: no"));
    D_TEST_REQUIRE(d_test_report_check_say_n(&c,
                                             nul,
                                             4u));
    D_TEST_REQUIRE(d_test_report_check_say_n(&c,
                                             NULL,
                                             0u));
    D_TEST_REQUIRE(!d_test_report_check_say_n(&c,
                                              NULL,
                                              3u));
    D_TEST_REQUIRE(!d_test_report_check_say(&c,
                                            NULL));

    D_TEST_REQUIRE(c.said_count == 3u);
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&c.said[0],
                                                   "FAIL x.c:3: no"));
    D_TEST_REQUIRE(c.said[1].size == 4u);
    D_TEST_REQUIRE(memcmp(c.said[1].text,
                          nul,
                          4u) == 0);
    D_TEST_REQUIRE(c.said[2].size == 0u);

    d_test_report_check_free(&c);
    D_TEST_REQUIRE(c.said == NULL);
    D_TEST_REQUIRE(c.said_count == 0u);

    return true;
}

/*
d_tests_test_report_unit_derives
  An empty unit is empty; its verdict is derived again on every add, so one
failure among passes makes it failed, and a later pending check does not
lift it; an all-skipped unit passes; an unknown status counts as an error.
*/
bool
d_tests_test_report_unit_derives(void)
{
    struct dj_test_report_unit u;   // filled
    const dj_test_status       skips[3] = { D_TEST_STATUS_SKIPPED,
                                            D_TEST_STATUS_SKIPPED,
                                            D_TEST_STATUS_SKIPPED };

    d_test_report_unit_init(&u);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(!d_test_report_unit_passed(&u));

    D_TEST_REQUIRE(d_test_report_unit_add_check(&u,
                                                "one",
                                                D_TEST_STATUS_PASSED) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_PASSED);
    D_TEST_REQUIRE(d_test_report_unit_add_check(&u,
                                                "two",
                                                D_TEST_STATUS_PENDING) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_PENDING);
    D_TEST_REQUIRE(d_test_report_unit_add_check(&u,
                                                "three",
                                                D_TEST_STATUS_FAILED) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(d_test_report_unit_add_check(&u,
                                                "four",
                                                D_TEST_STATUS_PENDING) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(u.check_count == 4u);
    d_test_report_unit_free(&u);

    D_TEST_REQUIRE(d_internal_tests_test_report_unit_of(&u,
                                                        skips,
                                                        3u));
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_PASSED);

    // a status no value names counts as an error
    D_TEST_REQUIRE(d_test_report_unit_add_check(&u,
                                                "odd",
                                                (dj_test_status)7) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(d_test_report_unit_failed_checks(&u) == 0u);
    d_test_report_unit_free(&u);

    return true;
}

/*
d_tests_test_report_unit_pins
  A pinned verdict holds against later checks; a verdict assigned to the
field without pinning is derived again by the next add, as in C++.
*/
bool
d_tests_test_report_unit_pins(void)
{
    struct dj_test_report_unit u;   // filled

    D_TEST_REQUIRE(d_test_report_unit_init_named(&u,
                                                 "pinned",
                                                 NULL));
    d_test_report_unit_set_verdict(&u,
                                   D_TEST_REPORT_PENDING);
    D_TEST_REQUIRE(d_test_report_unit_add_result(&u,
                                                 "fine",
                                                 true) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_PENDING);
    D_TEST_REQUIRE(u.pinned);
    d_test_report_unit_free(&u);
    D_TEST_REQUIRE(!u.pinned);

    d_test_report_unit_init(&u);
    u.verdict = D_TEST_REPORT_FAILED;
    D_TEST_REQUIRE(d_test_report_unit_add_result(&u,
                                                 "fine",
                                                 true) != NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_PASSED);
    d_test_report_unit_free(&u);

    return true;
}

/*
d_tests_test_report_unit_tallies
  A unit's tallies sum its rows: counted rows what they counted, others one;
a check taken whole moves in and leaves its source empty; a result with
detail uses its expression as its description.
*/
bool
d_tests_test_report_unit_tallies(void)
{
    struct dj_test_report_unit   u;        // filled
    struct dj_test_report_check  row;      // filled
    struct dj_test_report_check* stored = NULL;

    D_TEST_REQUIRE(d_test_report_unit_init_named(&u,
                                                 "tallies",
                                                 "a descriptor"));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&u.description,
                                                   "a descriptor"));

    D_TEST_REQUIRE(d_test_report_check_init_with(&row,
                                                  "a function",
                                                  D_TEST_STATUS_FAILED));
    row.counted      = true;
    row.count        = 10u;
    row.count_failed = 3u;
    D_TEST_REQUIRE(d_test_report_check_say(&row,
                                           "FAIL f.c:1: x"));

    stored = d_test_report_unit_take_check(&u,
                                           &row);
    D_TEST_REQUIRE(stored != NULL);
    D_TEST_REQUIRE(stored->said_count == 1u);
    D_TEST_REQUIRE(row.description.text == NULL);
    D_TEST_REQUIRE(row.said == NULL);
    D_TEST_REQUIRE(u.verdict == D_TEST_REPORT_FAILED);

    D_TEST_REQUIRE(d_test_report_unit_add_result(&u,
                                                 "passes",
                                                 true) != NULL);
    stored = d_test_report_unit_add_result_detail(&u,
                                                  "x < y",
                                                  "1",
                                                  "4",
                                                  false);
    D_TEST_REQUIRE(stored != NULL);
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&stored->description,
                                                   "x < y"));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&stored->expression,
                                                   "x < y"));
    D_TEST_REQUIRE(stored->status == D_TEST_STATUS_FAILED);
    D_TEST_REQUIRE(d_test_report_unit_add_check(&u,
                                                "skipped",
                                                D_TEST_STATUS_SKIPPED) != NULL);

    D_TEST_REQUIRE(d_test_report_unit_total_checks(&u) == 13u);
    D_TEST_REQUIRE(d_test_report_unit_passed_checks(&u) == 8u);
    D_TEST_REQUIRE(d_test_report_unit_failed_checks(&u) == 4u);

    d_test_report_unit_free(&u);

    return true;
}

/*
d_tests_test_report_module_tallies
  A module's unit tallies and verdict: a pending unit counts as failed, an
empty one as neither, and the verdict passes over empty units; a module of
no units is empty and not passed; a result unit's check takes its name.
*/
bool
d_tests_test_report_module_tallies(void)
{
    struct dj_test_report_module m;    // filled
    struct dj_test_report_unit*  u    = NULL;
    const dj_test_status         ok[2] = { D_TEST_STATUS_PASSED,
                                           D_TEST_STATUS_PASSED };

    D_TEST_REQUIRE(d_test_report_module_init_named(&m,
                                                   "core",
                                                   "the core"));
    D_TEST_REQUIRE(d_test_report_module_verdict(&m) == D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(!d_test_report_module_passed(&m));

    u = d_test_report_module_add_result_unit(&m,
                                             "leaf",
                                             true);
    D_TEST_REQUIRE(u != NULL);
    D_TEST_REQUIRE(u->check_count == 1u);
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&u->checks[0].description,
                                                   "leaf"));

    u = d_test_report_module_add_unit(&m,
                                      "two passes",
                                      NULL);
    D_TEST_REQUIRE(u != NULL);
    D_TEST_REQUIRE(d_internal_tests_test_report_unit_of(u,
                                                        ok,
                                                        2u));

    D_TEST_REQUIRE(d_test_report_module_add_unit(&m,
                                                 "empty",
                                                 NULL) != NULL);
    D_TEST_REQUIRE(d_test_report_module_verdict(&m) == D_TEST_REPORT_PASSED);

    u = d_test_report_module_add_unit(&m,
                                      "pending",
                                      NULL);
    D_TEST_REQUIRE(u != NULL);
    D_TEST_REQUIRE(d_test_report_unit_add_check(u,
                                                "later",
                                                D_TEST_STATUS_PENDING) != NULL);
    D_TEST_REQUIRE(d_test_report_module_verdict(&m) == D_TEST_REPORT_PENDING);

    D_TEST_REQUIRE(d_test_report_module_add_result_unit(&m,
                                                        "broken",
                                                        false) != NULL);
    D_TEST_REQUIRE(d_test_report_module_verdict(&m) == D_TEST_REPORT_FAILED);

    D_TEST_REQUIRE(d_test_report_module_total_units(&m) == 5u);
    D_TEST_REQUIRE(d_test_report_module_passed_units(&m) == 2u);
    D_TEST_REQUIRE(d_test_report_module_failed_units(&m) == 2u);
    D_TEST_REQUIRE(d_test_report_module_total_checks(&m) == 5u);
    D_TEST_REQUIRE(d_test_report_module_passed_checks(&m) == 3u);
    D_TEST_REQUIRE(d_test_report_module_failed_checks(&m) == 1u);

    d_test_report_module_free(&m);
    D_TEST_REQUIRE(m.units == NULL);

    return true;
}

/*
d_tests_test_report_report_tallies
  A run's tallies sum its modules'; an empty module counts as failed but is
passed over by the verdict; a run of only empty modules is empty, so not
passed, so exit code 1; a clean run exits 0; a module taken whole moves in.
*/
bool
d_tests_test_report_report_tallies(void)
{
    struct dj_test_report         r;   // filled
    struct dj_test_report_module  whole;   // filled
    struct dj_test_report_module* m = NULL;

    d_test_report_init(&r);
    D_TEST_REQUIRE(d_test_report_verdict(&r) == D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(d_test_report_exit_code(&r) == 1);

    D_TEST_REQUIRE(d_test_report_add_module(&r,
                                            "empty",
                                            NULL) != NULL);
    D_TEST_REQUIRE(d_test_report_failed_modules(&r) == 1u);
    D_TEST_REQUIRE(d_test_report_verdict(&r) == D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(d_test_report_exit_code(&r) == 1);

    m = d_test_report_add_module(&r,
                                 "good",
                                 "passes");
    D_TEST_REQUIRE(m != NULL);
    D_TEST_REQUIRE(d_test_report_module_add_result_unit(m,
                                                        "a",
                                                        true) != NULL);
    D_TEST_REQUIRE(d_test_report_module_add_result_unit(m,
                                                        "b",
                                                        true) != NULL);
    D_TEST_REQUIRE(d_test_report_verdict(&r) == D_TEST_REPORT_PASSED);
    D_TEST_REQUIRE(d_test_report_exit_code(&r) == 0);
    D_TEST_REQUIRE(d_test_report_passed_modules(&r) == 1u);
    D_TEST_REQUIRE(d_test_report_failed_modules(&r) == 1u);

    D_TEST_REQUIRE(d_test_report_module_init_named(&whole,
                                                   "bad",
                                                   NULL));
    D_TEST_REQUIRE(d_test_report_module_add_result_unit(&whole,
                                                        "c",
                                                        false) != NULL);
    D_TEST_REQUIRE(d_test_report_take_module(&r,
                                             &whole) != NULL);
    D_TEST_REQUIRE(whole.units == NULL);

    D_TEST_REQUIRE(d_test_report_total_modules(&r) == 3u);
    D_TEST_REQUIRE(d_test_report_total_units(&r) == 3u);
    D_TEST_REQUIRE(d_test_report_passed_units(&r) == 2u);
    D_TEST_REQUIRE(d_test_report_failed_units(&r) == 1u);
    D_TEST_REQUIRE(d_test_report_total_checks(&r) == 3u);
    D_TEST_REQUIRE(d_test_report_passed_checks(&r) == 2u);
    D_TEST_REQUIRE(d_test_report_failed_checks(&r) == 1u);
    D_TEST_REQUIRE(d_test_report_verdict(&r) == D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(d_test_report_exit_code(&r) == 1);

    D_TEST_REQUIRE(d_string_assign_cstr(&r.title,
                                        "nightly"));
    D_TEST_REQUIRE(d_internal_tests_test_report_is(&r.title,
                                                   "nightly"));

    d_test_report_free(&r);
    D_TEST_REQUIRE(r.modules == NULL);
    D_TEST_REQUIRE(r.title.text == NULL);

    return true;
}

/*
d_tests_test_report_null_arguments
  Every call takes NULL where a struct is wanted and answers as its contract
says: nothing done, NULL, false, 0, or an empty verdict.
*/
bool
d_tests_test_report_null_arguments(void)
{
    struct dj_test_report_unit u;   // filled

    d_test_report_check_init(NULL);
    d_test_report_check_free(NULL);
    d_test_report_unit_init(NULL);
    d_test_report_unit_free(NULL);
    d_test_report_unit_set_verdict(NULL,
                                   D_TEST_REPORT_PASSED);
    d_test_report_module_init(NULL);
    d_test_report_module_free(NULL);
    d_test_report_init(NULL);
    d_test_report_free(NULL);

    D_TEST_REQUIRE(strcmp(d_test_report_text(NULL),
                          "") == 0);
    D_TEST_REQUIRE(!d_test_report_check_init_with(NULL,
                                                  "x",
                                                  D_TEST_STATUS_PASSED));
    D_TEST_REQUIRE(!d_test_report_check_passed(NULL));
    D_TEST_REQUIRE(d_test_report_check_checks_made(NULL) == 0u);
    D_TEST_REQUIRE(!d_test_report_unit_init_named(NULL,
                                                  "x",
                                                  NULL));
    D_TEST_REQUIRE(d_test_report_unit_add_result(NULL,
                                                 "x",
                                                 true) == NULL);
    D_TEST_REQUIRE(d_test_report_unit_total_checks(NULL) == 0u);
    D_TEST_REQUIRE(!d_test_report_unit_passed(NULL));

    d_test_report_unit_init(&u);
    D_TEST_REQUIRE(d_test_report_unit_take_check(&u,
                                                 NULL) == NULL);
    D_TEST_REQUIRE(d_test_report_module_take_unit(NULL,
                                                  &u) == NULL);
    D_TEST_REQUIRE(d_test_report_module_add_unit(NULL,
                                                 "x",
                                                 NULL) == NULL);
    D_TEST_REQUIRE(d_test_report_module_verdict(NULL) == D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(d_test_report_module_total_units(NULL) == 0u);
    D_TEST_REQUIRE(d_test_report_add_module(NULL,
                                            "x",
                                            NULL) == NULL);
    D_TEST_REQUIRE(d_test_report_verdict(NULL) == D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(d_test_report_total_checks(NULL) == 0u);
    D_TEST_REQUIRE(d_test_report_exit_code(NULL) == 1);
    D_TEST_REQUIRE(!d_test_report_pass_rate(1u,
                                            2u,
                                            NULL));
    D_TEST_REQUIRE(!d_test_report_file_name_at(NULL,
                                               NULL,
                                               0u,
                                               NULL,
                                               NULL,
                                               NULL,
                                               NULL,
                                               NULL));

    return true;
}
