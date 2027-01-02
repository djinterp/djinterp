/*******************************************************************************
* djinterp [test]                                       test_suite_tests_match.c
*
* test_suite.h's suite, section 20, and test_match.h: checks within a
* tolerance or of a shape. Nearness (absolute, relative, in representable
* values), ranges, and strings, each passing and failing, its values shown.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_match.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stdio.h>   // FILE
#include <stdlib.h>  // free
#include <string.h>  // memcpy


/**
 * @brief The double after `_value`, by its bits, without math.h.
 */
static double
d_internal_tests_match_next(
    double _value
)
{
    uint64_t bits = 0;
    double   next = 0.0;

    memcpy(&bits,
           &_value,
           sizeof(bits));
    bits++;
    memcpy(&next,
           &bits,
           sizeof(next));

    return next;
}

/*
d_tests_test_suite_match_near
  Nearness.
  Tests the following:
  - absolute: |a - b| at most the tolerance; relative: at most it times the
    larger magnitude; in values: at most that many doubles or floats apart
  - equal values are near, infinities of one sign and +0 and -0 included; a
    NaN is near nothing
  - a failing check says the tolerance and how far apart, and shows the
    values that are not literals
*/
bool
d_tests_test_suite_match_near(void)
{
    const double                one     = 1.0;
    const double                after   = d_internal_tests_match_next(one);
    const double                nan     = 0.0 / (one - one);
    const double                inf     = one / (one - one);
    struct dj_test_summary      summary = {0};
    FILE*                       stream  = NULL;
    struct dj_test_suite* const s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_EXPECT(d_test_is_near(D_TEST_NEAR_ABS, 0.1 + 0.2, 0.3, 1e-12));
    D_TEST_EXPECT(!d_test_is_near(D_TEST_NEAR_ABS, 1.0, 1.1, 0.05));
    D_TEST_EXPECT(d_test_is_near(D_TEST_NEAR_REL, 100.0, 100.5, 0.01));
    D_TEST_EXPECT(!d_test_is_near(D_TEST_NEAR_REL, 100.0, 103.0, 0.01));
    D_TEST_EXPECT(d_test_ulps_dbl(one, after) == 1u);
    D_TEST_EXPECT(d_test_ulps_dbl(0.0, -0.0) == 0u);
    D_TEST_EXPECT(d_test_ulps_dbl(nan, one) == (dj_test_uint)-1);
    D_TEST_EXPECT(d_test_is_near(D_TEST_NEAR_ULP, one, after, 1.0));
    D_TEST_EXPECT(!d_test_is_near(D_TEST_NEAR_ULP, one, after, 0.0));
    D_TEST_EXPECT(d_test_ulps_flt(1.0f, 1.0f) == 0u);
    D_TEST_EXPECT(d_test_is_near(D_TEST_NEAR_ABS, inf, inf, 0.0));
    D_TEST_EXPECT(!d_test_is_near(D_TEST_NEAR_ABS, nan, nan, 1.0));

    D_TEST_REQUIRE(s != NULL);
    (void)d_test_suite_test(s, "near");
    (void)D_TEST_CHECK_NEAR_DBL(s, one, after, 1e-9);
    (void)D_TEST_CHECK_NEAR_DBL(s, one, 1.5, 0.25);
    (void)D_TEST_CHECK_NEAR_ULP_DBL(s, one, 1.5, 4);
    (void)D_TEST_CHECK_NEAR_ULP_FLT(s, 1.0f, 1.0f, 0);
    (void)D_TEST_CHECK_NEAR_REL_DBL(s, 100.0, 103.0, 0.01);

    char* const report = d_tests_test_suite_report(s,
                                                   stream,
                                                   NULL,
                                                   &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.checks == 5u) &&
                   (summary.checks_failed == 3u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "one near 1.5 within 0.25 "
                                              "(off by 0.5)"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "one near 1.5 within 4 ulps ("));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "within 0.01 relative"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "one: 1"));
    free(report);

    return true;
}

