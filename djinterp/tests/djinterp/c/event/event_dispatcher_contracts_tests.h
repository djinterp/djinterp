/*******************************************************************************
* djinterp [event]                            event_dispatcher_contracts_tests.h
*
*   The event dispatcher's contracts, in DTest's C face:
* event_dispatcher_common.h's queue - its two initializers, enqueue and its
* refusals, the borrowed payload view, processing and what a handler may do
* to the queue in flight, clearing and disposal - and the dispatcher facade
* over it: its initializers and their failures, subscription, the mask,
* immediate and deferred delivery, the trace, staging, merge, and the
* queries, each as its header documents it, null arguments among them. Where
* t_event_core.c checks the event algebra's laws, this suite checks the
* functions' own promises. It has one section, its entry point, and the runner
* in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_dispatcher_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_EVENT_DISPATCHER_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_EVENT_DISPATCHER_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the dispatcher's section to a suite: event, under its module, a
 *        test for each part of event_dispatcher_common.h and a check for each
 *        promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_event_dispatcher_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_EVENT_DISPATCHER_CONTRACTS_TESTS_H
