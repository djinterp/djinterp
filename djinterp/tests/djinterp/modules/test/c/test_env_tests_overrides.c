/*******************************************************************************
* djinterp [test]                                     test_env_tests_overrides.c
*
* The test-framework environment headers' suite, block "overrides": flags
* pre-defined before any header is read.
*   This translation unit defines its own answers first, the way a build does
* with -D, so that what it checks holds wherever it runs, whatever is
* installed: a GoogleTest of 1.17, a Catch2 of the v2 line, a CppUnit of 1.13
* and a cmocka of 2.0.2 present, Criterion and Boost.Test absent, Unity
* present, and the version probes of Catch2, Boost.Test and cmocka off.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_env_tests_overrides.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/

// the answers this translation unit gives, before any header is read
#define D_ENV_GTEST_HAS_HEADER              1
#define D_ENV_GTEST_HAS_GMOCK_HEADER        0
#define D_ENV_GTEST_VERSION_MAJOR           1
#define D_ENV_GTEST_VERSION_MINOR           17
#define D_ENV_CATCH2_HAS_V3_HEADER          0
#define D_ENV_CATCH2_HAS_V2_HEADER          1
#define D_CFG_ENV_CATCH2_PROBE_VERSION      0
#define D_ENV_CPPUNIT_HAS_HEADER            1
#define D_ENV_CPPUNIT_VERSION_MAJOR         1
#define D_ENV_CPPUNIT_VERSION_MINOR         13
#define D_ENV_BOOST_TEST_HAS_HEADER         0
#define D_CFG_ENV_BOOST_TEST_PROBE_VERSION  0
#define D_ENV_CRITERION_HAS_HEADER          0
#define D_ENV_UNITY_HAS_HEADER              1
#define D_ENV_CMOCKA_HAS_HEADER             1
#define D_ENV_CMOCKA_VERSION_MAJOR          2
#define D_ENV_CMOCKA_VERSION_MINOR          0
#define D_ENV_CMOCKA_VERSION_PATCH          2
#define D_CFG_ENV_CMOCKA_PROBE_VERSION      0

#include "./test_env_tests.h"  // corresponding header


/*
d_tests_test_env_override_taken
  A pre-defined flag is the flag.
  Tests the following:
  - the pre-defined presence flags read as defined
  - GoogleTest's, CppUnit's and cmocka's versions are the pre-defined ones
  - with their probes off and nothing included, Catch2's and Boost.Test's
    versions read 0
*/
bool
d_tests_test_env_override_taken(void)
{
    D_TEST_REQUIRE(D_ENV_GTEST_HAS_HEADER == 1);
    D_TEST_REQUIRE(D_ENV_GTEST_HAS_GMOCK_HEADER == 0);
    D_TEST_REQUIRE(D_ENV_CATCH2_HAS_HEADER == 1);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_HAS_HEADER == 1);
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_HAS_HEADER == 0);
    D_TEST_REQUIRE(D_ENV_CRITERION_HAS_HEADER == 0);
    D_TEST_REQUIRE(D_ENV_UNITY_HAS_HEADER == 1);
    D_TEST_REQUIRE(D_ENV_CMOCKA_HAS_HEADER == 1);

    D_TEST_REQUIRE(D_ENV_GTEST_VERSION == D_ENV_TEST_VERSION_ENCODE(1, 17, 0));
    D_TEST_REQUIRE(D_ENV_GTEST_VERSION_KNOWN == 1);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_VERSION ==
                   D_ENV_TEST_VERSION_ENCODE(1, 13, 0));
    D_TEST_REQUIRE(D_ENV_CMOCKA_VERSION == D_ENV_TEST_VERSION_ENCODE(2, 0, 2));

    D_TEST_REQUIRE(D_ENV_CATCH2_VERSION == 0);
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_VERSION == 0);

    return true;
}

/*
d_tests_test_env_override_derived
  What derives from a pre-defined flag follows it.
  Tests the following:
  - GoogleTest 1.17 needs C++17, and is available only there; GoogleMock,
    its header absent, is not
  - Catch2, a v2 header alone and its version unknown, is the v2 line and
    needs C++11
  - CppUnit 1.13 needs any C++, and is available exactly in C++
  - cmocka 2.0.2 is the 2.x line, and needs the C99-or-C++11 level
  - Criterion and Boost.Test, absent, are not available; Unity is
*/
bool
d_tests_test_env_override_derived(void)
{
    D_TEST_REQUIRE(D_ENV_GTEST_CPP_LEVEL == 17);
    D_TEST_REQUIRE(D_ENV_GTEST_LANG_OK ==
                   (D_ENV_LANG_IS_CPP17_OR_HIGHER ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_GTEST_AVAILABLE == D_ENV_GTEST_LANG_OK);
    D_TEST_REQUIRE(D_ENV_GTEST_GMOCK_AVAILABLE == 0);

    D_TEST_REQUIRE(D_ENV_CATCH2_LINE == 2);
    D_TEST_REQUIRE(D_ENV_CATCH2_CPP_LEVEL == 11);
    D_TEST_REQUIRE(D_ENV_CATCH2_AVAILABLE ==
                   (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0));

    D_TEST_REQUIRE(D_ENV_CPPUNIT_CPP_LEVEL == 98);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_AVAILABLE == (D_ENV_LANG_USING_CPP ? 1 : 0));

    D_TEST_REQUIRE(D_ENV_CMOCKA_LINE == 2);
    D_TEST_REQUIRE(D_ENV_CMOCKA_LANG_OK == D_ENV_TEST_LANG_C99_OR_CPP11);
    D_TEST_REQUIRE(D_ENV_CMOCKA_AVAILABLE == D_ENV_TEST_LANG_C99_OR_CPP11);

    D_TEST_REQUIRE(D_ENV_CRITERION_AVAILABLE == 0);
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_AVAILABLE == 0);
    D_TEST_REQUIRE(D_ENV_UNITY_AVAILABLE == 1);

    return true;
}

/*
d_tests_test_env_override_rollup
  The roll-up reads the framework headers' flags, pre-defined or not.
  Tests the following:
  - the present set holds GoogleTest, Catch2, CppUnit, Unity and cmocka,
    and not GoogleMock, Boost.Test or Criterion
  - the available set holds Unity, and each C++ framework exactly where its
    level holds
*/
bool
d_tests_test_env_override_rollup(void)
{
    const long present   = D_ENV_TEST_FRAMEWORKS_PRESENT;
    const long available = D_ENV_TEST_FRAMEWORKS_AVAILABLE;

    D_TEST_REQUIRE((present & D_ENV_TEST_FW_GTEST) != 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_CATCH2) != 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_CPPUNIT) != 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_UNITY) != 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_CMOCKA) != 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_GMOCK) == 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_BOOST_TEST) == 0);
    D_TEST_REQUIRE((present & D_ENV_TEST_FW_CRITERION) == 0);

    D_TEST_REQUIRE((available & D_ENV_TEST_FW_UNITY) != 0);
    D_TEST_REQUIRE( ((available & D_ENV_TEST_FW_GTEST) != 0) ==
                    (D_ENV_LANG_IS_CPP17_OR_HIGHER ? 1 : 0) );
    D_TEST_REQUIRE( ((available & D_ENV_TEST_FW_CATCH2) != 0) ==
                    (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0) );
    D_TEST_REQUIRE( ((available & D_ENV_TEST_FW_CPPUNIT) != 0) ==
                    (D_ENV_LANG_USING_CPP ? 1 : 0) );

    return true;
}
