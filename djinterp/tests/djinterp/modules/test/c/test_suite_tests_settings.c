/*******************************************************************************
* djinterp [test]                                    test_suite_tests_settings.c
*
* test_suite.h's suite, section 7: the run's settings. Colour, timing and its
* unit, stopping early, repeating, and the update mode, each through an inner
* suite reporting to a scratch file, or a runner given a command line; and
* the knobs the options start from.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_settings.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // FILE, fclose, fopen(_s), fputs, remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen


// D_TESTS_TEST_SUITE_SET_DIR
//   constant: where the update and repeat cases write their files: the leaf's
// output directory when the build gives one, else the working directory.
#ifdef D_TEST_OUTPUT_DIR
    #define D_TESTS_TEST_SUITE_SET_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_SET_DIR "."
#endif  // D_TEST_OUTPUT_DIR

/**
 * @brief A quiet inner suite with options of the caller's.
 *
 * @param[in]  _options  the options; their stream is replaced.
 * @param[out] _stream   receives the scratch file the suite reports to.
 * @return the suite, or `NULL`.
 */
static struct dj_test_suite*
d_internal_tests_test_suite_set_suite(
    struct dj_test_suite_options* _options,
    FILE**                        _stream
)
{
    struct dj_test_suite* const suite = d_tests_test_suite_quiet(_options->show,
                                                                 _stream);

    // no suite, or no file
    if (!suite)
    {
        return NULL;
    }

    _options->stream = *_stream;
    d_test_suite_set_options(suite,
                             _options);

    return suite;
}

/**
 * @brief A path in the leaf's output directory.
 *
 * @param[out] _path  receives the path.
 * @param[in]  _size  the size of _path.
 * @param[in]  _name  the file's name.
 * @return `true` if it fit.
 */
static bool
d_internal_tests_test_suite_set_path(
    char*       _path,
    size_t      _size,
    const char* _name
)
{
    const int written = snprintf(_path,
                                 _size,
                                 "%s/%s",
                                 D_TESTS_TEST_SUITE_SET_DIR,
                                 _name);

    return ( (written > 0) &&
             ((size_t)written < _size) );
}

/**
 * @brief Writes a file whole.
 *
 * @param[in] _path  the file.
 * @param[in] _text  its text.
 * @return `true` if written.
 */
