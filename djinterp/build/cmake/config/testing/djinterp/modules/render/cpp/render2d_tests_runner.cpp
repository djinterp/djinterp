/*******************************************************************************
* djinterp [render]                                    render2d_tests_runner.cpp
*
* The runner for the C++ 2D suite: one module spec, the suite's own, run through
* DTest's C face, so that the same runner serves every level from C++11.
*
*
* requires:  C++11 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/render/cpp/render2d_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
// djinterp
#include "./render2d_tests.hpp"  // tests_render2d_spec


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
        { ::djinterp::testing::tests_render2d_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "render2d (C++) unit tests",
                              modules,
                              1);
}
