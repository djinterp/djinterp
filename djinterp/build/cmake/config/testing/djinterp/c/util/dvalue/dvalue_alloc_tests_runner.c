/*******************************************************************************
* djinterp [utility]                                 dvalue_alloc_tests_runner.c
*
* The runner for c/util/dvalue's white-box suite: one module spec, its own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/util/dvalue/dvalue_alloc_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face

// djinterp
#include "dvalue_alloc_tests.h"  // d_tests_dvalue_alloc_spec
#include "../../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // dj_test_module_spec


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
        { d_tests_dvalue_alloc_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "dvalue allocation tests",
                              modules,
                              1);
}