static bool
d_internal_tests_test_suite_set_write(
    const char* _path,
    const char* _text
)
{
    FILE* file = NULL;

    // Microsoft's runtime is given fopen_s, as it deprecates fopen
#if D_ENV_COMPILER_MSVC_FAMILY
    if (fopen_s(&file,
                _path,
                "wb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(_path,
                 "wb");
#endif  // D_ENV_COMPILER_MSVC_FAMILY

    // a file that cannot be opened
    if (!file)
    {
        return false;
    }

    const bool wrote = (fputs(_text,
                              file) >= 0);

    return ( (fclose(file) == 0) &&
             (wrote) );
}

// the inner spec tests the stop and repeat cases run
static bool d_internal_tests_test_suite_set_passes(void) { return true; }
static bool d_internal_tests_test_suite_set_fails(void)  { return false; }

// an inner spec test whose check fails, as a test makes it: the break case's
static bool
d_internal_tests_test_suite_set_checks(void)
{
    D_TEST_EXPECT(1 + 1 == 3);

    return true;
}

static const struct dj_test_case_spec dj_internal_tests_test_suite_set_brk[] =
{
    D_TEST_CASE(d_internal_tests_test_suite_set_checks,
                "a check that fails")
};

// dj_internal_tests_test_suite_set_pfp
//   constant: pass, fail, pass.
static const struct dj_test_case_spec dj_internal_tests_test_suite_set_pfp[] =
{
    { "first",  "passes", d_internal_tests_test_suite_set_passes },
    { "second", "fails",  d_internal_tests_test_suite_set_fails },
    { "third",  "passes", d_internal_tests_test_suite_set_passes }
};

// dj_internal_tests_test_suite_set_ffff
//   constant: fail four times, then pass.
static const struct dj_test_case_spec dj_internal_tests_test_suite_set_ffff[] =
{
    { "one",   "fails",  d_internal_tests_test_suite_set_fails },
    { "two",   "fails",  d_internal_tests_test_suite_set_fails },
    { "three", "fails",  d_internal_tests_test_suite_set_fails },
    { "four",  "fails",  d_internal_tests_test_suite_set_fails },
    { "five",  "passes", d_internal_tests_test_suite_set_passes }
};

/**
 * @brief Runs a block of rows as a module in a quiet inner suite.
 *
 * @param[in]  _rows     the rows.
 * @param[in]  _count    how many.
 * @param[in]  _options  the options.
 * @param[out] _summary  the counts.
 * @param[out] _code     the exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_test_suite_set_run(
    const struct dj_test_case_spec* _rows,
    size_t                          _count,
    struct dj_test_suite_options*   _options,
    struct dj_test_summary*         _summary,
    int*                            _code
)
{
    struct dj_test_block_spec  block  = {0};
    struct dj_test_module_spec module = {0};
    FILE*                      stream = NULL;

    block.name        = "set_block";
    block.descriptor  = "the inner block";
    block.tests       = _rows;
    block.count       = _count;
    module.name       = "set";
    module.descriptor = "the inner module";
    module.blocks     = &block;
    module.count      = 1;

    struct dj_test_suite* const suite =
        d_internal_tests_test_suite_set_suite(_options,
                                              &stream);

    // no suite
    if (!suite)
    {
        return NULL;
    }

    (void)d_test_suite_add_module(suite,
                                  &module);

    return d_tests_test_suite_report(suite,
                                     stream,
                                     _code,
                                     _summary);
}

/*
d_tests_test_suite_settings_knobs
  The options start from the knobs.
  Tests the following:
  - each option is its knob, which a build that sets none leaves at: every
    test listed, the table, colour on a terminal, untimed in the automatic
    unit, no stop, one run of all, and no update
  - the constants agree with the C++ face's unit order
*/
bool
d_tests_test_suite_settings_knobs(void)
{
    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);

    D_TEST_EXPECT(options.show == D_INTERNAL_TEST_SUITE_SHOW);
    D_TEST_EXPECT(options.table == (D_INTERNAL_TEST_SUITE_TABLE != 0));
    D_TEST_EXPECT(options.color == D_INTERNAL_TEST_SUITE_COLOR);
    D_TEST_EXPECT(options.timing == (D_INTERNAL_TEST_SUITE_TIMING != 0));
    D_TEST_EXPECT(options.time_unit == D_INTERNAL_TEST_SUITE_TIME_UNIT);
    D_TEST_EXPECT(options.stop_on_failure ==
                  (D_INTERNAL_TEST_SUITE_STOP_ON_FAILURE != 0));
    D_TEST_EXPECT(options.max_failures ==
                  (size_t)D_INTERNAL_TEST_SUITE_MAX_FAILURES);
    D_TEST_EXPECT(options.repeat == (size_t)D_INTERNAL_TEST_SUITE_REPEAT);
    D_TEST_EXPECT(options.repeat_until == D_INTERNAL_TEST_SUITE_REPEAT_UNTIL);
    D_TEST_EXPECT(options.update == (D_INTERNAL_TEST_SUITE_UPDATE != 0));

    // a build with no knob set
#if ( (D_CFG_TEST_SHOW == 1) && (D_CFG_TEST_COLOR == 0) && \
      (D_CFG_TEST_REPEAT == 1) && (D_CFG_TEST_TIMING == 0) )
    D_TEST_EXPECT(options.show == D_TEST_SUITE_SHOW_TESTS);
    D_TEST_EXPECT(options.color == D_TEST_SUITE_COLOR_AUTO);
    D_TEST_EXPECT(options.repeat == 1);
    D_TEST_EXPECT(!options.timing);
#endif

    D_TEST_EXPECT( (D_TEST_SUITE_TIME_NS == 0)  &&
                   (D_TEST_SUITE_TIME_US == 1)  &&
                   (D_TEST_SUITE_TIME_MS == 2)  &&
                   (D_TEST_SUITE_TIME_S == 3)   &&
                   (D_TEST_SUITE_TIME_AUTO == 4) );
    D_TEST_EXPECT(d_test_suite_console() ==
                  ((D_INTERNAL_TEST_SUITE_OUTPUT_STREAM == 1) ? stderr
                                                              : stdout));

    return true;
}

