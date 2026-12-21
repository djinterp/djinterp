/*******************************************************************************
* djinterp [test]                                      test_env_tests_runner.cpp
*
* The runner for the test-framework environment headers' C++ suite: options
* and nothing else.
*   It defines DTEST_SPEC_MODE before the suite header, which then gives it the
* spec provider, and hands the spec to d_test_run_modules, DTest's C face,
* which reads the command line, runs every test and returns the exit code.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/djinterp/modules/test/cpp/test_env/test_env_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#define DTEST_SPEC_MODE  // the suite header's provider face
// djinterp
#include "./test_env_tests.hpp"  // d_tests_test_env_cpp_spec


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
        { d_tests_test_env_cpp_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "test framework env unit tests (C++)",
                              modules,
                              1);
}
