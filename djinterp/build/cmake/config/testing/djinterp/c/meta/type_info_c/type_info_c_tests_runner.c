/*******************************************************************************
* djinterp [meta]                                     type_info_c_tests_runner.c
*
* The runner for type_info_c.h's suite: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/meta/type_info_c/type_info_c_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./type_info_c_tests.h"  // d_tests_type_info_c_spec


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
        { d_tests_type_info_c_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "type information, C face, unit tests",
                              modules,
                              1);
}
