/*******************************************************************************
* djinterp [test]                                             register_tests_b.c
*
* Registered tests in a file that names no module, so they run in the
* program's: one in block alpha, a block of the same name as the other
* module's, one with a time limit of its own, and one that fails when the
* checks ask it to.
*
*
* requires:  C99 <--> C23
* path:      /tests/djinterp/modules/test/c/register/register_tests_b.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
// djinterp
#include "./register_tests.h"  // d_tests_register_ran


D_TEST(alpha, b_first, "a test in the program's module")
{
    D_TEST_EXPECT(true);

    return d_tests_register_ran(1);
}

D_TEST_TIMEOUT(gamma, slow_enough, "a test with a limit of its own", 5000u)
{
    D_TEST_EXPECT(true);

    return d_tests_register_ran(3);
}

D_TEST(delta, fails_when_asked, "a failure fails the run")
{
    (void)d_tests_register_ran(2);
    D_TEST_REQUIRE(!d_tests_register_failing());

    return true;
}
