/*******************************************************************************
* djinterp [event]                                 event_table_contracts_tests.h
*
*   The event table's contracts, in DTest's C face: event_table_common.h's
* functions, each as its header documents it, null arguments and limits
* among them. Where t_event_core.c checks the table's laws - word order,
* slot reuse, rehashing - this suite checks each function's own promises.
* It has one section, its entry point, and the runner in its CMake leaf
* makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/event/event_table_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_EVENT_TABLE_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_EVENT_TABLE_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the table's contracts to a suite: event, under its module, a
 *        test for each part of the header and a check for each promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_event_table_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_EVENT_TABLE_CONTRACTS_TESTS_H
