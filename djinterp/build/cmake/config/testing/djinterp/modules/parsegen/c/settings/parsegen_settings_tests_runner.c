/*******************************************************************************
* djinterp [parsegen]                           parsegen_settings_tests_runner.c
*
* The runner for parsegen's settings suite: its options and its spec.
*   It defines DTEST_SPEC_MODE before the suite header, which then gives it
* the tests and the spec provider (test_suite.h 3.2).
*
*
* requires:  C99 <--> C23
* path:      /build/cmake/config/testing/djinterp/modules/parsegen/c/settings/parsegen_settings_tests_runner.c
* link(s):   /docs/djinterp/c/option/knob_and_option.html
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.27
*                                                            revised: 2026.12.28
*******************************************************************************/
// DTEST_SPEC_MODE
//   macro: the suite header's provider face, which declares the spec and not
// the fixtures.
#define DTEST_SPEC_MODE
// djinterp
#include "./parsegen_settings_tests.h"  // d_tests_parsegen_settings_spec


/**
 * @brief The runner: the spec's one module, run as the command line asks.
 *
 * @param[in] _argc  the count of arguments.
 * @param[in] _argv  the arguments, which choose what runs and how.
 * @return the process's exit code, as d_test_run_modules gives it.
 */
int
main(
    int   _argc,
    char* _argv[]
)
{
    const struct dj_test_module_spec* modules[1] = {0};

    modules[0] = d_tests_parsegen_settings_spec();

    return d_test_run_modules(_argc,
                              _argv,
                              "parsegen/settings.h: the djin parsegen",
                              modules,
                              1u);
}
