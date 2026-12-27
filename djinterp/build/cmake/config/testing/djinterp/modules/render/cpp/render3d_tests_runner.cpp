/*******************************************************************************
* djinterp [render]                                    render3d_tests_runner.cpp
*
* The runner of render3d's suite: its module handed to DTest's C face, and
* nothing else.
*
*
* requires:  C++17 <--> C++26
* path:      /build/cmake/config/testing/djinterp/modules/render/cpp/render3d_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// djinterp
#include "../../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "../../../../../../../../tests/djinterp/modules/render/cpp/render3d_tests.hpp"  // the suite


/**
 * @brief Runs the suite's one module, as the command line asks.
 *
 * @param[in]     _argc  the argument count.
 * @param[in,out] _argv  the arguments.
 * @return the suite's status: DTest's exit status.
 */
int
main(
    int    _argc,
    char** _argv
)
{
    static const struct dj_test_module_spec* const MODULES[] =
    {
        &d_tests_render3d_module
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "render3d",
                              MODULES,
                              1u);
}
