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
*                                                            revised: 2026.12.22
*******************************************************************************/
// djinterp
#include "../../../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "../../../../../../../../../tests/djinterp/modules/interp/cpp/awk_tests.hpp"  // the suite


/**
 * @brief Runs the suite's one module, as the command line asks.
 *
 * @param[in]     _argc  the argument count.
 * @param[in,out] _argv  the arguments.
 * @return the suite's status.
 */
int
main(
    int    _argc,
    char** _argv
)
{
    static const struct dj_test_module_spec* const MODULES[] =
    {
        &d_tests_interp_awk_module
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp interpreter awk",
                              MODULES,
                              1u);
}
