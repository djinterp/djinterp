/*******************************************************************************
* djinterp [interp]                                         awk_tests_runner.cpp
*
* The runner of the suite of awk's djin, run through the interpreter: its
* module handed to DTest's C face, and nothing else.
*
*
* requires:  C++11 <--> C++23
* path:      /build/cmake/config/testing/djinterp/modules/interp/cpp/skeleton/awk_tests_runner.cpp
* link(s):   /docs/djinterp/modules/interp/cpp/DESIGN.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.30
*******************************************************************************/
// djinterp
#include "../../../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "../../../../../../../../../tests/djinterp/modules/interp/cpp/awk_tests.hpp"  // the suite


/*
main
  The suite's one module, run as the command line asks; its status is the
suite's.
*/
int
main(
    int    _argc,
    char** _argv
)
{
    static const struct dj_test_module_spec* const MODULES[] =
    {
        &dj_tests_interp_awk_module
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp interpreter awk",
                              MODULES,
                              1u);
}
