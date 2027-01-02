/*******************************************************************************
* djinterp [test]                                             beside_tests_off.c
*
* Tests that are not built: with D_CFG_TEST_ENABLED 0, D_TEST and
* D_TEST_BESIDE check their bodies and register nothing, so neither test
* here is in the run, and nothing of DTest's library is called from this
* file. beside_tests_main.c says so.
*
*
* requires:  C99
* path:      /tests/djinterp/modules/test/c/beside/beside_tests_off.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#define D_CFG_TEST_ENABLED 0
#define D_TEST_MODULE beside
#include "../../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST


int beside_half(int _value);

// the code under test
int
beside_half(
    int _value
)
{
    return _value / 2;
}

// tests that are checked and not built
D_TEST(half, halves, "half halves a number")
{
    D_TEST_REQUIRE_EQ_INT(beside_half(42), 21);

    return true;
}

D_TEST_BESIDE(half, rounds, "half rounds toward zero")
{
    D_TEST_REQUIRE_EQ_INT(beside_half(-3), -1);

    return true;
}
