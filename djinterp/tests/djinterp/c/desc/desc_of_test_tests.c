/*******************************************************************************
* djinterp [desc]                                           desc_of_test_tests.c
*
*   The suite of desc's describers of DTest's C types (desc/of/test_desc.h),
* in DTest's C face: each type against its describer's record of it; then
* a run's summary and options, and a module's, a block's and a test's
* spec, each in facts and in each ring, a spec's contents included.
* Expectations follow the knobs a build has.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_test_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stdbool.h>  // bool, false, true
#include <stddef.h>   // NULL, size_t
#include <stdio.h>    // stderr
#include <string.h>   // memset
// djinterp
#include "../../../../inc/djinterp/c/desc/of/test_desc.h"     // the describers
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"  // an ostream


//==============================================================================
// 1.  THE TESTS
//==============================================================================

/*
d_tests_desc_of_test_layout
  DTest's records against its types.
  Tests the following:
  - each type against its record, and the describers' build against this
    program's, as d_tests_of_layout does
*/
static
void
d_tests_desc_of_test_layout(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_of_layout* rows  = NULL;
    size_t count = d_desc_of_test_layout_here(&rows);
    size_t index = count;
    int    agree = d_desc_of_test_agrees(&index);

    d_tests_of_layout(_suite,
                      "DTest",
                      D_INTERNAL_DESC_OF_TEST,
                      rows,
                      count,
                      agree,
                      index);

    return;
}

#if D_INTERNAL_DESC_OF_TEST

/**
 * @brief The bound test of a spec's two, the other left unbound.
 *
 * @return true, always.
 */
static
bool
d_tests_of_pass(void)
{
    return true;
}

static const struct dj_test_case_spec dj_internal_tests_of_cases[] =
{
    { "d_tests_one", "#1: one holds", d_tests_of_pass, 0, NULL, NULL,
    __FILE__, __LINE__ },
    { "d_tests_two", "", NULL, 0, NULL, NULL, __FILE__, __LINE__ }
};

static const struct dj_test_block_spec dj_internal_tests_of_blocks[] =
{
    { "register", "the register", dj_internal_tests_of_cases, 2u,
      NULL, NULL, NULL, NULL, NULL }
};

static const struct dj_test_module_spec dj_internal_tests_of_module =
{
    "dtime", "dtime's suite", dj_internal_tests_of_blocks, 1u, NULL, NULL, NULL
};

/*
d_tests_desc_of_test_summary
  A run's summary, its facts and prose.
  Tests the following:
  - a summary's facts, the tests passed derived from the failed and the
    skipped
  - passing, failing and empty in prose, with the failures and skips in
    the sentence and the modules in the detail
*/
static
void
d_tests_desc_of_test_summary(
    struct dj_test_suite* _suite
)
{
    struct dj_test_summary  summary = { 0 };
    struct dj_tests_of_keep keep = { 0 };
    char                    text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a run's summary");
    memset(&summary,
           0,
           sizeof(summary));
    summary.modules = 1u;
    summary.tests   = 30u;
    summary.checks  = 275u;
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_summary),
                         &summary,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a passing run",
                    text,
                    D_TESTS_OF_A "passing test summary with 30 tests and 275 "
                    "checks. It opened 1 module.");
#endif

    summary.tests_failed  = 3u;
    summary.checks_failed = 4u;
    summary.tests_skipped = 1u;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_summary),
                                     &summary,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "passed",
                                    0u))           &&
                   (d_tests_of_is(&keep,
                                  "tests_passed",
                                  0u,
                                  26u))            &&
                   (d_tests_of_is(&keep,
                                  "checks_failed",
                                  0u,
                                  4u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_summary),
                         &summary,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a failing run",
                    text,
                    D_TESTS_OF_A "failing test summary with 30 tests and 275 "
                    "checks. Its failures: 3 tests and 4 checks. It skipped "
                    "1 test.");
    memset(&summary,
           0,
           sizeof(summary));
    (void)d_tests_of_say(D_DESC_OF(dj_test_summary),
                         &summary,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an empty run",
                    text,
                    D_TESTS_OF_AN "empty test summary");
