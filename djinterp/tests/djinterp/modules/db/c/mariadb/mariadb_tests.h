/*******************************************************************************
* djinterp [db]                                                  mariadb_tests.h
*
*   The suite of modules/db/c/mariadb: the layer against a MariaDB or MySQL
* server, in DTest's C face. It has one section, its entry point, and the runner
* in its CMake leaf makes the suite and runs it.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/db/c/mariadb/mariadb_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.10
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_TESTS_C_DB_MARIADB_TESTS_H
#define DJINTERP_TESTS_C_DB_MARIADB_TESTS_H 1

// djinterp
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest


/*
d_tests_mariadb
  section: every test of the suite, under its module, each test in the
block of the header it tests.
*/
void d_tests_mariadb(
    struct dj_test_suite* _suite
);


#endif  // DJINTERP_TESTS_C_DB_MARIADB_TESTS_H