/*
d_tests_test_suite_settings_parse
  The settings on a command line.
  Tests the following:
  - each flag sets its option, a later one over an earlier
  - a bad value is refused, as an unknown argument is: --color=blue,
    --time-unit=h, --max-failures=x, --repeat=0, --repeat=1000001,
    --repeat-until=some, --max-failures= with nothing
*/
bool
d_tests_test_suite_settings_parse(void)
{
    static const char* const bad[] =
    {
        "--color=blue",    "--time-unit=h",     "--max-failures=x",
        "--repeat=0",      "--repeat=1000001",  "--repeat-until=some",
        "--max-failures=", "--color"
    };

    struct dj_test_suite_options options = {0};
    FILE* const                  quiet   = d_tests_test_suite_scratch();
    char*                        argv[9] = { "tests",
                                             "--color=never",
                                             "--timing",
                                             "--time-unit=ms",
                                             "--stop-on-failure",
                                             "--max-failures=3",
                                             "--repeat=7",
                                             "--repeat-until=failure",
                                             "--update" };

    D_TEST_REQUIRE(quiet != NULL);

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             9,
                                             argv) == 0);
    D_TEST_EXPECT(options.color == D_TEST_SUITE_COLOR_NEVER);
    D_TEST_EXPECT(options.timing);
    D_TEST_EXPECT(options.time_unit == D_TEST_SUITE_TIME_MS);
    D_TEST_EXPECT(options.stop_on_failure);
    D_TEST_EXPECT(options.max_failures == 3);
    D_TEST_EXPECT(options.repeat == 7);
    D_TEST_EXPECT(options.repeat_until == D_TEST_SUITE_REPEAT_UNTIL_FAILURE);
    D_TEST_EXPECT(options.update);

    // each bad value, refused; the usage goes to the quiet stream
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        char* one[2] = { "tests", (char*)bad[i] };

        d_test_suite_options_init(&options);
        options.stream = quiet;
        D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                                 2,
                                                 one) == -1);
    }

    fclose(quiet);

    return true;
}

/*
d_tests_test_suite_settings_color
  Colour in the report.
  Tests the following:
  - always wraps the verdicts, the table's results and the result in their
    escapes; never and automatic to a file, none at all
  - d_test_suite_color_on: always and never need no asking; automatic to a
    file that is no terminal is no colour; an unknown value is none
*/
bool
d_tests_test_suite_settings_color(void)
{
    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    int                          code    = 0;
    FILE* const                  file    = d_tests_test_suite_scratch();

    D_TEST_REQUIRE(file != NULL);

    d_test_suite_options_init(&options);
    options.color = D_TEST_SUITE_COLOR_ALWAYS;

    char* report = d_internal_tests_test_suite_set_run(
                       dj_internal_tests_test_suite_set_pfp,
                       3,
                       &options,
                       &summary,
                       &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[" D_TEST_SUITE_SGR_PASS "PASS"
                                              D_TEST_SUITE_SGR_RESET "] first"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[" D_TEST_SUITE_SGR_FAIL "FAIL"
                                              D_TEST_SUITE_SGR_RESET "] second"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "| " D_TEST_SUITE_SGR_FAIL "FAIL"
                                              D_TEST_SUITE_SGR_RESET "   | 2 "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "result:  " D_TEST_SUITE_SGR_FAIL
                                              "FAILED" D_TEST_SUITE_SGR_RESET));
    free(report);

    // never, and automatic to a file
    for (int color = D_TEST_SUITE_COLOR_AUTO;
         color <= D_TEST_SUITE_COLOR_NEVER;
         color += 2)
    {
        d_test_suite_options_init(&options);
        options.color = color;
        report        = d_internal_tests_test_suite_set_run(
                            dj_internal_tests_test_suite_set_pfp,
                            3,
                            &options,
                            &summary,
                            &code);
        D_TEST_REQUIRE(report != NULL);
        D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                                   "\033["));
        D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                                  "[FAIL] second"));
        free(report);
    }

    D_TEST_EXPECT(d_test_suite_color_on(D_TEST_SUITE_COLOR_ALWAYS,
                                        NULL,
                                        NULL));
    D_TEST_EXPECT(!d_test_suite_color_on(D_TEST_SUITE_COLOR_NEVER,
                                         stdout,
                                         NULL));
    D_TEST_EXPECT(!d_test_suite_color_on(D_TEST_SUITE_COLOR_AUTO,
                                         file,
                                         NULL));
    D_TEST_EXPECT(!d_test_suite_color_on(7,
                                         file,
                                         NULL));

    fclose(file);

    return true;
}

