/*******************************************************************************
* djinterp [re_std]                                     numeric_tests_runner.cpp
*
* The runner for re_std's <numeric> suite: one module spec, the suite's own,
* run by DTest's C face.
*
*
* requires:  C++11
* path:      /build/cmake/config/testing/re_std/cpp/numeric/numeric_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

// djinterp
#include "restd_numeric_tests.hpp"  // restd_numeric_tests_spec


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
    {
        restd_numeric_tests_spec()
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "re_std numeric unit tests",
                              modules,
                              1);
}
