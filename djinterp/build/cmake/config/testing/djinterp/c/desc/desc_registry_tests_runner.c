/*******************************************************************************
* djinterp [desc]                                   desc_registry_tests_runner.c
*
* The runner for the suite of desc's name registry: options, then its section,
* d_tests_desc_registry (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/desc/desc_registry_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <stddef.h>  // NULL
#include <stdio.h>   // fprintf, stderr
// djinterp
#include "desc_registry_tests.h"  // d_tests_desc_registry, d_test_suite_*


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
    struct dj_test_suite_options options = { 0 };

    d_test_suite_options_init(&options);
    int rc = d_test_suite_options_parse(&options,
                                        _argc,
                                        _argv);

    // options that end the run: help, or an error
    if (rc != 0)
    {
        return (rc > 0) ? D_TEST_SUITE_EXIT_PASSED : D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite* suite = d_test_suite_new();

    // no suite
    if (!suite)
    {
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    d_tests_desc_registry(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
