/*******************************************************************************
* djinterp [option]                                   option_conformance_tests.h
*
*   The conformance suite for body-options.tex, in DTest's C face: each claim
* of the .tex's table, its stated non-properties among them, a named check.
* It has one section, its entry point, and the runner in its CMake leaf makes
* the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_conformance_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.14
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_OPTION_CONFORMANCE_TESTS_H
#define DJINTERP_TESTS_C_OPTION_CONFORMANCE_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the conformance section to a suite: option, under its module,
 *        a test for each group of the .tex's table and a check for each claim.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_option_conformance(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_OPTION_CONFORMANCE_TESTS_H
