/*******************************************************************************
* djinterp [parse.man]                                        man_tests_runner.c
*
* The runner for the man-page renderer's suite: its options and its spec.
*   It defines DTEST_SPEC_MODE before the suite header, which then gives it
* the tests and the spec provider (test_suite.h 3.2).
*
*
* requires:  C99 <--> C23
* path:      /build/cmake/config/testing/djinterp/modules/parse/c/man/man_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.20
*                                                            revised: 2026.12.21
*******************************************************************************/
// DTEST_SPEC_MODE
//   macro: the suite header's provider face, which declares the spec and not
// the fixtures.
#define DTEST_SPEC_MODE
// djinterp
#include "./man_tests.h"  // d_tests_parse_man_spec


/*
main
  The runner: the spec's one module, run as the command line asks; its exit
code is d_test_run_modules's.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = {0};

    modules[0] = d_tests_parse_man_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "parse/man: man-page renderer tests",
                              modules,
                              1u);
}
