/*******************************************************************************
* djinterp [desc]                                    desc_core_contracts_tests.h
*
*   desc's core contracts, in DTest's C face: desc_facts.h's sinks, emitting,
* nesting and running; desc_machines.h's machines, collecting and replaying,
* and describing to a stream; desc_units.h's prose, its buffer and its
* options. Where c_desc_tests checks what desc writes, this suite checks each
* function's own promises, null arguments and limits among them. It has one
* section, its entry point, and the runner in its CMake leaf makes the suite
* and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_core_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DESC_CORE_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_DESC_CORE_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds desc's core contracts to a suite: desc, under its module, a
 *        test for each part of the three headers and a check for each
 *        promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_core_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DESC_CORE_CONTRACTS_TESTS_H
