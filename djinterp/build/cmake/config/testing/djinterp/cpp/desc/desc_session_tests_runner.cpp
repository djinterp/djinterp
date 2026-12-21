/*******************************************************************************
* djinterp [desc]                                  desc_session_tests_runner.cpp
*
*   The runner for desc's C++ face: options, then its three sections -
* d_tests_desc_face over the face itself, d_tests_desc_receiver over a
* receiver written in C++, and d_tests_desc_stack over the stack spoken to
* through the face, against the same conversation through C - each through
* DTest's C face (test_suite.h), so that it runs at every level from C++98.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/cpp/desc/desc_session_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <cstddef>  // NULL
#include <cstdio>   // std::fprintf, stderr
// djinterp
#include "desc_session_tests.hpp"  // the sections, d_test_suite_*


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
    struct dj_test_suite_options options = {};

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
    if (suite == NULL)
    {
        std::fprintf(stderr,
                     "fatal: could not create the test suite\n");

        return D_TEST_SUITE_EXIT_ERROR;
    }

    d_test_suite_set_options(suite,
                             &options);
    d_tests_desc_face(suite);
    d_tests_desc_receiver(suite);
    d_tests_desc_stack(suite);
    d_tests_desc_object(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
