/*******************************************************************************
* djinterp [utility]                                   pdf_canvas_tests_runner.c
*
* The runner for pdf_canvas's suite: options, then the module.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/util/pdf/pdf_canvas/pdf_canvas_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

// std
#include <stdio.h>  // fprintf, printf, stderr
// djinterp
#include "pdf_canvas_tests.h"  // d_tests_pdf_canvas_all


/*
main
  The runner: the command line's options, the module, the report.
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
    printf("== c/util/pdf canvas unit tests ==\n");

    d_tests_pdf_canvas_all(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