#else
    (void)text;
#endif

    // a run with no test fails, as DTest's verdict has it
    memset(&summary,
           0,
           sizeof(summary));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_summary),
                                     &summary,
                                     &keep) == 0) &&
                   (d_tests_of_flag(&keep,
                                    "passed",
                                    0u)) ));

    return;
}

/*
d_tests_desc_of_test_summary_stop
  The summary of a run that stopped.
  Tests the following:
  - a stopped run's tests not run: a fact, kept out of the tests passed,
    and failing the run even with no failure, as DTest's verdict has it
  - the expected texts rewritten, and the time when the run was timed;
    none when it was not
  - in prose: failing at the line; the stop, and the texts rewritten, at
    the sentence; no failures sentence for a run that failed none
*/
static
void
d_tests_desc_of_test_summary_stop(
    struct dj_test_suite* _suite
)
{
    struct dj_test_summary     summary = { 0 };
    struct dj_tests_of_keep    keep = { 0 };
    char                       text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a stopped run's summary");
    memset(&summary,
           0,
           sizeof(summary));
    summary.modules        = 1u;
    summary.tests          = 30u;
    summary.checks         = 275u;
    summary.tests_failed   = 3u;
    summary.checks_failed  = 4u;
    summary.tests_skipped  = 1u;
    summary.tests_not_run  = 6u;
    summary.checks_updated = 2u;
    summary.elapsed_ns     = 1500.0;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_summary),
                                     &summary,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "passed",
                                    0u))           &&
                   (d_tests_of_is(&keep,
                                  "tests_passed",
                                  0u,
                                  20u))            &&
                   (d_tests_of_is(&keep,
                                  "tests_not_run",
                                  0u,
                                  6u))             &&
                   (d_tests_of_is(&keep,
                                  "checks_updated",
                                  0u,
                                  2u)) ));
    const struct dj_desc_fact* fact = d_tests_of_find(&keep,
                                                      "elapsed_ns",
                                                      0u);
    D_TESTS_FACT(_suite,
                 ( (fact != NULL)                              &&
                   (fact->value.kind == D_OSTREAM_VALUE_REAL)  &&
                   (fact->value.real == 1500.0) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_summary),
                         &summary,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a stopped run",
                    text,
                    D_TESTS_OF_A "failing test summary with 30 tests and 275 "
                    "checks. Its failures: 3 tests and 4 checks. It stopped "
                    "early, with 6 tests not run. It skipped 1 test. It "
                    "rewrote 2 expected texts.");
#endif

    // a stop with no failure of its own still fails; untimed, no time
    memset(&summary,
           0,
           sizeof(summary));
    summary.tests         = 5u;
    summary.checks        = 9u;
    summary.tests_not_run = 1u;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_summary),
                                     &summary,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "passed",
                                    0u))           &&
                   (d_tests_of_is(&keep,
                                  "tests_passed",
                                  0u,
                                  4u))             &&
                   (d_tests_of_text(&keep,
                                    "elapsed_ns",
                                    NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_summary),
                         &summary,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a stop with no failure",
                    text,
                    D_TESTS_OF_A "failing test summary with 5 tests and 9 "
                    "checks. It stopped early, with 1 test not run.");
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_test_options
  A run's options, its facts and prose.
  Tests the following:
  - the defaults: every test listed, the table on, stdout, no filter, no
    output
  - a filter is the line's; a missing table and stderr are said
  - where a run writes, by DTest's order: an ostream over the stream; an
    output by name over both, a file by its path or no report for
    D_TEST_SUITE_OUTPUT_NONE; the facts stream and output say the same
