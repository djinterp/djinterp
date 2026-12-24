/*******************************************************************************
* djinterp [test]                                           register_tests_c.cpp
*
* A registered test in C++, which a static object's constructor enters: in
* the module and block of register_tests_a.c's, so it runs among them, after
* them by its file's name.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/test/c/register/register_tests_c.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/
#define D_TEST_MODULE registered  // this file's module
// djinterp
#include "./register_tests.h"  // d_tests_register_ran


D_TEST(alpha, c_cpp, "a C++ test in block alpha")
{
    D_TEST_EXPECT(sizeof(int) >= 2u);

    return d_tests_register_ran(6);
}
