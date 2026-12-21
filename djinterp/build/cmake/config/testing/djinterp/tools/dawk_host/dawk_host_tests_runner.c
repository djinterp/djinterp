/*******************************************************************************
* djinterp [tools]                                      dawk_host_tests_runner.c
*
* The runner for dawk's host face: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/tools/dawk_host/dawk_host_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face

// djinterp
#include "dawk_host_tests.h"  // d_tests_dawk_host_spec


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
        { d_tests_dawk_host_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "dawk host unit tests",
                              modules,
                              1);
}
