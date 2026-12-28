/*******************************************************************************
* djinterp [test]                                       test_suite_tests_flaky.c
*
* test_suite.h's suite, section 21, and test_marks.h: a failing test run
* again, flaky when it then passes, and a quarantine whose failures do not
* fail the run. Each attempt's hooks and its checks, the verdicts and the
* summary, the streams and reports, and the state file that keeps
* flakiness.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_flaky.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // FILE, fopen, fopen_s, fputs, fclose, remove,
                     // snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_flaky_runs
//   variable: each inner test's runs, and its hooks', since the run began.
static unsigned dj_internal_tests_flaky_runs[6] = {0u};

// fails on its first run, passes after
static bool
d_internal_tests_flaky_second(void)
{
    dj_internal_tests_flaky_runs[0]++;
    D_TEST_EXPECT(dj_internal_tests_flaky_runs[0] >= 2u);

    return true;
}

// fails each time
static bool
d_internal_tests_flaky_always(void)
{
    dj_internal_tests_flaky_runs[1]++;
    D_TEST_EXPECT(dj_internal_tests_flaky_runs[1] == 0u);

    return true;
}

// expected to fail: never run again
static bool
d_internal_tests_flaky_expected(void)
{
    dj_internal_tests_flaky_runs[2]++;
    D_TEST_XFAIL("issue 7");
    D_TEST_EXPECT(false);

    return true;
}

// passes
static bool
d_internal_tests_flaky_steady(void)
{
    dj_internal_tests_flaky_runs[3]++;
    D_TEST_EXPECT(true);

    return true;
}

// the block's hooks: each attempt has its own
static bool
d_internal_tests_flaky_before(void)
{
    dj_internal_tests_flaky_runs[4]++;

    return true;
}

static bool
d_internal_tests_flaky_after(void)
{
    dj_internal_tests_flaky_runs[5]++;

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_flaky_rows[] =
{
    D_TEST_CASE(d_internal_tests_flaky_second, "fails once, then passes"),
    D_TEST_CASE(d_internal_tests_flaky_always, "fails each time"),
    D_TEST_CASE(d_internal_tests_flaky_expected, "expected to fail"),
    D_TEST_CASE_TAGS(d_internal_tests_flaky_steady, "passes", "known")
};

static const struct dj_test_block_spec
dj_internal_tests_flaky_blocks[] =
{
    { "tries", "tests run again", dj_internal_tests_flaky_rows, 4u,
      NULL, NULL, d_internal_tests_flaky_before, d_internal_tests_flaky_after,
      NULL }
};

static const struct dj_test_module_spec
dj_internal_tests_flaky_module =
{
    "flaky", "the inner module", dj_internal_tests_flaky_blocks, 1u,
    NULL, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_flaky_modules[] = { &dj_internal_tests_flaky_module };

/**
 * @brief Writes a file whole.
 *
 * @param[in] _path  the file.
 * @param[in] _text  what it holds.
 * @return `true` when written.
 */
static bool
d_internal_tests_flaky_write(
    const char* _path,
    const char* _text
)
{
    FILE* file = NULL;

#if defined(_MSC_VER)
    // fopen_s answers with the reason; fopen is deprecated there (C4996)
    if (fopen_s(&file,
                _path,
                "wb") != 0)
    {
        file = NULL;
    }
#else
    file = fopen(_path,
                 "wb");
#endif  // _MSC_VER

    if (!file)
    {
        return false;
    }

    (void)fputs(_text,
                file);

    return (fclose(file) == 0);
}

/**
 * @brief A scratch file's path in the test output directory.
 *
 * @param[out] _out   receives the path.
 * @param[in]  _size  its size.
 * @param[in]  _name  the file's name.
 */
static void
d_internal_tests_flaky_path(
    char*       _out,
    size_t      _size,
    const char* _name
)
{
    (void)snprintf(_out,
                   _size,
                   "%s/%s",
#if defined(D_TEST_OUTPUT_DIR)
                   D_TEST_OUTPUT_DIR,
#else
                   ".",
#endif  // D_TEST_OUTPUT_DIR
                   _name);

    return;
}

