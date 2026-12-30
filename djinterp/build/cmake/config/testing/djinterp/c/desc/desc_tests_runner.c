/*******************************************************************************
* djinterp [desc]                                            desc_tests_runner.c
*
* The runner for c/desc's suite: options, then its twelve sections,
* d_tests_desc over desc_facts.h's core, d_tests_desc_units over the units
* engine, d_tests_desc_machines over the machines, and d_tests_desc_of_mem,
* d_tests_desc_of_filesys, d_tests_desc_of_test, d_tests_desc_of_db,
* d_tests_desc_of_db_vendor, d_tests_desc_of_net, d_tests_desc_of_net_options
* and d_tests_desc_of_container over the describers of memory's, filesys's,
* DTest's, db's, db's vendors', net's, net's protocols' options' and the
* containers' types, and d_tests_desc_of_registry over the fixed registry of
* them all, each building desc's module call by call (test_suite.h 3.2).
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/desc/desc_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.12
*                                                            revised: 2026.12.28
*******************************************************************************/
// std
#include <stddef.h>  // NULL
#include <stdio.h>   // fprintf, stderr
// djinterp
#include "desc_tests.h"  // d_tests_desc*, d_test_suite_*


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
    d_tests_desc_units(suite);
    d_tests_desc_machines(suite);
    d_tests_desc_of_mem(suite);
    d_tests_desc_of_filesys(suite);
    d_tests_desc_of_test(suite);
    d_tests_desc_of_db(suite);
    d_tests_desc_of_db_vendor(suite);
    d_tests_desc_of_net(suite);
    d_tests_desc_of_net_options(suite);
    d_tests_desc_of_container(suite);
    d_tests_desc_of_registry(suite);

    rc = d_test_suite_run(suite,
                          NULL);
    d_test_suite_free(suite);

    return rc;
}