*/
static
void
d_tests_desc_of_test_options(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite_options options = { 0 };
    struct dj_tests_of_keep      keep = { 0 };
    char                         text[320] = { 0 };
    struct dj_ostream            os = { 0 };
    struct dj_ostream_fixed      fixed = { 0 };
    char                         room[8] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a run's options");
    d_test_suite_options_init(&options);
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "show",
                                    "tests"))      &&
                   (d_tests_of_flag(&keep,
                                    "table",
                                    1u))           &&
                   (d_tests_of_text(&keep,
                                    "filter",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "stream",
                                    "stdout"))     &&
                   (d_tests_of_text(&keep,
                                    "output",
                                    NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "the defaults",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It writes to stdout.");
    options.filter = "desc";
    options.table  = false;
    options.stream = stderr;
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a filter, no table, stderr",
                    text,
                    D_TESTS_OF_A "test run's options for the tests whose "
                    "path holds desc. It lists every test. It prints no "
                    "results table. It writes to stderr.");
#endif

    // an ostream wins over the stream; an output by name over both
    d_test_suite_options_init(&options);
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               room,
                               sizeof(room),
                               1);
    options.stream  = stderr;
    options.ostream = &os;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "stream",
                                    "ostream"))    &&
                   (d_tests_of_text(&keep,
                                    "output",
                                    NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an ostream",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It writes to an output stream of the caller's.");
#endif
    options.output = "report.txt";
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "stream",
                                    "file"))       &&
                   (d_tests_of_text(&keep,
                                    "output",
                                    "report.txt")) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a file by its path",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It writes to the file report.txt.");
#endif
    options.output = D_TEST_SUITE_OUTPUT_NONE;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "stream",
                                    "none"))       &&
                   (d_tests_of_text(&keep,
                                    "output",
                                    NULL)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "no report",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It writes no report.");
#else
    (void)text;
#endif
    (void)d_ostream_close(&os);

    return;
}

/*
d_tests_desc_of_test_color
  The options' color.
  Tests the following:
  - color is a key, as show is: auto, always or never, by
    D_TEST_SUITE_COLOR_*; never is not read as color, nor auto as none
  - a color past D_TEST_SUITE_COLOR_*'s is none
*/
static
void
d_tests_desc_of_test_color(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite_options options = { 0 };
    struct dj_tests_of_keep      keep = { 0 };

    (void)d_test_suite_test(_suite,
                            "a run's color");
    d_test_suite_options_init(&options);
    options.color = D_TEST_SUITE_COLOR_AUTO;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "color",
                                    "auto")) ));
    options.color = D_TEST_SUITE_COLOR_ALWAYS;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "color",
                                    "always")) ));
    options.color = D_TEST_SUITE_COLOR_NEVER;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "color",
                                    "never")) ));
    options.color = 7;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "color",
                                    NULL)) ));

    return;
}

/*
d_tests_desc_of_test_settings
  The run's settings, as facts and prose.
  Tests the following:
  - the run's settings as facts: timing, the time unit and repeat_until as
    DTest's own words, the stop, max_failures, repeat and update; a time
    unit or a repeat_until past DTest's constants, and a max_failures of
    0, no limit, are none
  - in prose at the sentence: timed; a stop after the first failing test,
    which wins over max_failures, or after that many; repeated, and until
    a failure; updating
*/
static
void
d_tests_desc_of_test_settings(
    struct dj_test_suite* _suite
)
{
    struct dj_test_suite_options options = { 0 };
    struct dj_tests_of_keep      keep = { 0 };
    char                         text[512] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a run's settings");
    d_test_suite_options_init(&options);
    options.show            = D_TEST_SUITE_SHOW_TESTS;
    options.table           = true;
    options.timing          = true;
    options.time_unit       = D_TEST_SUITE_TIME_MS;
    options.stop_on_failure = false;
    options.max_failures    = 3u;
    options.repeat          = 5u;
    options.repeat_until    = D_TEST_SUITE_REPEAT_UNTIL_FAILURE;
    options.update          = true;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_flag(&keep,
                                    "timing",
                                    1u))           &&
                   (d_tests_of_text(&keep,
                                    "time_unit",
                                    "ms"))         &&
                   (d_tests_of_flag(&keep,
                                    "stop_on_failure",
                                    0u))           &&
                   (d_tests_of_is(&keep,
                                  "max_failures",
                                  0u,
                                  3u))             &&
                   (d_tests_of_is(&keep,
                                  "repeat",
                                  0u,
                                  5u))             &&
                   (d_tests_of_text(&keep,
                                    "repeat_until",
                                    "failure"))    &&
                   (d_tests_of_flag(&keep,
                                    "update",
                                    1u)) ));
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "every setting",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It times each test. It stops after 3 failing tests. It "
                    "runs up to 5 times, and stops after a run with a "
                    "failure. It rewrites a failing check's expected text "
                    "in its file.");
