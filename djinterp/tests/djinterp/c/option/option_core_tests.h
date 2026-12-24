/*******************************************************************************
* djinterp [option]                                          option_core_tests.h
*
*   The option core's contracts, in DTest's C face: option_common.h's
* statuses, results, cells, key order, carriers, identity and slots, and
* option_override_common.h's policies, merge modes, laws and engine, each as
* its header documents it, null and short arguments among them. Where the
* conformance suite checks body-options.tex's claims, this one checks the
* functions' own promises. It has one section, its entry point, and the
* runner in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_core_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_OPTION_CORE_TESTS_H
#define DJINTERP_TESTS_C_OPTION_CORE_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the core's section to a suite: option, under its module, a test
 *        for each part of the two headers and a check for each promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_option_core(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_OPTION_CORE_TESTS_H
