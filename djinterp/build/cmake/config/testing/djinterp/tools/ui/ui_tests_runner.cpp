/*******************************************************************************
* djinterp [tools]                                           ui_tests_runner.cpp
*
* The runner of djinterp::ui's suite: its module handed to DTest's C face,
* and nothing else.
*
*
* requires:  C++17 <--> C++23
* path:      /build/cmake/config/testing/djinterp/tools/ui/ui_tests_runner.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.07
*                                                            revised: 2026.12.21
*******************************************************************************/
// djinterp
#include "../../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest
#include "../../../../../../../tests/djinterp/tools/ui/ui_tests.hpp"  // the suite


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
        &d_tests_ui_module
    };

    return d_test_run_modules(_argc,
                              _argv,
                              "djinterp::ui",
                              MODULES,
                              1u);
}
