/*******************************************************************************
* djinterp [test]                                    test_options_tests_runner.c
*
* The runner for test_options.h's suite: options, then the module, which its
* entry points build call by call (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/test/c/test_options/test_options_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.06
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdio.h>  // fprintf, printf, stderr
// djinterp
#include "./test_options_tests.h"  // the entry points, d_test_suite_*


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

    // --help, or a refused argument: no run
    if (rc != 0)
    {
        return (rc > 0) ? D_TEST_SUITE_EXIT_PASSED : D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite* suite = d_test_suite_new();

    // check if memory allocation was successful
    if (!suite)
    {
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    printf("== test_options.h unit tests ==\n");

    (void)d_test_suite_module(suite,
                              "test_options");
    (void)d_test_suite_describe(suite,
                                "modules/test/c/test_options.h: DTest's option set");
    (void)d_tests_options_run_all(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
