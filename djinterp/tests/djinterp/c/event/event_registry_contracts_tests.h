/*******************************************************************************
* djinterp [event]                              event_registry_contracts_tests.h
*
*   The event registry's contracts, in DTest's C face:
* event_registry_common.h's functions, each as its header documents it, null
* arguments and limits among them. Where t_event_core.c checks the
* registry's laws - the monoid, run, the fused word's coherence - this suite
* checks each function's own promises. It has one section, its entry point,
* and the runner in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_registry_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_EVENT_REGISTRY_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_EVENT_REGISTRY_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the registry's contracts to a suite: event, under its module, a
 *        test for each part of the header and a check for each promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_event_registry_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_EVENT_REGISTRY_CONTRACTS_TESTS_H
