/*******************************************************************************
* djinterp [db]                                           postgres_stubs_tests.h
*
*   The suite of modules/db/c/postgres: the layer built without its client, in
* DTest's C face. It has one section, its entry point, and the runner in its
* CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/postgres/postgres_stubs_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DB_POSTGRES_STUBS_TESTS_H
#define DJINTERP_TESTS_C_DB_POSTGRES_STUBS_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/*
d_tests_postgres_stubs
  section: every test of the suite, under its module, each test in the
block of the header it tests.
*/
void d_tests_postgres_stubs(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DB_POSTGRES_STUBS_TESTS_H