/*
d_tests_test_suite_settings_timing
  Timing.
  Tests the following:
  - a timed report gives each test, block and module a time, the table a
    TIME column after its four, and the summary a time line
  - an untimed report gives none of them, and its summary no time
  - d_test_suite_format_time: nanoseconds whole, the larger units to three
    decimals, the automatic unit the largest the time is one of, a fixed one
    whatever the time; a length when there is no room
*/
bool
d_tests_test_suite_settings_timing(void)
{
    struct dj_test_suite_options options  = {0};
    struct dj_test_summary       summary  = {0};
    int                          code     = 0;
    char                         text[32] = {0};

    d_test_suite_options_init(&options);
    options.timing    = true;
    options.time_unit = D_TEST_SUITE_TIME_NS;

    char* report = d_internal_tests_test_suite_set_run(
                       dj_internal_tests_test_suite_set_pfp,
                       3,
                       &options,
                       &summary,
                       &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[PASS] first ("));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              " ns)\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  block set_block ("));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "| DESCRIPTION | TIME"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "  time:    "));
    D_TEST_EXPECT(summary.elapsed_ns >= 0.0);
    free(report);

    d_test_suite_options_init(&options);
    options.timing = false;
    report         = d_internal_tests_test_suite_set_run(
                         dj_internal_tests_test_suite_set_pfp,
                         3,
                         &options,
                         &summary,
                         &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "  time:"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "TIME"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[PASS] first\n"));
    D_TEST_EXPECT(summary.elapsed_ns == 0.0);
    free(report);

    (void)d_test_suite_format_time(0.0, D_TEST_SUITE_TIME_AUTO,
                                   text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "0 ns") == 0);
    (void)d_test_suite_format_time(1500.0, D_TEST_SUITE_TIME_AUTO,
                                   text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "1.500 us") == 0);
    (void)d_test_suite_format_time(2.5e6, D_TEST_SUITE_TIME_AUTO,
                                   text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "2.500 ms") == 0);
    (void)d_test_suite_format_time(3e9, 99,
                                   text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "3.000 s") == 0);
    (void)d_test_suite_format_time(1500.0, D_TEST_SUITE_TIME_MS,
                                   text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "0.002 ms") == 0);
    (void)d_test_suite_format_time(-5.0, D_TEST_SUITE_TIME_NS,
                                   text, sizeof(text));
    D_TEST_EXPECT(strcmp(text, "0 ns") == 0);
    D_TEST_EXPECT(d_test_suite_format_time(2.5e6, D_TEST_SUITE_TIME_AUTO,
                                           NULL, 0) == strlen("2.500 ms"));

    return true;
}

/*
d_tests_test_suite_settings_stop
  Stopping early.
  Tests the following:
  - stop_on_failure ends a spec run at its first failing test: the tests
    after it are reported NOT RUN and not called, the totals add up, and
    the result says it stopped early
  - max_failures ends it once that many have failed
  - --failures leaves the tests not run out of the tree
  - d_test_suite_stop ends an imperative suite: a test opened afterwards is
    not run, and its checks are not counted; the run fails though nothing
    did
*/
bool
d_tests_test_suite_settings_stop(void)
{
    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    int                          code    = 0;
    FILE*                        stream  = NULL;

    d_test_suite_options_init(&options);
    options.stop_on_failure = true;

    char* report = d_internal_tests_test_suite_set_run(
                       dj_internal_tests_test_suite_set_pfp,
                       3,
                       &options,
                       &summary,
                       &code);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT( (summary.tests == 3)         &&
                   (summary.tests_failed == 1)  &&
                   (summary.tests_not_run == 1) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[NOT RUN] third\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "| NOT RUN | 3 "));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "(1 passed, 1 failed, 0 skipped, 1 not run)"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "FAILED (stopped early)"));
    free(report);

    d_test_suite_options_init(&options);
    options.max_failures = 2;
    options.show         = D_TEST_SUITE_SHOW_FAILURES;
    report               = d_internal_tests_test_suite_set_run(
                               dj_internal_tests_test_suite_set_ffff,
                               5,
                               &options,
                               &summary,
                               &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.tests_failed == 2) &&
                   (summary.tests_not_run == 3) );
    D_TEST_EXPECT(!d_tests_test_suite_contains(report,
                                               "[NOT RUN] three"));
    free(report);

    // an imperative suite, stopped by hand
    d_test_suite_options_init(&options);

    struct dj_test_suite* const suite =
        d_internal_tests_test_suite_set_suite(&options,
                                              &stream);

    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE( (d_test_suite_module(suite,
                                         "stopmod"))   &&
                    (d_test_suite_block(suite,
                                        "stopblock"))  &&
                    (d_test_suite_test(suite,
                                       "ran")) );
    D_TEST_CHECK(suite,
                 1 == 1);
    D_TEST_EXPECT(!d_test_suite_stopped(suite));
    d_test_suite_stop(suite);
    D_TEST_EXPECT(d_test_suite_stopped(suite));
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "reached"));
    D_TEST_CHECK(suite,
                 1 == 2);

    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.tests == 2)          &&
                   (summary.tests_not_run == 1)  &&
                   (summary.checks == 1)         &&
                   (summary.checks_failed == 0) );
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[NOT RUN] reached"));
    free(report);

    return true;
}

