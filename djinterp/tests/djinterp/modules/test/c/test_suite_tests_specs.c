/*******************************************************************************
* djinterp [test]                                       test_suite_tests_specs.c
*
* test_suite.h's suite, section 2: running declarative module specs.
*   The specs under test are built here from small inner test functions, and
* run in inner suites; the inner functions' requires reach the inner suite,
* and the outer test's reach the outer one again afterwards. The check sink's
* test installs one of its own, and makes its own checks only once it has
* given the suite back.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_specs.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.05
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// dj_internal_tests_test_suite_calls
//   variable: how many times the counting inner test has run.
static D_TESTS_TEST_SUITE_PER_THREAD int dj_internal_tests_test_suite_calls = 0;

/*
d_internal_tests_test_suite_inner_counting
  An inner test that counts its runs and passes.
*/
static bool
d_internal_tests_test_suite_inner_counting(void)
{
    dj_internal_tests_test_suite_calls++;
    D_TEST_REQUIRE(dj_internal_tests_test_suite_calls > 0);

    return true;
}

/*
d_internal_tests_test_suite_inner_second_fails
  An inner test whose second of three requires fails.
*/
static bool
d_internal_tests_test_suite_inner_second_fails(void)
{
    D_TEST_REQUIRE(1 == 1);
    D_TEST_REQUIRE(1 == 2);
    D_TEST_REQUIRE(2 == 2);

    return true;
}

/*
d_internal_tests_test_suite_inner_returns_false
  An inner test whose requires hold and which returns false.
*/
static bool
d_internal_tests_test_suite_inner_returns_false(void)
{
    D_TEST_REQUIRE(true);

    return false;
}

/*
d_internal_tests_test_suite_inner_skips
  An inner test that skips itself.
*/
static bool
d_internal_tests_test_suite_inner_skips(void)
{
    D_TEST_SKIP("needs a feature this build lacks");
}

/*
d_internal_tests_test_suite_inner_bare
  An inner test with no require, which returns true: one check, of its return.
*/
static bool
d_internal_tests_test_suite_inner_bare(void)
{
    return true;
}

/*
d_tests_test_suite_spec_runs_once
  Adding a spec runs each test function once.
  Tests the following:
  - the function ran exactly once
  - the run opened one module and one test, and passed
*/
bool
d_tests_test_suite_spec_runs_once(void)
{
    struct dj_test_case_spec row = {
        "counting", "counts its runs",
        d_internal_tests_test_suite_inner_counting };

    dj_internal_tests_test_suite_calls = 0;

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(dj_internal_tests_test_suite_calls == 1);
    D_TEST_REQUIRE(summary.modules == 1);
    D_TEST_REQUIRE(summary.tests == 1);
    D_TEST_REQUIRE(summary.checks == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    free(report);

    return true;
}

/*
d_tests_test_suite_spec_require
  D_TEST_REQUIRE counts each require and stops at the first failure.
  Tests the following:
  - two of three requires ran, one failed
  - the test failed, naming the failed expression
*/
bool
d_tests_test_suite_spec_require(void)
{
    struct dj_test_case_spec row = {
        "second_fails", "fails its second",
        d_internal_tests_test_suite_inner_second_fails };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.checks == 2);
    D_TEST_REQUIRE(summary.checks_failed == 1);
    D_TEST_REQUIRE(summary.tests_failed == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "1 == 2"));
    D_TEST_REQUIRE(!d_tests_test_suite_contains(report,
                                                "2 == 2"));
    free(report);

    return true;
}

/*
d_tests_test_suite_spec_false_return
  A test returning false fails though every require held, and a test with no
require counts its return as one check.
  Tests the following:
  - the false return adds a failed check
  - a bare true return adds one passing check
*/
bool
d_tests_test_suite_spec_false_return(void)
{
    struct dj_test_case_spec row  = {
        "returns_false", "returns false",
        d_internal_tests_test_suite_inner_returns_false };
    struct dj_test_case_spec bare = {
        "bare", "returns true, checks nothing",
        d_internal_tests_test_suite_inner_bare };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.checks == 2);
    D_TEST_REQUIRE(summary.checks_failed == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "the test returned false"));
    free(report);

    report = d_tests_test_suite_run_row(&bare,
                                        NULL,
                                        &summary,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.checks == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    free(report);

    return true;
}

/*
d_tests_test_suite_spec_null_fn
  A row without a function is recorded as failed.
  Tests the following:
  - the test fails with "no test function"
*/
bool
d_tests_test_suite_spec_null_fn(void)
{
    struct dj_test_case_spec row     = { "missing", "has no function", NULL };
    struct dj_test_summary   summary = {0};
    int                      code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.tests_failed == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "no test function"));
    free(report);

    return true;
}

