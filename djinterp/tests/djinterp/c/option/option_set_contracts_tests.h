/*******************************************************************************
* djinterp [option]                                 option_set_contracts_tests.h
*
*   The option set's contracts, in DTest's C face: option_set_common.h's
* construction and invariants, population and removal, the lookup and column
* halves, the four relations, union and intersection, traversal, canonical
* order, size and compaction, each as its header documents it, null, short
* and refused arguments among them. Where t_option_set.c and
* t_option_set_compact.c check the set against a model, this suite checks the
* functions' own promises. It has one section, its entry point, and the runner
* in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/option/option_set_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_OPTION_SET_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_OPTION_SET_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the set's section to a suite: option, under its module, a test
 *        for each part of option_set_common.h and a check for each promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_option_set_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_OPTION_SET_CONTRACTS_TESTS_H
