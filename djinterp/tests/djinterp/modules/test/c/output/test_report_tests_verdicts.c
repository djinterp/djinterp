/*******************************************************************************
* djinterp [test.output]                            test_report_tests_verdicts.c
*
* The verdicts block of test_report_tests.h: each verdict's word, and how
* counts of each status fold into one verdict.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/output/test_report_tests_verdicts.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "./test_report_tests.h"  // corresponding header
// std
#include <string.h>  // strcmp


/*
d_tests_test_report_verdict_words
  Each verdict reads its own word, and any other value reads EMPTY, so a
banner never claims a pass it was not given; only passed is a pass.
*/
bool
d_tests_test_report_verdict_words(void)
{
    D_TEST_REQUIRE(strcmp(d_test_report_verdict_word(D_TEST_REPORT_PASSED),
                          "PASS") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_verdict_word(D_TEST_REPORT_FAILED),
                          "FAIL") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_verdict_word(D_TEST_REPORT_PENDING),
                          "PENDING") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_verdict_word(D_TEST_REPORT_EMPTY),
                          "EMPTY") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_verdict_word(4),
                          "EMPTY") == 0);
    D_TEST_REQUIRE(strcmp(d_test_report_verdict_word(-1),
                          "EMPTY") == 0);

    D_TEST_REQUIRE(d_test_report_verdict_is_pass(D_TEST_REPORT_PASSED));
    D_TEST_REQUIRE(!d_test_report_verdict_is_pass(D_TEST_REPORT_FAILED));
    D_TEST_REQUIRE(!d_test_report_verdict_is_pass(D_TEST_REPORT_PENDING));
    D_TEST_REQUIRE(!d_test_report_verdict_is_pass(D_TEST_REPORT_EMPTY));

    return true;
}

/*
d_tests_test_report_verdict_counts
  Nothing observed is empty; any failure or error is failed, whatever else
there is; else any pending work is pending; else passed, skips alone too.
*/
bool
d_tests_test_report_verdict_counts(void)
{
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(0, 0, 0, 0, 0) ==
                   D_TEST_REPORT_EMPTY);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(3, 1, 0, 0, 0) ==
                   D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(3, 0, 0, 0, 1) ==
                   D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(0, 1, 0, 5, 0) ==
                   D_TEST_REPORT_FAILED);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(3, 0, 2, 1, 0) ==
                   D_TEST_REPORT_PENDING);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(0, 0, 0, 1, 0) ==
                   D_TEST_REPORT_PENDING);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(0, 0, 4, 0, 0) ==
                   D_TEST_REPORT_PASSED);
    D_TEST_REQUIRE(d_test_report_verdict_from_counts(7, 0, 0, 0, 0) ==
                   D_TEST_REPORT_PASSED);

    return true;
}
