/*******************************************************************************
* djinterp [text]                                     text_region_tests_runner.c
*
* The runner for c/text/text_region's suite: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/text/text_region/text_region_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.20
*                                                            revised: 2026.12.21
*******************************************************************************/
// DTEST_SPEC_MODE
//   constant: the suite header's provider face, chosen before it is
// included.
#define DTEST_SPEC_MODE
// djinterp
#include "text_region_tests.h"  // d_tests_text_region_spec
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
        { d_tests_text_region_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "text_region unit tests",
                              modules,
                              1);
}
