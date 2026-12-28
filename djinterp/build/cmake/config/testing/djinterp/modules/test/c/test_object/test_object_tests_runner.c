/*******************************************************************************
* djinterp [test]                                     test_object_tests_runner.c
*
* The runner for test_object.h's and test_metadata.h's suite: options and
* nothing else.
*   It defines DTEST_SPEC_MODE before the suite header, which then gives it the
* spec provider, and hands the spec to d_test_run_modules, which reads the
* command line, runs every test and returns the exit code.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/test/c/test_object/test_object_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./test_object_tests.h"  // d_tests_test_object_spec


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
        { d_tests_test_object_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "test_object.h and test_metadata.h unit tests",
                              modules,
                              1);
}