/*
d_tests_test_suite_spec_skip
  D_TEST_SKIP skips a spec test.
  Tests the following:
  - the test counts as skipped, with its reason
  - the run passes
*/
bool
d_tests_test_suite_spec_skip(void)
{
    struct dj_test_case_spec row = { "skips", "skips itself",
                                     d_internal_tests_test_suite_inner_skips };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.tests_skipped == 1);
    D_TEST_REQUIRE(summary.tests_failed == 0);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "needs a feature "
                                               "this build lacks"));
    free(report);

    return true;
}

/*
d_tests_test_suite_spec_filter
  The filter runs only matching tests.
  Tests the following:
  - a filter matching the test's path runs it
  - a filter matching nothing runs nothing, opens no heading, and fails
*/
bool
d_tests_test_suite_spec_filter(void)
{
    struct dj_test_case_spec row = {
        "counting", "counts its runs",
        d_internal_tests_test_suite_inner_counting };

    dj_internal_tests_test_suite_calls = 0;

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              "inner_block/count",
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(dj_internal_tests_test_suite_calls == 1);
    D_TEST_REQUIRE(summary.tests == 1);
    free(report);

    report = d_tests_test_suite_run_row(&row,
                                        "no such test",
                                        &summary,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(dj_internal_tests_test_suite_calls == 1);
    D_TEST_REQUIRE(summary.modules == 0);
    D_TEST_REQUIRE(summary.tests == 0);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(!d_tests_test_suite_contains(report,
                                                "module inner"));
    free(report);

    return true;
}

// dj_internal_tests_test_suite_middle_checks
//   variable: the checks the middle suite counted, read by the nesting test.
static D_TESTS_TEST_SUITE_PER_THREAD size_t
    dj_internal_tests_test_suite_middle_checks = 0;

/*
d_internal_tests_test_suite_inner_middle
  A middle test that runs an inner spec of its own, then requires twice: the
two must reach the middle suite, not the inner one and not stderr.
*/
static bool
d_internal_tests_test_suite_inner_middle(void)
{
    struct dj_test_case_spec row = { "bare", "returns true",
                                     d_internal_tests_test_suite_inner_bare };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    free(report);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE(summary.checks == 1);

    return true;
}

/*
d_tests_test_suite_spec_nesting
  An inner spec run gives the outer suite back to D_TEST_REQUIRE.
  Tests the following:
  - the middle suite counts the middle test's two requires, made after its
    own inner run
*/
bool
d_tests_test_suite_spec_nesting(void)
{
    struct dj_test_case_spec row = { "middle", "runs an inner spec",
                                     d_internal_tests_test_suite_inner_middle };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    dj_internal_tests_test_suite_middle_checks = summary.checks;
    D_TEST_REQUIRE(dj_internal_tests_test_suite_middle_checks == 2);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    free(report);

    return true;
}

// dj_internal_tests_test_suite_expected
//   variable: how many of the expecting inner test's four checks it reached.
static D_TESTS_TEST_SUITE_PER_THREAD int
    dj_internal_tests_test_suite_expected = 0;

/*
d_internal_tests_test_suite_inner_expects
  An inner test whose second of four expectations fails; it goes on to the
end and returns true, and records what each D_TEST_EXPECT gave.
*/
static bool
d_internal_tests_test_suite_inner_expects(void)
{
    const bool first  = D_TEST_EXPECT(1 == 1);
    const bool second = D_TEST_EXPECT(1 == 2);

    dj_internal_tests_test_suite_expected = 2;

    // the values the two gave: true, then false
    if ( (first) &&
         (!second) )
    {
        dj_internal_tests_test_suite_expected++;
    }

    (void)D_TEST_EXPECT(2 == 2);
    dj_internal_tests_test_suite_expected++;

    return true;
}

/*
d_tests_test_suite_spec_expect
  D_TEST_EXPECT counts each check and goes on after a failure.
  Tests the following:
  - every expectation is counted, the failed one once
  - the test reached its end, and each D_TEST_EXPECT gave its check's result
  - a failed expectation fails the test though the test returned true
  - the failed one is reported with its file, line and expression
*/
bool
d_tests_test_suite_spec_expect(void)
{
    struct dj_test_case_spec row = {
        "expects", "four expectations",
        d_internal_tests_test_suite_inner_expects };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    dj_internal_tests_test_suite_expected = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(dj_internal_tests_test_suite_expected == 4);
    D_TEST_REQUIRE(summary.checks == 3);
    D_TEST_REQUIRE(summary.checks_failed == 1);
    D_TEST_REQUIRE(summary.tests_failed == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "test_suite_tests_specs.c:"));
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               ": 1 == 2\n"));
    D_TEST_REQUIRE(!d_tests_test_suite_contains(report,
                                                "the test returned"));
    free(report);

    return true;
}

// dj_tests_test_suite_point
//   struct: a pair, for a compound literal whose braces hold a bare comma.
struct dj_tests_test_suite_point
{
    int x;
    int y;
};

