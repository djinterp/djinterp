/*******************************************************************************
* djinterp [log]                                           log_contracts_tests.h
*
*   The log's contracts, in DTest's C face: log.h's and log_options.h's
* functions, each as its header documents it, null and edge arguments among
* them: levels, codes and their keys, OpenTelemetry's names, records, a
* body cut short, the writers' values, failures counted, and the djin's
* registration. Where log_tests.c checks what the log writes, this suite
* checks each function's own promises. It has one section, its entry point,
* and the runner in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/log/log_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_LOG_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_LOG_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the log's contracts to a suite: log, under its module, a test
 *        for each part of the two headers and a check for each promise.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_log_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_LOG_CONTRACTS_TESTS_H
