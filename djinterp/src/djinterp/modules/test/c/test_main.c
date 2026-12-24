/*******************************************************************************
* djinterp [test]                                                    test_main.c
*
* The main djinterp_c_test_main gives a program: it runs every test the
* program registers (test_register.h), reading the command line as any run
* does.
*   A library of this one unit, so a suite of registered tests is its tests
* and nothing else; its section is read here, in the executable, which a
* shared DTest cannot do for it.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/test/c/test_main.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// djinterp: test_suite.h, for D_TEST_MAIN
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"


/*
main
  Every registered test, run once.
*/
D_TEST_MAIN
