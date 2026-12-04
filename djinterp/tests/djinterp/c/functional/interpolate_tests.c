/*******************************************************************************
* djinterp [c][functional]                                   interpolate_tests.c
*
*
* path:      /tests/djinterp/c/functional/interpolate_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.03
*                                                            revised: 2026.12.03
*******************************************************************************/
// djinterp
#include "./interpolate_tests.h"  // the sections


/*
d_tests_interpolate_run_all
  Module-level aggregation function that runs all interpolate tests.
  Executes tests for all categories:
  - the scanners
  - the engine
*/
bool d_tests_interpolate_run_all(
    struct dj_test_suite* _suite
)
{
    bool result;

    result = true;

    result = d_tests_interp_scanner_all(_suite) && result;
    result = d_tests_interp_engine_all(_suite)  && result;

    return result;
}
