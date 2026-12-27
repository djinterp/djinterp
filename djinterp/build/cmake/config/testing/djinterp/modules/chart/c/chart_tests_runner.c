/*******************************************************************************
* djinterp [chart]                                          chart_tests_runner.c
*
* The runner for the charts' suite: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/chart/c/chart_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./chart_tests.h"  // d_tests_chart_spec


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
        { d_tests_chart_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "chart unit tests",
                              modules,
                              1);
}
