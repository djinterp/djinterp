/*******************************************************************************
* djinterp [test]                                     test_suite_tests_streams.c
*
* test_suite.h's suite, section 13: the TAP and JSON streams. A spec run
* writes each, its flags naming the files: TAP's version, a line a test with
* its failures as YAML beneath, the plan last; JSON's events, an object a
* line. The stream's own functions take bad arguments, and a suite binds one
* stream of each format.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_streams.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // remove, snprintf
#include <stdlib.h>  // free
#include <string.h>  // strcmp, strlen, strncmp


// D_TESTS_TEST_SUITE_STREAM_DIR
//   constant: where the inner runs write their streams.
#if defined(D_TEST_OUTPUT_DIR)
    #define D_TESTS_TEST_SUITE_STREAM_DIR D_TEST_OUTPUT_DIR
#else
    #define D_TESTS_TEST_SUITE_STREAM_DIR "."
#endif  // D_TEST_OUTPUT_DIR

// whether a text starts with a prefix
static bool
d_internal_tests_stream_starts(
    const char* _text,
    const char* _prefix
)
{
    return (strncmp(_text,
                    _prefix,
                    strlen(_prefix)) == 0);
}

// the inner tests
//------------------------------------------------------------------------------

static bool
d_internal_tests_stream_pass(void)
{
    D_TEST_REQUIRE(true);

    return true;
}

static bool
d_internal_tests_stream_fail(void)
{
    D_TEST_EXPECT(1 + 1 == 3);
    D_TEST_EXPECT(2 + 2 == 5);

    return true;
}

static bool
d_internal_tests_stream_skip(void)
{
    D_TEST_SKIP("not \"today\"");

    return true;
}

static bool
d_internal_tests_stream_none(void)
{
    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_stream_rows[] =
{
    D_TEST_CASE(d_internal_tests_stream_pass, "passes"),
    D_TEST_CASE(d_internal_tests_stream_fail, "fails twice"),
    D_TEST_CASE(d_internal_tests_stream_skip, "is skipped"),
    D_TEST_CASE(d_internal_tests_stream_none, "checks nothing")
};

static const struct dj_test_block_spec
dj_internal_tests_stream_block =
{
    "blk", "the block", dj_internal_tests_stream_rows, 4u,
    NULL, NULL, NULL, NULL
};

static const struct dj_test_module_spec
dj_internal_tests_stream_module =
{
    "str", "the module", &dj_internal_tests_stream_block, 1u, NULL, NULL
};

static const struct dj_test_module_spec* const
dj_internal_tests_stream_modules[] = { &dj_internal_tests_stream_module };

/**
 * @brief Runs the inner module with one stream flag, its report nowhere,
 *        and gives back the stream's file.
 *
 * @param[in]  _flag  the flag's name, up to its '=': "--report-tap" or
 *                    "--report-json".
 * @param[out] _code  receives the run's exit code.
 * @return the stream, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_stream_run(
    const char* _flag,
    int*        _code
)
{
    char  path[512] = {0};
    char  flag[600] = {0};
    char* argv[4]   = { "tests", "--output=none", flag, NULL };

    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s",
                   D_TESTS_TEST_SUITE_STREAM_DIR,
                   "dtest_stream.txt");
    (void)snprintf(flag,
                   sizeof(flag),
                   "%s=%s",
                   _flag,
                   path);
    (void)remove(path);
    *_code = d_test_run_modules(3,
                                argv,
                                "streams",
                                dj_internal_tests_stream_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_streams_tap
  The TAP stream.
  Tests the following:
  - TAP version 14 first, the plan last, a line a test in the run's order,
    numbered from 1, ok or not ok and the test's path
  - a skip says SKIP and its reason
  - a failure lists each failed check as YAML beneath its line, with the
    check's file and line, quotes escaped
  - a spec test that checks nothing is one check of its return, and passes
  - the run fails as its tests do; the stream does not change it
*/
bool
d_tests_test_suite_streams_tap(void)
{
    int         code = -1;
    char* const text = d_internal_tests_stream_run("--report-tap",
                                                   &code);

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_internal_tests_stream_starts(
                      text,
                      "TAP version 14\n"
                      "ok 1 - str/blk/d_internal_tests_stream_pass\n"
                      "not ok 2 - str/blk/d_internal_tests_stream_fail\n"
                      "  ---\n"
                      "  failures:\n"
                      "    - check: \"1 + 1 == 3\"\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "    - check: \"2 + 2 == 5\"\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(text,
                                              "test_suite_tests_streams.c\"\n"
                                              "      line: "));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "  ...\n"
                      "ok 3 - str/blk/d_internal_tests_stream_skip # SKIP "
                      "not \"today\"\n"
                      "ok 4 - str/blk/d_internal_tests_stream_none\n"
                      "1..4\n"));
    free(text);

    return true;
}