/*
d_internal_tests_test_suite_inner_variadic
  An inner test whose requires hold a comma no parenthesis protects: a
compound literal's, which C's preprocessor splits as it splits a C++
template's arguments.
*/
static bool
d_internal_tests_test_suite_inner_variadic(void)
{
    D_TEST_REQUIRE((struct dj_tests_test_suite_point){ 1, 2 }.y == 2);
    D_TEST_REQUIRE((struct dj_tests_test_suite_point){ 3, 4 }.x == 4);

    return true;
}

/*
d_tests_test_suite_spec_variadic
  D_TEST_REQUIRE takes an expression with a bare comma.
  Tests the following:
  - both requires are made, and the second fails and stops the test
  - the failed one's text is the whole expression, its comma included
*/
bool
d_tests_test_suite_spec_variadic(void)
{
    struct dj_test_case_spec row = {
        "variadic", "two bare commas",
        d_internal_tests_test_suite_inner_variadic };

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&row,
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.checks == 2);
    D_TEST_REQUIRE(summary.checks_failed == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "(struct dj_tests_test_suite_"
                                               "point){ 3, 4 }.x == 4\n"));
    free(report);

    return true;
}

// dj_internal_tests_test_suite_case_rows
//   constant: two rows written by D_TEST_CASE.
static const struct dj_test_case_spec dj_internal_tests_test_suite_case_rows[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_inner_bare,
                "returns true"),
    D_TEST_CASE(d_internal_tests_test_suite_inner_returns_false,
                "returns false")
};

