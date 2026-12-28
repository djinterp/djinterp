/*******************************************************************************
* djinterp [test]                                       test_suite_tests_marks.c
*
* test_suite.h's suite, section 17, and test_marks.h: what a test says of
* itself. An expected failure, an unexpected pass that fails or passes as
* the options say, a test that does not apply here, and tags a filter picks
* tests by, inherited from blocks and modules.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_marks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdlib.h>  // free
#include <string.h>  // strcmp


// the inner tests
//------------------------------------------------------------------------------

// dj_internal_tests_marks_ran
//   variable: the inner tests that ran, as a bit each.
static unsigned dj_internal_tests_marks_ran = 0u;

// expected to fail, and fails
static bool
d_internal_tests_marks_xfail(void)
{
    dj_internal_tests_marks_ran |= 1u;
    D_TEST_XFAIL("issue 41");
    D_TEST_EXPECT(1 == 2);

    return true;
}

// expected to fail, and passes
static bool
d_internal_tests_marks_xpass(void)
{
    dj_internal_tests_marks_ran |= 2u;
    D_TEST_XFAIL("issue 42");
    D_TEST_EXPECT(1 == 1);

    return true;
}

// does not apply here
static bool
d_internal_tests_marks_unsupported(void)
{
    dj_internal_tests_marks_ran |= 4u;
    D_TEST_REQUIRES(1 == 2, "no such device");
    D_TEST_EXPECT(false);

    return true;
}

// tagged, in a tagged block
static bool
d_internal_tests_marks_fast(void)
{
    dj_internal_tests_marks_ran |= 8u;
    D_TEST_EXPECT(true);

    return true;
}

// tagged otherwise
static bool
d_internal_tests_marks_slow(void)
{
    dj_internal_tests_marks_ran |= 16u;
    D_TEST_EXPECT(true);

    return true;
}

static const struct dj_test_case_spec
dj_internal_tests_marks_rows[] =
{
    D_TEST_CASE(d_internal_tests_marks_xfail, "fails, as expected"),
    D_TEST_CASE(d_internal_tests_marks_xpass, "passes, unexpectedly"),
    D_TEST_CASE(d_internal_tests_marks_unsupported, "does not apply")
};

static const struct dj_test_case_spec
dj_internal_tests_marks_tag_rows[] =
{
    D_TEST_CASE_TAGS(d_internal_tests_marks_fast, "fast", "fast, math"),
    D_TEST_CASE_TAGS(d_internal_tests_marks_slow, "slow", "slow net")
};

static const struct dj_test_block_spec
dj_internal_tests_marks_blocks[] =
{
    { "marks", "marked tests", dj_internal_tests_marks_rows, 3u,
      NULL, NULL, NULL, NULL, NULL },
    { "tagged", "tagged tests", dj_internal_tests_marks_tag_rows, 2u,
      NULL, NULL, NULL, NULL, "unit" }
};

static const struct dj_test_module_spec
dj_internal_tests_marks_module =
{
    "marked", "the inner module", dj_internal_tests_marks_blocks, 2u,
    NULL, NULL, "core"
};

static const struct dj_test_module_spec* const
dj_internal_tests_marks_modules[] = { &dj_internal_tests_marks_module };

/**
 * @brief Runs the inner module with flags, the report to a scratch file,
 *        and gives back what it wrote.
 *
 * @param[in]  _flags    the flags; `NULL` last.
 * @param[out] _code     receives the run's exit code.
 * @return the report, the caller's to free; or `NULL`.
 */
static char*
d_internal_tests_marks_run(
    const char* const* _flags,
    int*               _code
)
{
    char  path[512]   = {0};
    char  output[600] = {0};
    char* argv[12]    = {NULL};
    int   argc        = 0;

    (void)snprintf(path,
                   sizeof(path),
                   "%s/%s",
#if defined(D_TEST_OUTPUT_DIR)
                   D_TEST_OUTPUT_DIR,
#else
                   ".",
#endif  // D_TEST_OUTPUT_DIR
                   "dtest_marks.txt");
    (void)snprintf(output,
                   sizeof(output),
                   "--output=%s",
                   path);
    argv[argc++] = "tests";
    argv[argc++] = output;
    argv[argc++] = "--color=never";
    argv[argc++] = "--no-table";

    for (size_t i = 0; ( (_flags[i]) && (argc < 11) ); i++)
    {
        argv[argc++] = (char*)_flags[i];
    }

    dj_internal_tests_marks_ran = 0u;
    *_code = d_test_run_modules(argc,
                                argv,
                                "marks",
                                dj_internal_tests_marks_modules,
                                1u);

    char* const text = d_tests_test_suite_read_file(path);

    (void)remove(path);

    return text;
}