#endif

    // the stop wins over max_failures; repeated to the end
    options.timing          = false;
    options.stop_on_failure = true;
    options.max_failures    = 1u;
    options.repeat          = 2u;
    options.repeat_until    = D_TEST_SUITE_REPEAT_ALL;
    options.update          = false;
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a stop and a repeat",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It stops after the first failing test. It runs 2 "
                    "times.");
#endif

    // one failure, one run
    options.stop_on_failure = false;
    options.repeat          = 1u;
#if D_TESTS_OF_FULL_BUILD
    (void)d_tests_of_say(D_DESC_OF(dj_test_suite_options),
                         &options,
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a stop after one failure",
                    text,
                    D_TESTS_OF_A "test run's options. It lists every test. "
                    "It stops after 1 failing test.");
#else
    (void)text;
#endif

    // the words for each, and none past them
    options.time_unit    = D_TEST_SUITE_TIME_AUTO;
    options.repeat_until = D_TEST_SUITE_REPEAT_ALL;
    options.max_failures = 0u;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "time_unit",
                                    "auto"))       &&
                   (d_tests_of_text(&keep,
                                    "repeat_until",
                                    "all"))        &&
                   (d_tests_of_text(&keep,
                                    "max_failures",
                                    NULL)) ));
    options.time_unit    = D_TEST_SUITE_TIME_NS;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0) &&
                   (d_tests_of_text(&keep,
                                    "time_unit",
                                    "ns")) ));
    options.time_unit    = 9;
    options.repeat_until = 7;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_suite_options),
                                     &options,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "time_unit",
                                    NULL))         &&
                   (d_tests_of_text(&keep,
                                    "repeat_until",
                                    NULL)) ));

    return;
}

/*
d_tests_desc_of_test_specs
  Module, block and test specs, their facts and prose.
  Tests the following:
  - a module's facts count its blocks and, across them, its tests; its
    contents are each block, keyed by its name, with the block's tests'
    names a level further down
  - where the sink allows one level, the blocks' facts are left out, and
    the describer does not say that the sink stopped
  - a module's, a block's and a test's prose; a test without its
    function is unbound
*/
static
void
d_tests_desc_of_test_specs(
    struct dj_test_suite* _suite
)
{
    struct dj_tests_of_keep    keep = { 0 };
    char                       text[256] = { 0 };

    (void)d_test_suite_test(_suite,
                            "a module's, a block's and a test's spec");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_test_module_spec),
                                     &dj_internal_tests_of_module,
                                     &keep) == 0)  &&
                   (d_tests_of_text(&keep,
                                    "name",
                                    "dtime"))      &&
                   (d_tests_of_is(&keep,
                                  "block_count",
                                  0u,
                                  1u))             &&
                   (d_tests_of_is(&keep,
                                  "test_count",
                                  0u,
                                  2u))             &&
                   (d_tests_of_is(&keep,
                                  "test_count",
                                  2u,
                                  2u)) ));
    const struct dj_desc_fact* fact = d_tests_of_find(&keep,
                                                      "test",
                                                      3u);
    D_TESTS_FACT(_suite,
                 ( (fact != NULL)                &&
                   (fact->value.text != NULL)    &&
                   (strcmp(fact->value.text,
                           "d_tests_one") == 0)  &&
                   (keep.enters == 3u) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts_within(D_DESC_OF(dj_test_module_spec),
                                            &dj_internal_tests_of_module,
                                            1u,
                                            &keep) == 0) &&
                   (keep.enters == 1u) ));