/*
d_tests_test_suite_spec_case
  D_TEST_CASE writes a row named after its function.
  Tests the following:
  - each row's name is its function's name, its descriptor as given, and
    its function the one named
  - the rows run as any other: one passes, one fails, under their names
*/
bool
d_tests_test_suite_spec_case(void)
{
    const struct dj_test_case_spec* const rows =
        dj_internal_tests_test_suite_case_rows;

    D_TEST_REQUIRE(strcmp(rows[0].name,
                          "d_internal_tests_test_suite_inner_bare") == 0);
    D_TEST_REQUIRE(strcmp(rows[0].descriptor,
                          "returns true") == 0);
    D_TEST_REQUIRE(rows[0].fn == d_internal_tests_test_suite_inner_bare);
    D_TEST_REQUIRE(strcmp(
                       rows[1].name,
                       "d_internal_tests_test_suite_inner_returns_false") == 0);
    D_TEST_REQUIRE(
        rows[1].fn == d_internal_tests_test_suite_inner_returns_false);

    struct dj_test_summary summary = {0};
    int                    code    = 0;

    char* report = d_tests_test_suite_run_row(&rows[0],
                                              NULL,
                                              &summary,
                                              &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(report,
                                               "[PASS] d_internal_tests_"
                                               "test_suite_inner_bare\n"));
    free(report);
    report = d_tests_test_suite_run_row(&rows[1],
                                        NULL,
                                        &summary,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_REQUIRE(d_tests_test_suite_contains(
                       report,
                       "[FAIL] d_internal_tests_test_suite_"
                       "inner_returns_false\n"));
    free(report);

    return true;
}

// dj_internal_tests_test_suite_sink_tally
//   struct: what the sink's test's sink was given.
struct dj_internal_tests_test_suite_sink_tally
{
    int  checks;
    int  failed;
    int  skips;
    int  notes;
    int  line;
    bool file_given;
    bool text_kept;
    bool reason_kept;
    bool note_kept;
    bool diff_noted;
};

/*
d_internal_tests_test_suite_sink_check
  The sink's check function: counts the check, and keeps what the first
failed one said.
*/
static void
d_internal_tests_test_suite_sink_check(
    void*       _context,
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
)
{
    struct dj_internal_tests_test_suite_sink_tally* tally = _context;

    (void)_message;
    tally->checks++;

    // the first failed check's text, file and line
    if ( (!_result) &&
         (tally->failed++ == 0) )
    {
        tally->line       = _line;
        tally->file_given = (_file != NULL);
        tally->text_kept  = ( (_text) &&
                              (strcmp(_text,
                                      "1 == 2") == 0) );
    }

    return;
}

/*
d_internal_tests_test_suite_sink_skip
  The sink's skip function.
*/
static void
d_internal_tests_test_suite_sink_skip(
    void*       _context,
    const char* _reason
)
{
    struct dj_internal_tests_test_suite_sink_tally* tally = _context;

    tally->skips++;
    tally->reason_kept = ( (_reason) &&
                           (strcmp(_reason,
                                   "not here") == 0) );

    return;
}

/*
d_internal_tests_test_suite_sink_note
  The sink's note function: a formatted note, or a text check's.
*/
static void
d_internal_tests_test_suite_sink_note(
    void*       _context,
    const char* _text
)
{
    struct dj_internal_tests_test_suite_sink_tally* tally = _context;

    tally->notes++;

    // the formatted note, or the text check's, which says where
    if ( (_text) &&
         (strcmp(_text,
                 "note 7") == 0) )
    {
        tally->note_kept = true;
    }
    else if ( (_text) &&
              (d_tests_test_suite_contains(_text,
                                           "line 1 differs")) )
    {
        tally->diff_noted = true;
    }

    return;
}

/*
d_internal_tests_test_suite_inner_sink_checks
  An inner test, run by a C suite while the sink's test has its sink
installed, whose require fails: the inner suite counts it, not the sink.
*/
static bool
d_internal_tests_test_suite_inner_sink_checks(void)
{
    D_TEST_REQUIRE(1 == 2);

    return true;
}

/*
d_tests_test_suite_spec_sink
  While a check sink is installed, the spec macros, a check with no suite and
a text check with no suite go to it; a spec run hides it, and gives it back.
  Tests the following:
  - installing gives back the sink before, and installing that again gives
    back this one
  - a passing and a failing require, an expectation, a check with no suite
    and a failed text check with no suite: five checks, two failed, the
    first failure's text, file and line kept
  - a skip, with its reason, and two notes: a formatted one and the text
    check's, which says where the texts differ
  - a C suite run meanwhile counts its own test's failed require, and the
    sink nothing of it
  - a sink with no functions drops what it is given
*/
bool
d_tests_test_suite_spec_sink(void)
{
    struct dj_internal_tests_test_suite_sink_tally tally = {0};
    const struct dj_test_check_sink                sink  = {
        d_internal_tests_test_suite_sink_check,
        d_internal_tests_test_suite_sink_skip,
        d_internal_tests_test_suite_sink_note,
        &tally };
    const struct dj_test_check_sink      silent = { NULL, NULL, NULL, NULL };
    struct dj_test_case_spec             row    = {
        "inner", "fails a require",
        d_internal_tests_test_suite_inner_sink_checks };
    struct dj_test_summary               summary = {0};
    int                                  code    = 0;
    int                                  line    = 0;
    bool                                 values  = false;

    const struct dj_test_check_sink* const before =
        d_test_suite_set_check_sink(&sink);

    // what the spec macros would have counted against this test; each
    // macro's value is the check's
    values = d_test_suite_require(1 == 1,
                                  "1 == 1",
                                  __FILE__,
                                  __LINE__);
    line   = __LINE__ + 1;
    values = ( (!d_test_suite_require(1 == 2,
                                      "1 == 2",
                                      __FILE__,
                                      line)) &&
               (values) );
    values = ( (D_TEST_EXPECT(2 == 2)) &&
               (values) );
    values = ( (D_TEST_CHECK(NULL,
                             3 == 3)) &&
               (values) );
    values = ( (!d_test_suite_check_text(NULL,
                                         "differs",
                                         d_test_text_cstr("a\n"),
                                         d_test_text_cstr("b\n"))) &&
               (values) );
    d_test_suite_skip_current("not here");
    (void)d_test_suite_note_current("note %d",
                                    7);

    // a spec run meanwhile keeps its own checks
    char* const report = d_tests_test_suite_run_row(&row,
                                                    NULL,
                                                    &summary,
                                                    &code);

    // a sink with nothing to call drops all of it
    const struct dj_test_check_sink* const mine =
        d_test_suite_set_check_sink(&silent);

    (void)d_test_suite_require(1 == 2,
                               "dropped",
                               __FILE__,
                               __LINE__);
    d_test_suite_skip_current("dropped");
    (void)d_test_suite_note_current("dropped");

    const struct dj_test_check_sink* const was_silent =
        d_test_suite_set_check_sink(before);

    // the suite is back: this test's own checks
    D_TEST_REQUIRE(mine == &sink);
    D_TEST_REQUIRE(was_silent == &silent);
    D_TEST_REQUIRE(values);
    D_TEST_REQUIRE(tally.checks == 5);
    D_TEST_REQUIRE(tally.failed == 2);
    D_TEST_REQUIRE(tally.line == line);
    D_TEST_REQUIRE(tally.file_given);
    D_TEST_REQUIRE(tally.text_kept);
    D_TEST_REQUIRE(tally.skips == 1);
    D_TEST_REQUIRE(tally.reason_kept);
    D_TEST_REQUIRE(tally.notes == 2);
    D_TEST_REQUIRE(tally.note_kept);
    D_TEST_REQUIRE(tally.diff_noted);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_REQUIRE(summary.checks == 1);
    D_TEST_REQUIRE(summary.checks_failed == 1);
    D_TEST_REQUIRE(code == D_TEST_SUITE_EXIT_FAILED);
    free(report);

    return true;
}
