/*******************************************************************************
* djinterp [cpp][desc]                                    desc_session_tests.hpp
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
*   None.
*
* CONFIGURATION
* -------------
*   None. C++98 or later; the lambda forms are tested from C++11.
*
*
* path:      /tests/djinterp/cpp/desc/desc_session_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.24
*                                                            revised: 2026.11.25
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

// d_tests_desc_face, d_tests_desc_receiver, d_tests_desc_stack
//   functions: the face's sections, each its own block of tests.
void d_tests_desc_face(struct dj_test_suite* _suite);
void d_tests_desc_receiver(struct dj_test_suite* _suite);
void d_tests_desc_stack(struct dj_test_suite* _suite);

// d_tests_desc_object
//   function: the C++ hierarchy and typed views: DObject and DMeta, hooks
// overridden in C++, features<L>, constructions as handles, sources.
void d_tests_desc_object(struct dj_test_suite* _suite);


#endif  // DJINTERP_TESTS_DESC_SESSION_HPP
