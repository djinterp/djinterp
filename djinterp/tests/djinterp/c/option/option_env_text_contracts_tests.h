/*******************************************************************************
* djinterp [option]                            option_env_text_contracts_tests.h
*
*   The environment's text contracts, in DTest's C face: what option_env.h
* says of the text it reads and writes, held to its words over random scripts
* and values.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_env_text_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_OPTION_ENV_TEXT_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_OPTION_ENV_TEXT_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the environment's text section to a suite: option, under its
 *        module, a test for each promise about text.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_option_env_text_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_OPTION_ENV_TEXT_CONTRACTS_TESTS_H
