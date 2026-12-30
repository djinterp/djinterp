/*******************************************************************************
* djinterp [option]                                option_diff_contracts_tests.h
*
*   The difference's contracts, in DTest's C face: option_diff_common.h's
* functions, each held to its header's words.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_diff_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_OPTION_DIFF_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_OPTION_DIFF_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the difference's section to a suite: option, under its module,
 *        a test for each part of option_diff_common.h and a check for each
 *        promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_option_diff_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_OPTION_DIFF_CONTRACTS_TESTS_H