/*
d_tests_test_suite_streams_json
  The JSON stream.
  Tests the following:
  - the session's start first, naming the format and its version, and its
    end last, with the tests passed and failed
  - a module's and a block's start and end, each test's start with its
    descriptor and end with its status, counts, time and a skip's reason,
    in the order they happen
  - each failed check, between its test's start and end, with its text,
    message, file and line, quotes escaped
*/
bool
d_tests_test_suite_streams_json(void)
{
    int         code = -1;
    char* const text = d_internal_tests_stream_run("--report-json",
                                                   &code);

    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(d_internal_tests_stream_starts(
                      text,
                      "{\"event\":\"session_start\",\"format\":"
                      "\"djinterp-test-events\",\"version\":1}\n"
                      "{\"event\":\"module_start\",\"id\":0,\"path\":"
                      "\"str\",\"name\":\"str\",\"descriptor\":"
                      "\"the module\"}\n"
                      "{\"event\":\"block_start\",\"id\":1,\"path\":"
                      "\"str/blk\",\"name\":\"blk\",\"descriptor\":"
                      "\"the block\"}\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "\"name\":\"d_internal_tests_stream_pass\","
                      "\"status\":\"passed\",\"checks\":1,"
                      "\"checks_failed\":0,\"elapsed_ns\":0,"
                      "\"reason\":null}\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "{\"event\":\"check_failed\",\"id\":3,\"path\":"
                      "\"str/blk/d_internal_tests_stream_fail\",\"text\":"
                      "\"1 + 1 == 3\",\"message\":null,\"file\":\""));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "\"status\":\"skipped\",\"checks\":0,"
                      "\"checks_failed\":0,\"elapsed_ns\":0,"
                      "\"reason\":\"not \\\"today\\\"\"}\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "{\"event\":\"test_start\",\"id\":5,\"path\":"
                      "\"str/blk/d_internal_tests_stream_none\",\"name\":"
                      "\"d_internal_tests_stream_none\",\"descriptor\":"
                      "\"checks nothing\"}\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(
                      text,
                      "{\"event\":\"block_end\",\"id\":1,\"path\":"
                      "\"str/blk\",\"name\":\"blk\"}\n"
                      "{\"event\":\"module_end\",\"id\":0,\"path\":"
                      "\"str\",\"name\":\"str\"}\n"
                      "{\"event\":\"session_end\",\"passed\":2,"
                      "\"failed\":1}\n"));
    free(text);

    return true;
}

/*
d_tests_test_suite_streams_imperative
  An imperative suite's stream.
  Tests the following:
  - bound by hand, the TAP stream is written as the suite is reported
  - an imperative test that makes no check fails, and its YAML says so
*/
bool
d_tests_test_suite_streams_imperative(void)
{
    char                        path[512] = {0};
    FILE*                       stream    = NULL;
    int                         code      = -1;
    char*                       report    = NULL;
    char*                       text      = NULL;
    struct dj_test_suite* const suite     =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_TESTS,
                                 &stream);

    D_TEST_REQUIRE(suite != NULL);
    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s",
                   D_TESTS_TEST_SUITE_STREAM_DIR,
                   "dtest_stream_imp.txt");