/**
 * @brief Runs the inner module with flags, the report to a scratch file,
 *        and gives back what it wrote.
 *
 * @param[in]  _flags  the flags; `NULL` last.
 * @param[out] _code   receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_flaky_run(
    const char* const* _flags,
    int*               _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[14]    = {NULL};
    int   argc        = 0;

    d_internal_tests_flaky_path(path,
                                sizeof(path),
                                "dtest_flaky.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--no-table";

    for (size_t i = 0; ( (_flags[i]) && (argc < 13) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    memset(dj_internal_tests_flaky_runs,
           0,
           sizeof(dj_internal_tests_flaky_runs));
    *_code = d_test_run_modules(argc,
                                argv,
                                "flaky",
                                dj_internal_tests_flaky_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_flaky_retries
  A failing test run again.
  Tests the following:
  - without retries a test runs once, and its failure fails the run
  - with --retries=2, a test that fails once and then passes is FLAKY: it
    passes the run, its note naming its first failure, the summary counting
    it apart
  - each attempt has its own before_each and after_each
  - a test that fails each time runs three times, and fails; one expected
    to fail runs once
  - --flaky=fail fails the flaky test with a check of its own, its message
    the first failure
*/
bool
d_tests_test_suite_flaky_retries(void)
{
    static const char* const once[]   = { "--filter=flaky/tries/*second",
                                          NULL };
    static const char* const again[]  = { "--filter=flaky/tries/*second",
                                          "--retries=2", NULL };
    static const char* const all[]    = { "--retries=2", NULL };
    static const char* const strict[] = { "--filter=flaky/tries/*second",
                                          "--retries=2", "--flaky=fail",
                                          NULL };
    int                      code     = 0;
    char*                    report   = NULL;

    report = d_internal_tests_flaky_run(once,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_flaky_runs[0] == 1u);
    free(report);

    report = d_internal_tests_flaky_run(again,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(dj_internal_tests_flaky_runs[0] == 2u);
    D_TEST_EXPECT( (dj_internal_tests_flaky_runs[4] == 2u) &&
                   (dj_internal_tests_flaky_runs[5] == 2u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FLAKY] d_internal_tests_"
                                              "flaky_second"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "flaky: the test failed, then "
                                              "passed on attempt 2 of 3; its "
                                              "first failure: "
                                              "dj_internal_tests_flaky_runs"
                                              "[0] >= 2u at "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "1 flaky, 0 quarantined"));
    free(report);

    report = d_internal_tests_flaky_run(all,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT( (dj_internal_tests_flaky_runs[0] == 2u)  &&
                   (dj_internal_tests_flaky_runs[1] == 3u)  &&
                   (dj_internal_tests_flaky_runs[2] == 1u)  &&
                   (dj_internal_tests_flaky_runs[3] == 1u) );
    D_TEST_EXPECT( (dj_internal_tests_flaky_runs[4] == 7u) &&
                   (dj_internal_tests_flaky_runs[5] == 7u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_flaky_"
                                              "always"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[XFAIL] d_internal_tests_"
                                              "flaky_expected"));
    free(report);

    report = d_internal_tests_flaky_run(strict,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "FAIL the test failed, then "
                                              "passed on attempt 2 of 3 - "
                                              "dj_internal_tests_flaky_runs"
                                              "[0] >= 2u at "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "1 flaky, 0 quarantined"));
    free(report);

    return true;
}

/*
d_tests_test_suite_flaky_quarantine
  A quarantine.
  Tests the following:
  - a failure in quarantine is QUARANTINED: skipped, "quarantined:" and its
    first failed check, its checks still shown, the run passed
  - a test in quarantine that passes, passes
  - a quarantine picks by path or by tag, as a filter does
  - TAP writes the failure as a TODO, with its checks beneath it
*/
bool
d_tests_test_suite_flaky_quarantine(void)
{
    char tap[512]     = {0};
    char tap_arg[600] = {0};

    d_internal_tests_flaky_path(tap,
                                sizeof(tap),
                                "dtest_flaky.tap");
    (void)snprintf(tap_arg,
                   sizeof(tap_arg),
                   "--report-tap=%s",
                   tap);

    const char* const held[]   = { "--filter=-*expected,-*second",
                                   "--quarantine=*always,tag:known",
                                   tap_arg, NULL };
    const char* const tagged[] = { "--filter=-*expected,-*second",
                                   "--quarantine=tag:known", NULL };
    int               code     = 0;
    char*             report   = NULL;
    char*             stream   = NULL;

    report = d_internal_tests_flaky_run(held,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[QUARANTINED] d_internal_tests"
                                              "_flaky_always: quarantined: "
                                              "dj_internal_tests_flaky_runs"
                                              "[1] == 0u at "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "FAIL "));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[PASS] d_internal_tests_flaky_"
                                              "steady"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "0 flaky, 1 quarantined"));
    free(report);

    stream = d_tests_test_suite_read_file(tap);
    (void)remove(tap);
    D_TEST_REQUIRE(stream != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(stream,
                                              "not ok 1 - flaky/tries/d_"
                                              "internal_tests_flaky_always "
                                              "# TODO quarantined: "));
    D_TEST_EXPECT(d_tests_test_suite_contains(stream,
                                              "  failures:\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(stream,
                                              "ok 2 - flaky/tries/d_internal"
                                              "_tests_flaky_steady\n"));
    free(stream);

    report = d_internal_tests_flaky_run(tagged,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[FAIL] d_internal_tests_flaky_"
                                              "always"));
    free(report);

    return true;
}

