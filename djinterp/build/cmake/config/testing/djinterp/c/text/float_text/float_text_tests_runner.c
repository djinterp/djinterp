/*******************************************************************************
* djinterp [text]                                      float_text_tests_runner.c
*
* The runner for c/text/float_text.h's suite: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/text/float_text/float_text_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "float_text_tests.h"  // d_tests_float_text_spec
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
        { d_tests_float_text_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "float_text unit tests",
                              modules,
                              1);
}