#if D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_EXPECT(d_test_suite_report_tap(suite,
                                          path));
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_REQUIRE(d_test_suite_module(suite, "imp"));
    D_TEST_REQUIRE(d_test_suite_test(suite, "quiet"));
    report = d_tests_test_suite_report(suite,
                                       stream,
                                       &code,
                                       NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    free(report);
    text = d_tests_test_suite_read_file(path);
    (void)remove(path);
#if D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_REQUIRE(text != NULL);
    D_TEST_EXPECT(strcmp(text,
                         "TAP version 14\n"
                         "not ok 1 - imp//quiet\n"
                         "  ---\n"
                         "  reason: \"the test made no check\"\n"
                         "  ...\n"
                         "1..1\n") == 0);
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS
    free(text);

    return true;
}

/*
d_tests_test_suite_streams_api
  The stream's own functions and the flags.
  Tests the following:
  - a stream needs a path and a format; its kinds are TAP's four and JSON's
    seven, and a bad format has none
  - its listener takes NULL, and an event before a session's start writes
    nothing; freeing NULL does nothing
  - a suite binds one stream of each format; a second is refused
  - --report-tap= and --report-json= with no path are refused
*/
bool
d_tests_test_suite_streams_api(void)
{
    int                          kinds[8] = {0};
    struct dj_test_suite_options options  = {0};
    FILE* const                  stream   = d_tests_test_suite_scratch();
    char*                        tap[2]   = { "tests", "--report-tap=" };
    char*                        json[2]  = { "tests", "--report-json=" };
    struct dj_test_suite* const  suite    = d_test_suite_new();
    struct dj_test_stream* const made     =
        d_test_stream_new("-",
                          D_TEST_STREAM_TAP);
    struct dj_test_event_payload payload  = {0};

    D_TEST_EXPECT(d_test_stream_new(NULL,
                                    D_TEST_STREAM_TAP) == NULL);
    D_TEST_EXPECT(d_test_stream_new("-",
                                    7) == NULL);
    D_TEST_EXPECT(d_test_stream_kinds(D_TEST_STREAM_TAP,
                                      kinds) == 4u);
    D_TEST_EXPECT(kinds[0] == D_TEST_EVENT_SESSION_START);
    D_TEST_EXPECT(d_test_stream_kinds(D_TEST_STREAM_JSON,
                                      kinds) == 7u);
    D_TEST_EXPECT(d_test_stream_kinds(9,
                                      kinds) == 0u);
    D_TEST_EXPECT(d_test_stream_kinds(D_TEST_STREAM_JSON,
                                      NULL) == 7u);

    // a listener with nothing to write
    D_TEST_REQUIRE(made != NULL);
    payload.kind = D_TEST_EVENT_TEST_END;
    D_TEST_EXPECT(d_test_stream_listen(NULL,
                                       &payload) == D_TEST_VERDICT_PASS);
    D_TEST_EXPECT(d_test_stream_listen(made,
                                       NULL) == D_TEST_VERDICT_PASS);
    D_TEST_EXPECT(d_test_stream_listen(made,
                                       &payload) == D_TEST_VERDICT_PASS);
    d_test_stream_free(made);
    d_test_stream_free(NULL);

    // one of each a suite
    D_TEST_REQUIRE(suite != NULL);
#if D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_EXPECT(d_test_suite_report_tap(suite,
                                          "-"));
    D_TEST_EXPECT(!d_test_suite_report_tap(suite,
                                           "-"));
    D_TEST_EXPECT(d_test_suite_report_json(suite,
                                           "-"));
    D_TEST_EXPECT(!d_test_suite_report_json(suite,
                                            "-"));
#endif  // D_INTERNAL_TEST_SUITE_LISTENERS
    D_TEST_EXPECT(!d_test_suite_report_tap(NULL,
                                           "-"));
    D_TEST_EXPECT(!d_test_suite_report_json(suite,
                                            NULL));
    d_test_suite_free(suite);

    // a stream flag with no path
    d_test_suite_options_init(&options);
    options.stream = stream;
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             tap) == -1);
    D_TEST_EXPECT(d_test_suite_options_parse(&options,
                                             2,
                                             json) == -1);

    if (stream)
    {
        fclose(stream);
    }

    return true;
}
