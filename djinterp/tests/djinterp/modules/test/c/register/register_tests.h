/*******************************************************************************
* djinterp [test]                                               register_tests.h
*
* What the registered tests of test_register.h's suite share: a log of the
* tests that ran, in the order they ran, which the checks read.
*   Each test notes its number as it runs. The suite's files register tests
* in two modules, one named by the file and one the program's, in blocks
* that gather tests from several files, C and C++, so the run's order and
* the trees it is made into can be checked; a contract's instance, a block
* of its own; and in C++11, a typed test, a case a type.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /tests/djinterp/modules/test/c/register/register_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/

#ifndef DJINTERP_TESTS_REGISTER_TESTS_H
#define DJINTERP_TESTS_REGISTER_TESTS_H 1

// std
#include <stddef.h>  // size_t
// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST


D_EXTERN_C_BEGIN

/**
 * @brief Notes that a test ran.
 *
 * @param[in] _number  its number.
 * @return `true`, for the test to return.
 */
bool
d_tests_register_ran(
    int _number
);

/**
 * @brief Whether delta/fails_when_asked fails: false until the checks ask.
 *
 * @param[in] _fail  whether it fails.
 */
void
d_tests_register_fail(
    bool _fail
);

/**
 * @brief Whether delta/fails_when_asked was asked to fail.
 *
 * @return `true` when it was.
 */
bool
d_tests_register_failing(void);

/**
 * @brief Forgets every test that ran.
 */
void
d_tests_register_forget(void);

/**
 * @brief How many tests ran, and their numbers in order.
 *
 * @param[out] _numbers  receives a pointer to them; may be `NULL`.
 * @return how many.
 */
size_t
d_tests_register_log(
    const int** _numbers
);

/**
 * @brief How many types the C++ file's typed test registers: its cases.
 *
 * @return 2 where it is built (C++11 and later), else 0.
 */
size_t
d_tests_register_typed(void);

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_REGISTER_TESTS_H