/*
d_tests_test_suite_flaky_reports
  What the streams, the JUnit report and the state file say of a flaky
test.
  Tests the following:
  - JSON's test_end has the outcome "flaky" and its attempts
  - TAP writes it ok, a comment saying so
  - JUnit writes a flakyFailure with the failed attempt's check
  - the state file, version 2, keeps "flaky"; a version 1 file reads the
    same; flakiness holds against a pass, and a failure against it
*/
bool
d_tests_test_suite_flaky_reports(void)
{
    char json[512]   = {0};
    char tap[512]    = {0};
    char junit[512]  = {0};
    char state[512]  = {0};
    char args[4][600] = {{0}};

    d_internal_tests_flaky_path(json, sizeof(json), "dtest_flaky.json");
    d_internal_tests_flaky_path(tap, sizeof(tap), "dtest_flaky2.tap");
    d_internal_tests_flaky_path(junit, sizeof(junit), "dtest_flaky.xml");
    d_internal_tests_flaky_path(state, sizeof(state), "dtest_flaky.state");
    (void)snprintf(args[0], sizeof(args[0]), "--report-json=%s", json);
    (void)snprintf(args[1], sizeof(args[1]), "--report-tap=%s", tap);
    (void)snprintf(args[2], sizeof(args[2]), "--report-junit=%s", junit);
    (void)snprintf(args[3], sizeof(args[3]), "--state=%s", state);
    (void)remove(state);

    const char* const flags[] = { "--filter=flaky/tries/*second",
                                  "--retries=1", args[0], args[1], args[2],
                                  args[3], NULL };
    int               code    = 0;
    char*             text    = NULL;

    free(d_internal_tests_flaky_run(flags,
                                    &code));
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);

    text = d_tests_test_suite_read_file(json);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "\"outcome\":\"flaky\","
                                              "\"attempts\":2"));
    free(text);
    text = d_tests_test_suite_read_file(tap);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "ok 1 - flaky/tries/d_internal_"
                                              "tests_flaky_second\n# flaky: "
                                              "passed on attempt 2\n"));
    free(text);
    text = d_tests_test_suite_read_file(junit);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "<flakyFailure message=\"dj_"
                                              "internal_tests_flaky_runs[0] "
                                              "&gt;= 2u\"><stackTrace>"));
    D_TEST_EXPECT(!d_tests_test_suite_contains(text,
                                               "<failure"));
    free(text);
    text = d_tests_test_suite_read_file(state);
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "djinterp-test-state 2"));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "\nflaky "));
    free(text);
    (void)remove(json);
    (void)remove(tap);
    (void)remove(junit);

    // a version 1 file, and the order flakiness holds in
    D_TEST_REQUIRE(d_internal_tests_flaky_write(state,
                                                "djinterp-test-state 1\n"
                                                "passed 0 m/b/t\n"));

    struct dj_test_state* const s = d_test_state_load(state);

    D_TEST_REQUIRE(s != NULL);
    D_TEST_EXPECT(d_test_state_last(s,
                                    "m/b/t",
                                    NULL) == D_TEST_STATE_PASSED);
    d_test_state_record(s, "m/b/t", D_TEST_STATE_FLAKY, 0.0);
    d_test_state_record(s, "m/b/t", D_TEST_STATE_PASSED, 0.0);
    d_test_state_record(s, "m/b/u", D_TEST_STATE_FLAKY, 0.0);
    d_test_state_record(s, "m/b/u", D_TEST_STATE_FAILED, 0.0);
    D_TEST_EXPECT(d_test_state_save(s));
    d_test_state_free(s);

    struct dj_test_state* const again = d_test_state_load(state);

    D_TEST_REQUIRE(again != NULL);
    D_TEST_EXPECT(d_test_state_last(again,
                                    "m/b/t",
                                    NULL) == D_TEST_STATE_FLAKY);
    D_TEST_EXPECT(d_test_state_last(again,
                                    "m/b/u",
                                    NULL) == D_TEST_STATE_FAILED);
    d_test_state_free(again);
    (void)remove(state);

    return true;
}
