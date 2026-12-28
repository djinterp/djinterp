/*******************************************************************************
* djinterp [test]                                              beside_tests_on.c
*
* Tests beside the code, as a production source holds them: a function and
* its tests, D_TEST_BESIDE, in one file. The leaf defines D_TESTING, so they
* register.
*
*
* requires:  C99
* path:      /tests/djinterp/modules/test/c/beside/beside_tests_on.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#define D_TEST_MODULE beside
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_BESIDE


int beside_twice(int _value);

// the code under test
int
beside_twice(
    int _value
)
{
    return 2 * _value;
}

// its tests, beside it
D_TEST_BESIDE(twice, doubles, "twice doubles a number")
{
    D_TEST_REQUIRE_EQ_INT(beside_twice(21), 42);

    return true;
}

D_TEST_BESIDE_TIMEOUT(twice, negatives, "twice keeps the sign", 5000)
{
    D_TEST_REQUIRE_EQ_INT(beside_twice(-3), -6);

    return true;
}