/*
d_tests_test_suite_match_range
  Ranges.
  Tests the following:
  - a value from the low bound to the high one, both included, holds, for
    signed and unsigned integers, sizes and doubles
  - a failure shows the bound it crossed beside the value
*/
bool
d_tests_test_suite_match_range(void)
{
    const int                   rank    = 12;
    const int                   low     = 0;
    const int                   high    = 10;
    struct dj_test_summary      summary = {0};
    FILE*                       stream  = NULL;
    struct dj_test_suite* const s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_REQUIRE(s != NULL);
    (void)d_test_suite_test(s, "ranges");
    (void)D_TEST_CHECK_IN_RANGE_INT(s, 0, low, high);
    (void)D_TEST_CHECK_IN_RANGE_INT(s, 10, low, high);
    (void)D_TEST_CHECK_IN_RANGE_UINT(s, 5u, 1u, 5u);
    (void)D_TEST_CHECK_IN_RANGE_SIZE(s, sizeof(int), 1u, 64u);
    (void)D_TEST_CHECK_IN_RANGE_DBL(s, 0.5, 0.0, 1.0);
    (void)D_TEST_CHECK_IN_RANGE_INT(s, rank, low, high);
    (void)D_TEST_CHECK_IN_RANGE_INT(s, -rank, low, high);

    char* const report = d_tests_test_suite_report(s,
                                                   stream,
                                                   NULL,
                                                   &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.checks == 7u) &&
                   (summary.checks_failed == 2u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "rank in [low, high]"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "high: 10"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "low:   0"));
    free(report);

    return true;
}

/*
d_tests_test_suite_match_strings
  Strings.
  Tests the following:
  - contains, starts with and ends with, and NULL matching nothing
  - a glob matches whole: * any run, ? one character, a backslash the next
    character itself; the empty glob matches the empty string alone
  - a failing check says the condition and shows both strings
*/
bool
d_tests_test_suite_match_strings(void)
{
    const char* const           name    = "page-1.txt";
    struct dj_test_summary      summary = {0};
    FILE*                       stream  = NULL;
    struct dj_test_suite* const s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_FAILURES,
                                 &stream);

    D_TEST_EXPECT(d_test_str_is(D_TEST_STR_CONTAINS, "hello", "ll"));
    D_TEST_EXPECT(d_test_str_is(D_TEST_STR_STARTS, "hello", "he"));
    D_TEST_EXPECT(!d_test_str_is(D_TEST_STR_STARTS, "he", "hello"));
    D_TEST_EXPECT(d_test_str_is(D_TEST_STR_ENDS, "hello", "llo"));
    D_TEST_EXPECT(!d_test_str_is(D_TEST_STR_ENDS, NULL, ""));
    D_TEST_EXPECT(d_test_glob("page-1.txt", "page-?.*"));
    D_TEST_EXPECT(d_test_glob("abcbc", "a*bc"));
    D_TEST_EXPECT(!d_test_glob("abcb", "a*bc"));
    D_TEST_EXPECT(d_test_glob("a*b", "a\\*b"));
    D_TEST_EXPECT(!d_test_glob("axb", "a\\*b"));
    D_TEST_EXPECT(d_test_glob("", ""));
    D_TEST_EXPECT(!d_test_glob("x", ""));
    D_TEST_EXPECT(d_test_glob("anything", "*"));
    D_TEST_EXPECT(!d_test_glob(NULL, "*"));

    D_TEST_REQUIRE(s != NULL);
    (void)d_test_suite_test(s, "strings");
    (void)D_TEST_CHECK_STR_CONTAINS(s, name, "-1");
    (void)D_TEST_CHECK_STR_GLOB(s, name, "page-?.snap");
    (void)D_TEST_CHECK_STR_ENDS(s, name, ".txt");

    char* const report = d_tests_test_suite_report(s,
                                                   stream,
                                                   NULL,
                                                   &summary);

    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT( (summary.checks == 3u) &&
                   (summary.checks_failed == 1u) );
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "name matches \"page-?.snap\""));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "\"page-1.txt\""));
    free(report);

    return true;
}