/*
d_tests_test_suite_settings_repeat
  Repeating, through a runner's command line.
  Tests the following:
  - --repeat=3 runs every test three times, each run under its heading and
    with its summary, then the runs' totals; all passed, it passes
  - --repeat-until=failure ends at the first failing run, which fails the
    runs
*/
bool
d_tests_test_suite_settings_repeat(void)
{
    static const struct dj_test_block_spec pass_block =
    {
        "set_block",
        "passes",
        dj_internal_tests_test_suite_set_pfp,
        1
    };
    static const struct dj_test_block_spec fail_block =
    {
        "set_block",
        "fails",
        dj_internal_tests_test_suite_set_pfp,
        2
    };
    static const struct dj_test_module_spec pass_module =
    {
        "repeat_pass", "passes", &pass_block, 1
    };
    static const struct dj_test_module_spec fail_module =
    {
        "repeat_fail", "fails", &fail_block, 1
    };
    const struct dj_test_module_spec* const passing[1] = { &pass_module };
    const struct dj_test_module_spec* const failing[1] = { &fail_module };

    char path[512]   = {0};
    char output[600] = {0};

    D_TEST_REQUIRE(d_internal_tests_test_suite_set_path(path,
                                                        sizeof(path),
                                                        "dtest_repeat.txt"));
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);

    char* argv[4] = { "tests", "--repeat=3", output, "--color=never" };

    D_TEST_EXPECT(d_test_run_modules(4,
                                     argv,
                                     "repeated",
                                     passing,
                                     1) == D_TEST_SUITE_EXIT_PASSED);

    char* text = d_tests_test_suite_read_file(path);

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "-- run 1 of 3 --"));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "-- run 3 of 3 --"));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "runs:    3 (3 passed, 0 failed)"));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "tests:   3 (0 failed"));
    free(text);

    char* until[5] = { "tests", "--repeat=5", "--repeat-until=failure",
                       output, "--color=never" };

    D_TEST_EXPECT(d_test_run_modules(5,
                                     until,
                                     "until",
                                     failing,
                                     1) == D_TEST_SUITE_EXIT_FAILED);
    text = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "runs:    1 (0 passed, 1 failed)"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(text,
                                               "-- run 2 of 5 --"));
    free(text);
    (void)remove(path);

    return true;
}

