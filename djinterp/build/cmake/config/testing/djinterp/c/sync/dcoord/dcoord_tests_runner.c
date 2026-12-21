/*******************************************************************************
* djinterp [sync]                                          dcoord_tests_runner.c
*
* The runner for dcoord.h's suite: one module spec, the
* suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/sync/dcoord/dcoord_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.09
*                                                            revised: 2026.12.21
*******************************************************************************/

#define DTEST_SPEC_MODE  // the suite header's provider face

// djinterp
#include "./dcoord_tests.h"  // d_tests_dcoord_spec


/*
main
  The runner: one module spec, the suite's own.
*/
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] =
        { d_tests_dcoord_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "dcoord unit tests",
                              modules,
                              1);
}
