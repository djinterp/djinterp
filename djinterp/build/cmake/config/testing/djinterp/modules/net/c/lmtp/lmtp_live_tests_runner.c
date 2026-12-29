/*******************************************************************************
* djinterp [net]                                        lmtp_live_tests_runner.c
*
* The runner for net's LMTP test against a real server, a program of its
* own so that it can carry the label needs-server: options, then its one
* section, d_tests_lmtp_live_section, which opens the lmtp module and runs
* the test (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/net/c/lmtp/lmtp_live_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.27
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <stdio.h>  // fprintf, stderr
// djinterp
#include "lmtp_tests.h"  // d_tests_lmtp_live_section, d_test_suite_*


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
    struct dj_test_suite_options options;
    struct dj_test_suite*        suite;
    int                          rc;

    d_test_suite_options_init(&options);
    rc = d_test_suite_options_parse(&options,
                                    _argc,
                                    _argv);

    if (rc != 0)
    {
        return (rc > 0) ? D_TEST_SUITE_EXIT_PASSED : D_TEST_SUITE_EXIT_ERROR;
    }

    suite = d_test_suite_new();

    if (!suite)
    {
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    (void)d_tests_lmtp_live_section(suite);
    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
