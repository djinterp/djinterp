/*******************************************************************************
* djinterp [re_std]                                         any_tests_runner.cpp
*
* The runner for re_std::any's suite: one module spec, the suite's own, of
* nine blocks, run by DTest's C face.
*
*
* requires:  C++20
* path:      /build/cmake/config/testing/re_std/cpp/any/any_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "restd_any_tests.hpp"  // restd_any_tests_spec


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
    const struct dj_test_module_spec* modules[1] = { restd_any_tests_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std::any unit tests",
                              modules,
                              1);
}
