/*******************************************************************************
* djinterp [utility]                              color_rgba_u8_tests_runner.cpp
*
* The runner for an 8-bit color's suite: one module spec, the suite's own, run
* through DTest's C face, so that the same runner serves every level from C++14.
*
*
* requires:  C++14 <--> C++26
* path:      /build/cmake/config/testing/djinterp/cpp/util/color/color_rgba_u8/color_rgba_u8_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
// djinterp
#include "./color_rgba_u8_tests.hpp"  // tests_color_rgba_u8_spec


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
        { ::djinterp::testing::tests_color_rgba_u8_spec() };

    return d_test_run_modules(_argc,
                              _argv,
                              "color_rgba_u8 (C++) unit tests",
                              modules,
                              1);
}
