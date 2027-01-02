/*******************************************************************************
* djinterp [test]                                      test_suite_tests_static.c
*
* test_static.h: static checks a run reports. This file defers them
* (D_CFG_TEST_STATIC_DEFER 1), so a false one compiles and fails as its test
* runs; the C++ face's suite checks the default, a fact the build refuses.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_tests_static.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#define D_CFG_TEST_STATIC_DEFER 1
#include "./test_suite_tests.h"  // corresponding header

// std
#include <stddef.h>  // offsetof
#include <stdlib.h>  // free


// dj_internal_tests_static_pair
//   struct: a layout the static checks read.
struct dj_internal_tests_static_pair
{
    char first;
    int  second;
};

/*
d_tests_test_suite_static_deferred
  Deferred static checks.
  Tests the following:
  - a true constant expression is one passing check, its text "static:"
    and the expression as written
  - a false one compiles, and fails as the test runs; EXPECT goes on after
    it and CHECK records in the suite given
  - each makes one check
*/
bool
d_tests_test_suite_static_deferred(void)
{
    FILE*                  stream  = NULL;
    char*                  report  = NULL;
    struct dj_test_summary summary = {0};
    struct dj_test_suite*  s       =
        d_tests_test_suite_quiet(D_TEST_SUITE_SHOW_CHECKS,
                                 &stream);

    D_TEST_STATIC_REQUIRE(sizeof(char) == 1);
    D_TEST_STATIC_EXPECT(offsetof(struct dj_internal_tests_static_pair,
                                  first) == 0);
    D_TEST_REQUIRE(s != NULL);
    D_TEST_REQUIRE(d_test_suite_test(s, "static"));
    D_TEST_STATIC_CHECK(s, sizeof(int) >= 2);
    D_TEST_STATIC_CHECK(s, sizeof(char) == 2);
    report = d_tests_test_suite_report(s,
                                       stream,
                                       NULL,
                                       &summary);
    D_TEST_REQUIRE(report != NULL);
    D_TEST_EXPECT(summary.checks == 2u);
    D_TEST_EXPECT(summary.checks_failed == 1u);
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              ": static: sizeof(int) >= 2\n"));
    D_TEST_EXPECT(d_tests_test_suite_contains(report,
                                              "static: sizeof(char) == 2\n"));
    free(report);

    return true;
}
