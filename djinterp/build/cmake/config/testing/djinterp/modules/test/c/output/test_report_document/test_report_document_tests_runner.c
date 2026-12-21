/*******************************************************************************
* djinterp [test.output]                     test_report_document_tests_runner.c
*
* The runner for DTest's C documents' suite: one module spec, the suite's
* own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/modules/test/c/output/test_report_document/test_report_document_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#define DTEST_SPEC_MODE  // the suite header's provider face

// djinterp
#include "./test_report_document_tests.h"  // d_tests_test_report_document_spec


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
        { d_tests_test_report_document_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "test_report_document unit tests",
                              modules,
                              1);
}
