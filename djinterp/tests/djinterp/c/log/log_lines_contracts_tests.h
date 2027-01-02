/*******************************************************************************
* djinterp [log]                                     log_lines_contracts_tests.h
*
*   The log's lines, in DTest's C face: whatever a record holds, each of the
* log's own writers makes one line of it.
*
*
* requires:  C17
* path:      /tests/djinterp/c/log/log_lines_contracts_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.29
*                                                            revised: 2026.12.29
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_LOG_LINES_CONTRACTS_TESTS_H
#define DJINTERP_TESTS_C_LOG_LINES_CONTRACTS_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/**
 * @brief Adds the log's lines to a suite: log, under its module, a test for
 *        what a line may hold, one for a byte that is not UTF-8, and one for
 *        random records.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_log_lines_contracts(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_LOG_LINES_CONTRACTS_TESTS_H
