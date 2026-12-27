/*******************************************************************************
* djinterp [chart]                                        chart_tests_runner.cpp
*
* The runner for the charts' C++ suite: one module spec, the suite's own, run
* through DTest's C face, so that the same runner serves every level from C++11.
*
*
* requires:  C++11 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/chart/cpp/chart_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.26
*                                                            revised: 2026.12.26
*******************************************************************************/
// djinterp
#include "./chart_tests.hpp"  // tests_chart_spec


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
        { ::djinterp::testing::tests_chart_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "chart (C++) unit tests",
                              modules,
                              1);
}
