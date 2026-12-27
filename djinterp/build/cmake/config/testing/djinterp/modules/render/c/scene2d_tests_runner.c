/*******************************************************************************
* djinterp [render]                                       scene2d_tests_runner.c
*
* The runner for the scenes' suite: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/render/c/scene2d_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./scene2d_tests.h"  // d_tests_scene2d_spec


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
        { d_tests_scene2d_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "scene2d unit tests",
                              modules,
                              1);
}
