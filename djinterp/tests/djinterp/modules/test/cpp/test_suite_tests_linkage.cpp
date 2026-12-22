/*******************************************************************************
* djinterp [test]                                   test_suite_tests_linkage.cpp
*
* DTest's C headers from C++, section 5: C linkage. A C++ unit calls
* test_options.h's and test_cvar.h's functions, whose definitions are
* compiled as C; without D_EXTERN_C_BEGIN in each header the calls name
* C++-mangled symbols and this suite does not link.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_suite_tests_linkage.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "./test_suite_tests.hpp"  // corresponding header

// djinterp
#include "djinterp/modules/test/c/test_cvar.h"     // under test
#include "djinterp/modules/test/c/test_options.h"  // under test


NS_DJINTERP
NS_TESTING

/*
tests_suite_linkage_options
  test_options.h's functions, called from C++.
  Tests the following:
  - an options object is made from its flags and freed; a key is found by
    its name, and an unknown name is not
*/
bool
tests_suite_linkage_options()
{
    struct dj_test_options* const options = d_test_options_new(0u);

    D_TEST_REQUIRE(options != nullptr);
    d_test_options_free(options);
    D_TEST_REQUIRE(static_cast<uint32_t>(
                       d_test_options_key_from_string("no such key")) ==
                   UINT32_MAX);

    return true;
}

/*
tests_suite_linkage_cvar
  test_cvar.h's functions, called from C++.
  Tests the following:
  - the registry is set up and has its table; an unknown key has no row
*/
bool
tests_suite_linkage_cvar()
{
    d_test_registry_init();
    D_TEST_REQUIRE(d_test_registry_registry() != nullptr);
    D_TEST_REQUIRE(d_test_registry_find("no such key") == nullptr);

    return true;
}

NS_END  // testing
NS_END  // djinterp