/*
d_tests_test_suite_marks_outcomes
  Expected failures, unexpected passes and tests that do not apply.
  Tests the following:
  - a test expected to fail that fails is an expected failure: XFAIL, its
    reason, counted as skipped and apart
  - one that passes fails the run with a check of its own, by default
  - one that does not apply ends there, skipped as unsupported, its checks
    after the condition never made
  - --xpass=pass lets the unexpected pass through, XPASS, its note shown,
    and the run passes
*/
bool
d_tests_test_suite_marks_outcomes(void)
{
    static const char* const strict[]  = { "--filter=marked/marks", NULL };
    static const char* const lenient[] = { "--filter=marked/marks",
                                           "--xpass=pass", NULL };
    int                      code      = 0;
    char*                    report    = NULL;

    report = d_internal_tests_marks_run(strict,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_FAILED);
    D_TEST_EXPECT(dj_internal_tests_marks_ran == 7u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[XFAIL] d_internal_tests_marks"
                                              "_xfail: expected failure: "
                                              "issue 41"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "FAIL the test passed, but was "
                                              "expected to fail - issue 42"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "d_internal_tests_marks_"
                                              "unsupported: unsupported: no "
                                              "such device"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "1 expected to fail, 1 "
                                              "unexpectedly passed, 1 "
                                              "unsupported"));
    free(report);

    report = d_internal_tests_marks_run(lenient,
                                        &code);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(code == D_TEST_SUITE_EXIT_PASSED);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "[XPASS] d_internal_tests_marks"
                                              "_xpass"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "an unexpected pass: issue 42"));
    free(report);

    return true;
}

/*
d_tests_test_suite_marks_tags
  Tags and the filter.
  Tests the following:
  - tag:NAME picks the tests with the tag, their own or their block's or
    module's; -tag:NAME leaves them out
  - a word matches only whole, separated by spaces or commas
  - d_test_has_tag and d_test_selects_tagged answer as the filter does
*/
bool
d_tests_test_suite_marks_tags(void)
{
    static const char* const fast[]  = { "--filter=tag:fast", NULL };
    static const char* const unit[]  = { "--filter=tag:unit,-tag:net",
                                         NULL };
    static const char* const core[]  = { "--filter=tag:core", NULL };
    static const char* const part[]  = { "--filter=tag:mat", NULL };
    int                      code    = 0;

    free(d_internal_tests_marks_run(fast, &code));
    D_TEST_EXPECT(dj_internal_tests_marks_ran == 8u);
    free(d_internal_tests_marks_run(unit, &code));
    D_TEST_EXPECT(dj_internal_tests_marks_ran == 8u);
    free(d_internal_tests_marks_run(core, &code));
    D_TEST_EXPECT(dj_internal_tests_marks_ran == 31u);
    free(d_internal_tests_marks_run(part, &code));
    D_TEST_EXPECT(dj_internal_tests_marks_ran == 0u);
    D_TEST_EXPECT(d_test_has_tag("fast, math", "math", 4u));
    D_TEST_EXPECT(!d_test_has_tag("fast, math", "mat", 3u));
    D_TEST_EXPECT(!d_test_has_tag(NULL, "math", 4u));
    D_TEST_EXPECT(d_test_selects_tagged("tag:net", "a/b/c", "slow net"));
    D_TEST_EXPECT(!d_test_selects_tagged("-tag:net", "a/b/c", "net"));
    D_TEST_EXPECT(d_test_selects_tagged("-tag:net", "a/b/c", NULL));

    return true;
}

/*
d_tests_test_suite_marks_imperative
  Marks and tags in an imperative suite.
  Tests the following:
  - a block's tags pick the tests opened in it; the run's filter leaves out
    those without them
  - d_test_suite_xfail and d_test_suite_unsupported mark the open test, and
    refuse with none open
*/
bool
d_tests_test_suite_marks_imperative(void)
{
    struct dj_test_suite_options options = {0};
    struct dj_test_summary       summary = {0};
    FILE*                        stream  = NULL;
    struct dj_test_suite* const  s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    d_test_suite_options_init(&options);
    options.stream = stream;
    options.filter = "tag:wanted";
    d_test_suite_set_options(s,
                             &options);
    D_TEST_EXPECT(!d_test_suite_xfail(s, "none open"));
    D_TEST_REQUIRE(d_test_suite_module(s, "imp"));
    D_TEST_REQUIRE(d_test_suite_block(s, "picked"));
    D_TEST_EXPECT(d_test_suite_tags(s, "wanted"));
    D_TEST_REQUIRE(d_test_suite_test(s, "expected"));
    D_TEST_EXPECT(d_test_suite_xfail(s, "known"));
    (void)D_TEST_CHECK(s, false);
    D_TEST_REQUIRE(d_test_suite_test(s, "absent"));
    D_TEST_EXPECT(d_test_suite_unsupported(s, "not here"));
    D_TEST_REQUIRE(d_test_suite_block(s, "other"));
    D_TEST_REQUIRE(d_test_suite_test(s, "left_out"));
    (void)D_TEST_CHECK(s, false);
    free(d_tests_test_suite_report(s,
                                   stream,
                                   NULL,
                                   &summary));
    D_TEST_EXPECT(summary.tests_failed == 0u);
    D_TEST_EXPECT(summary.tests_xfail == 1u);
    D_TEST_EXPECT(summary.tests_unsup == 1u);

    return true;
}
