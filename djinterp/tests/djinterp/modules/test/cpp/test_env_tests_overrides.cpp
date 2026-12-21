/*******************************************************************************
* djinterp [test]                                   test_env_tests_overrides.cpp
*
* The test-framework environment headers' C++ suite, block "overrides": flags
* pre-defined before any header is read, read in C++.
*   This translation unit defines its own answers first, the way a build does
* with -D: a GoogleTest of 1.12, a Catch2 of the v3 line with its probe off,
* a CppUnit of unknown version and a doctest, all present.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_env_tests_overrides.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

// the answers this translation unit gives, before any header is read
#define D_ENV_GTEST_HAS_HEADER              1
#define D_ENV_GTEST_VERSION_MAJOR           1
#define D_ENV_GTEST_VERSION_MINOR           12
#define D_ENV_GTEST_VERSION_PATCH           1
#define D_ENV_CATCH2_HAS_V3_HEADER          1
#define D_ENV_CATCH2_HAS_V2_HEADER          0
#define D_CFG_ENV_CATCH2_PROBE_VERSION      0
#define D_ENV_CPPUNIT_HAS_HEADER            1
#define D_ENV_DOCTEST_HAS_HEADER            1

#include "./test_env_tests.hpp"  // corresponding header


/*
d_tests_test_env_cpp_override_levels
  A pre-defined version or line sets the C++ level, and availability follows
it.
  Tests the following:
  - GoogleTest 1.12 needs C++11, and is available from it
  - Catch2's v3 line, its version unknown, needs C++14
  - CppUnit, its version unknown, needs C++11; doctest needs C++11
*/
bool
d_tests_test_env_cpp_override_levels(void)
{
    D_TEST_REQUIRE(D_ENV_GTEST_VERSION == D_ENV_TEST_VERSION_ENCODE(1, 12, 1));
    D_TEST_REQUIRE(D_ENV_GTEST_CPP_LEVEL == 11);
    D_TEST_REQUIRE(D_ENV_GTEST_AVAILABLE ==
                   (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0));

    D_TEST_REQUIRE(D_ENV_CATCH2_VERSION == 0);
    D_TEST_REQUIRE(D_ENV_CATCH2_LINE == 3);
    D_TEST_REQUIRE(D_ENV_CATCH2_CPP_LEVEL == 14);
    D_TEST_REQUIRE(D_ENV_CATCH2_AVAILABLE ==
                   (D_ENV_LANG_IS_CPP14_OR_HIGHER ? 1 : 0));

    D_TEST_REQUIRE(D_ENV_CPPUNIT_CPP_LEVEL == 11);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_AVAILABLE ==
                   (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_DOCTEST_AVAILABLE ==
                   (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0));

    return true;
}