/*
d_tests_test_suite_settings_update
  The update mode.
  Tests the following:
  - a text check against a file that differs rewrites it with what the test
    produced, fails, notes "updated" and the path, and is counted updated;
    the report closes saying what to do next
  - a missing expected file is written
  - with the mode off the file is left alone
  - d_test_suite_updating follows the options; d_test_suite_check_updated
    counts as a text check does
*/
bool
d_tests_test_suite_settings_update(void)
{
    struct dj_test_suite_options options  = {0};
    struct dj_test_summary       summary  = {0};
    int                          code     = 0;
    FILE*                        stream   = NULL;
    char                         path[512] = {0};

    D_TEST_REQUIRE(d_internal_tests_test_suite_set_path(path,
                                                        sizeof(path),
                                                        "dtest_update.txt"));
    D_TEST_REQUIRE(d_internal_tests_test_suite_set_write(path,
                                                         "old\n"));

    // the mode off: the file stays
    d_test_suite_options_init(&options);

    struct dj_test_suite* suite =
        d_internal_tests_test_suite_set_suite(&options,
                                              &stream);

    D_TEST_REQUIRE(suite != NULL);
    D_TEST_EXPECT(!d_test_suite_updating(suite));
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "off"));
    D_TEST_EXPECT(!d_test_suite_check_text(suite,
                                           "text",
                                           d_test_text_cstr("new\n"),
                                           d_test_text_file(path)));

    char* report = d_tests_test_suite_report(suite,
                                             stream,
                                             &code,
                                             &summary);
    char* text   = d_tests_test_suite_read_file(path);

    D_TEST_EXPECT(summary.checks_updated == 0);
    D_TEST_EXPECT( (text) &&
                   (strcmp(text,
                           "old\n") == 0) );
    free(report);
    free(text);

    // the mode on: rewritten, failed and counted
    d_test_suite_options_init(&options);
    options.update = true;
    suite          = d_internal_tests_test_suite_set_suite(&options,
                                                           &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_EXPECT(d_test_suite_updating(suite));
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "on"));
    D_TEST_EXPECT(!d_test_suite_check_text(suite,
                                           "text",
                                           d_test_text_cstr("new\n"),
                                           d_test_text_file(path)));
    D_TEST_EXPECT(!d_test_suite_check_updated(suite,
                                              "by hand",
                                              "elsewhere.txt"));

    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       &summary);
    text   = d_tests_test_suite_read_file(path);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (text) &&
                   (strcmp(text,
                           "new\n") == 0) );
    D_TEST_EXPECT( (summary.checks_updated == 2) &&
                   (summary.checks_failed == 2) );
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "text - updated "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "(2 failed, 2 updated)"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      report,
                      "2 expected texts updated: review them (git diff), "
                      "then run again"));
    free(report);
    free(text);

    // a missing expected file is written
    (void)remove(path);
    suite = d_internal_tests_test_suite_set_suite(&options,
                                                  &stream);
    D_TEST_REQUIRE(suite != NULL);
    D_TEST_REQUIRE(d_test_suite_test(suite,
                                     "missing"));
    D_TEST_EXPECT(!d_test_suite_check_text(suite,
                                           "text",
                                           d_test_text_cstr("made\n"),
                                           d_test_text_file(path)));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       &summary);
    text   = d_tests_test_suite_read_file(path);
    D_TEST_EXPECT( (text) &&
                   (strcmp(text,
                           "made\n") == 0) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "1 expected text updated: "
                                              "review it"));
    free(report);
    free(text);
    (void)remove(path);

    return true;
}

// the sink the sinkless case installs: it counts what reaches it
static size_t dj_internal_tests_test_suite_set_failed = 0;

static void
d_internal_tests_test_suite_set_check(
    void*       _context,
    bool        _result,
    const char* _text,
    const char* _message,
    const char* _file,
    int         _line
)
{
    (void)_context;
    (void)_text;
    (void)_message;
    (void)_file;
    (void)_line;

    // a failure is counted
    if (!_result)
    {
        dj_internal_tests_test_suite_set_failed++;
    }

    return;
}

