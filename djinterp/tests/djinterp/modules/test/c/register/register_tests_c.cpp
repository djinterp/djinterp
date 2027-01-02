/*******************************************************************************
* djinterp [test]                                           register_tests_c.cpp
*
* A registered test in C++, which a static object's constructor enters: in
* the module and block of register_tests_a.c's, so it runs among them, after
* them by its file's name. In C++11 and later, a typed test, a case a type,
* in a block of its own.
*
*
* requires:  C++98 <--> C++26
* path:      /tests/djinterp/modules/test/c/register/register_tests_c.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.26
*******************************************************************************/
#define D_TEST_MODULE registered  // this file's module
// djinterp
#include "./register_tests.h"  // d_tests_register_ran


D_TEST(alpha, c_cpp, "a C++ test in block alpha")
{
    D_TEST_EXPECT(sizeof(int) >= 2u);

    return d_tests_register_ran(6);
}

#if D_ENV_LANG_IS_CPP11_OR_HIGHER
D_TEST_TYPED(typed, sized, "each type has a size", int, double)
{
    D_TEST_EXPECT(sizeof(TypeParam) >= sizeof(int));

    return d_tests_register_ran(11);
}
#endif  // C++11

/*
d_tests_register_typed
  The typed test's cases, where it is built.
*/
size_t
d_tests_register_typed(void)
{
#if D_ENV_LANG_IS_CPP11_OR_HIGHER
    return 2u;
#else
    return 0u;
#endif  // C++11
}
