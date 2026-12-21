/*******************************************************************************
* djinterp [container]                             enum_map_entry_tests_runner.c
*
*   The runner for container/map/enum_map_entry.h's suite: options, then the
* module, which its entry points build call by call (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/container/map/enum_map_entry/enum_map_entry_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.09
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <stdio.h>  // fprintf, printf, stderr
// djinterp
#include "./enum_map_entry_tests.h"  // the entry points, d_test_suite_*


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

    if (rc != 0)
    {
        return (rc > 0) ? D_TEST_SUITE_EXIT_PASSED : D_TEST_SUITE_EXIT_ERROR;
    }

    struct dj_test_suite* suite = d_test_suite_new();

    if (!suite)
    {
        fprintf(stderr,
                "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    printf("== container/map/enum_map_entry.h unit tests ==\n");

    (void)d_test_suite_module(suite,
                              "enum_map_entry");
    (void)d_test_suite_describe(suite,
                                "container/map/enum_map_entry.h: the enum-keyed map entry");
    (void)d_tests_enum_map_entry_run_all(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
