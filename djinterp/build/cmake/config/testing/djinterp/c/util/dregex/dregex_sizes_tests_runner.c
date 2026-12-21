/*******************************************************************************
* djinterp [utility]                                 dregex_sizes_tests_runner.c
*
* The runner for c/util/dregex's sizes: options, then its one section,
* d_tests_dregex_sizes, which opens its module and builds it call by call
* (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/util/dregex/dregex_sizes_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.19
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>  // fprintf, stderr
// djinterp
#include "dregex_sizes_tests.h"  // d_tests_dregex_sizes, d_test_suite_*


/*
main
  The runner: options, the suite, its section, the report.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);

    const int parsed = d_test_suite_options_parse(&options,
                                                  _argc,
                                                  _argv);

    // options that end the run: help asked for, or an option refused
    if (parsed != 0)
    {
        return (parsed > 0)
                 ? D_TEST_SUITE_EXIT_PASSED
                 : D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite* const suite = d_test_suite_new();

    // no suite, nothing to run
    if (!suite)
    {
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    d_tests_dregex_sizes(suite);

    const int rc = d_test_suite_run(suite,
                                    NULL);

    d_test_suite_free(suite);

    return rc;
}