#if D_TESTS_OF_FULL_BUILD
    #if D_TESTS_OF_JSON
    {
        // the blocks and their tests, each an array
        char json[1024] = { 0 };

        (void)d_tests_of_json(D_DESC_OF(dj_test_module_spec),
                              &dj_internal_tests_of_module,
                              json,
                              sizeof(json));
        D_TEST_CHECK_MSG(_suite,
                         "a module, in JSON",
                         ( (strstr(json,
                                   "\"blocks\":[{\"type\":"
                                   "\"test block\"") != NULL) &&
                           (strstr(json,
                                   "\"tests\":[\"d_tests_one\",") != NULL) ),
                         json);
    }
    #endif  // D_TESTS_OF_JSON

    (void)d_tests_of_say(D_DESC_OF(dj_test_module_spec),
                         &dj_internal_tests_of_module,
                         D_DESC_RING_DETAILED,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a module",
                    text,
                    D_TESTS_OF_A "test module named dtime, with 1 block. Its "
                    "descriptor is \"dtime's suite\". Its blocks hold 2 "
                    "tests.");
    (void)d_tests_of_say(D_DESC_OF(dj_test_block_spec),
                         &dj_internal_tests_of_blocks[0],
                         D_DESC_RING_LINE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a block",
                    text,
                    D_TESTS_OF_A "test block named register, with 2 tests");
    (void)d_tests_of_say(D_DESC_OF(dj_test_case_spec),
                         &dj_internal_tests_of_cases[0],
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "a test",
                    text,
                    D_TESTS_OF_A "test named d_tests_one. Its descriptor is "
                    "\"#1: one holds\".");
    (void)d_tests_of_say(D_DESC_OF(dj_test_case_spec),
                         &dj_internal_tests_of_cases[1],
                         D_DESC_RING_SENTENCE,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    "an unbound test",
                    text,
                    D_TESTS_OF_AN "unbound test named d_tests_two");
#else
    (void)text;
#endif

    return;
}

/*
d_tests_desc_of_test_declare
  DTest's types declared to desc.
  Tests the following:
  - each type's name is an identifier, so it declares to desc
*/
static
void
d_tests_desc_of_test_declare(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "each type declares by its name");
    D_TEST_CHECK(_suite,
                 ( (d_desc_declare(D_DESC_OF(dj_test_summary)) == 0)        &&
                   (d_desc_declare(D_DESC_OF(dj_test_suite_options)) == 0)  &&
                   (d_desc_declare(D_DESC_OF(dj_test_module_spec)) == 0)    &&
                   (d_desc_declare(D_DESC_OF(dj_test_block_spec)) == 0)     &&
                   (d_desc_declare(D_DESC_OF(dj_test_case_spec)) == 0) ));

    return;
}

#endif  // D_INTERNAL_DESC_OF_TEST

/*
d_tests_desc_of_test
  The suite's sixth section: the block of desc/of/test_desc.h, in the
module d_tests_desc opened.
*/
void
d_tests_desc_of_test(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_of_test");

    d_tests_desc_of_test_layout(_suite);
#if D_INTERNAL_DESC_OF_TEST
    d_tests_desc_of_test_summary(_suite);
    d_tests_desc_of_test_summary_stop(_suite);
    d_tests_desc_of_test_options(_suite);
    d_tests_desc_of_test_color(_suite);
    d_tests_desc_of_test_settings(_suite);
    d_tests_desc_of_test_specs(_suite);
    d_tests_desc_of_test_declare(_suite);
#endif

    return;
}
