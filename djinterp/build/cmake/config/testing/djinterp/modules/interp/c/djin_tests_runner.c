/*******************************************************************************
* djinterp [interp]                                          djin_tests_runner.c
*
*   The runner for modules/interp/djin.h's suite: options, then the module,
* which its entry points build call by call (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/interp/c/djin_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>  // fprintf, printf, stderr
// djinterp
#include "djin_tests.h"  // the entry points, d_test_suite_*


/*
main
  The runner: one module, its entry points in order.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    struct dj_test_suite_options options = {0};

    d_test_suite_options_init(&options);
    int rc = d_test_suite_options_parse(&options,
                                        _argc,
                                        _argv);

    // an option that ends the run: answered, or refused
    if (rc != 0)
    {
        return (rc > 0) ? D_TEST_SUITE_EXIT_PASSED : D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite* const suite = d_test_suite_new();

    // no suite: nothing to run
    if (!suite)
    {
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    printf("== modules/interp/djin.h unit tests ==\n");
    (void)d_test_suite_module(suite,
                              "djin");
    (void)d_test_suite_describe(suite,
                                "modules/interp/djin.h: djins, their set, "
                                "and their text");
    (void)d_tests_djin_run_all(suite);
    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
