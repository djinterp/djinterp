/*******************************************************************************
* djinterp [desc]                                         desc_session_tests.hpp
*
*   Tests of desc's C++ face, through DTest's C face (test_suite.h), so that
* they build and run at every level from C++98: the face itself; a receiver
* written in C++, and the C boundary it crosses; and the stack spoken to through
* the face, line for line against the same conversation through C.
*
* HOW TO USE
* ----------
*   The runner calls each section with its suite.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. C++98 or later; the lambda forms are
* tested from C++11.
*
*
* requires:  C++20
* path:      /tests/djinterp/cpp/desc/desc_session_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SECTIONS
    --------
    1.  d_tests_desc_face
    2.  d_tests_desc_receiver
    3.  d_tests_desc_stack
    4.  d_tests_desc_object
*/

#ifndef DJINTERP_TESTS_DESC_SESSION_HPP
#define DJINTERP_TESTS_DESC_SESSION_HPP 1

// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


//==============================================================================
// 1.  SECTIONS
//==============================================================================

// 1.1    d_tests_desc_face
//------------------------------------------------------------------------------
/**
 * @brief Adds the C++ face's section of the suite: its sessions, ties, reader,
 *        terms and lexicons, its own block of tests.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_face(
    struct dj_test_suite* _suite
);

// 1.2    d_tests_desc_receiver
//------------------------------------------------------------------------------
/**
 * @brief Adds the C++ receivers' section of the suite: the tally, lambdas and
 *        the pack, its own block of tests.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_receiver(
    struct dj_test_suite* _suite
);

// 1.3    d_tests_desc_stack
//------------------------------------------------------------------------------
/**
 * @brief Adds the minimum stack's C++ section of the suite: its face and its
 *        parity with C, its own block of tests.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_stack(
    struct dj_test_suite* _suite
);

// 1.4    d_tests_desc_object
//------------------------------------------------------------------------------
/**
 * @brief Adds the C++ hierarchy and typed views: DObject and DMeta, hooks
 *        overridden in C++, features<L>, constructions as handles, sources.
 *
 * @param[in,out] _suite  the suite.
 */
void
d_tests_desc_object(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_DESC_SESSION_HPP