/*
d_tests_test_suite_settings_sinkless
  The update mode and the stop for a runner that is not a C suite.
  Tests the following:
  - with a sink installed and no suite, d_test_suite_updating is the
    default d_test_suite_set_update_default sets, and an updated check goes
    to the sink as a failure and adds to d_test_suite_updated_count
  - d_test_suite_stop with no suite is kept for d_test_suite_take_stop,
    taken once
*/
bool
d_tests_test_suite_settings_sinkless(void)
{
    const struct dj_test_check_sink sink   = {
        d_internal_tests_test_suite_set_check, NULL, NULL, NULL };
    const size_t                    before = d_test_suite_updated_count();

    dj_internal_tests_test_suite_set_failed = 0;

    const struct dj_test_check_sink* const outer =
        d_test_suite_set_check_sink(&sink);

    const bool was = d_test_suite_set_update_default(true);

    const bool updating = d_test_suite_updating(NULL);
    const bool counted  = d_test_suite_check_updated(NULL,
                                                     "sinkless",
                                                     "x.txt");

    const bool back  = d_test_suite_set_update_default(was);
    const bool reset = d_test_suite_updating(NULL);

    d_test_suite_stop(NULL);

    const bool taken = d_test_suite_take_stop();
    const bool again = d_test_suite_take_stop();

    (void)d_test_suite_set_check_sink(outer);

    D_TEST_EXPECT(updating);
    D_TEST_EXPECT(!counted);
    D_TEST_EXPECT(back);
    D_TEST_EXPECT(reset == was);
    D_TEST_EXPECT(dj_internal_tests_test_suite_set_failed == 1);
    D_TEST_EXPECT(d_test_suite_updated_count() == before + 1);
    D_TEST_EXPECT(taken);
    D_TEST_EXPECT(!again);

    return true;
}

/*
d_tests_test_suite_settings_break
  Stopping in a debugger at a failing check.
  Tests the following:
  - the option starts from D_CFG_TEST_BREAK, never in a build that sets none
  - --break is attached, --break=WHEN each word, a later flag over an
    earlier; --break= and an unknown word are refused
  - d_test_suite_set_break_default gives back the setting it replaced and
    takes a value no setting has as never
  - attached with no debugger attached: a failing check goes on, and the
    run reports it as it would with never
*/
bool
d_tests_test_suite_settings_break(void)
{
    static const char* const bad[] = { "--break=", "--break=sometimes" };

    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    int                          code    = 0;
    FILE* const                  quiet   = d_tests_test_suite_scratch();
    char*                        argv[4] = { "tests",
                                             "--break=always",
                                             "--break=never",
                                             "--break" };

    D_TEST_REQUIRE(quiet != NULL);

    d_test_suite_options_init(&options);
    D_TEST_EXPECT(options.break_on == D_INTERNAL_TEST_SUITE_BREAK);
#if (D_CFG_TEST_BREAK == 0)
    D_TEST_EXPECT(options.break_on == D_TEST_SUITE_BREAK_NEVER);
#endif

    // each word, then the bare flag last
    for (int n = 2; n <= 4; n++)
    {
        static const int expected[5] =
        {
            0, 0, D_TEST_SUITE_BREAK_ALWAYS, D_TEST_SUITE_BREAK_NEVER,
            D_TEST_SUITE_BREAK_ATTACHED
        };

        d_test_suite_options_init(&options);
        D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                                 n,
                                                 argv) == 0);
        D_TEST_EXPECT(options.break_on == expected[n]);
    }

    // each bad value, refused; the usage goes to the quiet stream
    for (size_t i = 0; i < sizeof(bad) / sizeof(bad[0]); i++)
    {
        char* one[2] = { "tests", (char*)bad[i] };

        d_test_suite_options_init(&options);
        options.stream = quiet;
        D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                                 2,
                                                 one) == -1);
    }

    fclose(quiet);

    // the default for checks made with no suite, given back
    const int was   = d_test_suite_set_break_default(42);
    const int odd   = d_test_suite_set_break_default(
                          D_TEST_SUITE_BREAK_ATTACHED);
    const int round = d_test_suite_set_break_default(was);

    D_TEST_EXPECT(was == D_INTERNAL_TEST_SUITE_BREAK);
    D_TEST_EXPECT(odd == D_TEST_SUITE_BREAK_NEVER);
    D_TEST_EXPECT(round == D_TEST_SUITE_BREAK_ATTACHED);

    // attached, and none is: the failing check goes on
    if (!d_test_suite_debugger_attached())
    {
        d_test_suite_options_init(&options);
        options.break_on = D_TEST_SUITE_BREAK_ATTACHED;

        char* const report = d_internal_tests_test_suite_set_run(
                                 dj_internal_tests_test_suite_set_brk,
                                 1,
                                 &options,
                                 &summary,
                                 &code);

        D_TEST_REQUIRE(report != NULL);
        D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
        D_TEST_EXPECT(summary.tests_failed == 1);
        D_TEST_EXPECT(summary.checks_failed == 1);
        D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                                  "1 + 1 == 3"));
        free(report);
    }

    return true;
}
