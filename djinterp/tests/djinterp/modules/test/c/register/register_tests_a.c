/*******************************************************************************
* djinterp [test]                                             register_tests_a.c
*
* Registered tests in a module the file names: block beta first, then two
* in block alpha, written after the one that runs first, so the run's order
* is read from the lines, not the order of writing.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/test/c/register/register_tests_a.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#define D_TEST_MODULE registered  // this file's module
// djinterp
#include "./register_tests.h"  // d_tests_register_ran


D_TEST(beta, b_one, "the only test in block beta")
{
    D_TEST_EXPECT(1 + 1 == 2);

    return d_tests_register_ran(7);
}

D_TEST(alpha, a_two, "the first in block alpha, by its line")
{
    D_TEST_EXPECT(true);

    return d_tests_register_ran(4);
}

D_TEST(alpha, a_one, "the second in block alpha, by its line")
{
    D_TEST_REQUIRE(2 > 1);

    return d_tests_register_ran(5);
}
