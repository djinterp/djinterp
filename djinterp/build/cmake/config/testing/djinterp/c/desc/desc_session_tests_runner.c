/*******************************************************************************
* djinterp [desc]                                    desc_session_tests_runner.c
*
*   The runner for c/desc's suite: options, then its sections, d_tests_desc
* over the engine, d_tests_desc_data over its data, d_tests_desc_lr over its
* frontend to parsegen, d_tests_desc_glr over step 5's parser,
* d_tests_desc_calc over sums in sentences, d_tests_desc_packs over packs,
* d_tests_desc_frames over verb frames, d_tests_desc_elicit over the word
* form, d_tests_desc_logic over logic forms, d_tests_desc_min_stack over its
* first receiver, a min_stack in words, and d_tests_desc_dss over a style sheet
* told in sentences, each building desc's module call by call (test_suite.h
* 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/desc/desc_session_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.27
*******************************************************************************/
// std
#include <stddef.h>  // NULL
#include <stdio.h>   // fprintf, stderr
// djinterp
#include "desc_session_tests.h"  // d_tests_desc*, d_test_suite_*


/*
main
  The runner: options, the suite, its sections, the report.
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
    d_tests_desc(suite);
    d_tests_desc_data(suite);
    d_tests_desc_lr(suite);
    d_tests_desc_glr(suite);
    d_tests_desc_calc(suite);
    d_tests_desc_packs(suite);
    d_tests_desc_frames(suite);
    d_tests_desc_elicit(suite);
    d_tests_desc_logic(suite);
    d_tests_desc_min_stack(suite);
    d_tests_desc_dss(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
