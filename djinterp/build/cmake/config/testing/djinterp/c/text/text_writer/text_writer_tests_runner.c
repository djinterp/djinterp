/*******************************************************************************
* djinterp [text]                                     text_writer_tests_runner.c
*
* The runner for text_writer's suite: one module spec, the suite's own.
*
*
* requires:  C17
* path:      /build/cmake/config/testing/djinterp/c/text/text_writer/text_writer_tests_runner.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./text_writer_tests.h"  // d_tests_text_writer_spec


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
        { d_tests_text_writer_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "text_writer unit tests",
                              modules,
                              1);
}
