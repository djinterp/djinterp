/*******************************************************************************
* djinterp [interp]                                                 djin_tests.c
*
*   The suite's aggregation: the set's tests, the text's, then the call's.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/interp/c/djin_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.11
*                                                            revised: 2026.12.21
*******************************************************************************/
// std
#include <stdbool.h>  // bool
// djinterp
#include "./djin_tests.h"  // the suite's tests


/*
d_tests_djin_run_all
  Module-level aggregation: every djin test, the set's first.
  Tests the following:
  - d_tests_djin_set_all
  - d_tests_djin_text_all
  - d_tests_djin_call_all
*/
bool
d_tests_djin_run_all(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    result = ( (d_tests_djin_set_all(_suite)) &&
               (result) );
    result = ( (d_tests_djin_text_all(_suite)) &&
               (result) );
    result = ( (d_tests_djin_call_all(_suite)) &&
               (result) );

    return result;
}
