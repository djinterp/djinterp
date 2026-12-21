/*******************************************************************************
* djinterp [test]                                      test_env_tests_levels.cpp
*
* The test-framework environment headers' C++ suite, block "levels": each
* framework header read in C++, as detected where the suite runs.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_env_tests_levels.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_env_tests.hpp"  // corresponding header


namespace
{

// dj_internal_test_env_cpp_level_ok
//   function: whether this translation unit is C++ at the level _level names
// (98, 11, 14 or 17), from env_lang.h alone.
int
dj_internal_test_env_cpp_level_ok
(
    int _level
)
{
    switch (_level)
    {
        case 98:
            return D_ENV_LANG_USING_CPP ? 1 : 0;
        case 11:
            return D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0;
        case 14:
            return D_ENV_LANG_IS_CPP14_OR_HIGHER ? 1 : 0;
        case 17:
            return D_ENV_LANG_IS_CPP17_OR_HIGHER ? 1 : 0;
        default:
            return -1;
    }
}

}  // namespace

/*
d_tests_test_env_cpp_levels
  Each language test, read in C++.
  Tests the following:
  - this is C++, and the C99-or-C++11 level is C++11
  - each C++ framework's language test is its C++ level
  - the C frameworks' language tests: Criterion's and Check's are C++11,
    Unity's and CUnit's always hold, and cmocka's is C++11 from its 2.x line
*/
bool
d_tests_test_env_cpp_levels(void)
{
    D_TEST_REQUIRE(D_ENV_LANG_USING_CPP == 1);
    D_TEST_REQUIRE(D_ENV_TEST_LANG_C99_OR_CPP11 ==
                   (D_ENV_LANG_IS_CPP11_OR_HIGHER ? 1 : 0));

    D_TEST_REQUIRE(D_ENV_GTEST_LANG_OK ==
                   dj_internal_test_env_cpp_level_ok(D_ENV_GTEST_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_CATCH2_LANG_OK ==
                   dj_internal_test_env_cpp_level_ok(D_ENV_CATCH2_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_DOCTEST_LANG_OK ==
                   dj_internal_test_env_cpp_level_ok(D_ENV_DOCTEST_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_LANG_OK == 1);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_LANG_OK ==
                   dj_internal_test_env_cpp_level_ok(D_ENV_CPPUNIT_CPP_LEVEL));

    D_TEST_REQUIRE(D_ENV_CRITERION_LANG_OK == D_ENV_TEST_LANG_C99_OR_CPP11);
    D_TEST_REQUIRE(D_ENV_LIBCHECK_LANG_OK == D_ENV_TEST_LANG_C99_OR_CPP11);
    D_TEST_REQUIRE(D_ENV_UNITY_LANG_OK == 1);
    D_TEST_REQUIRE(D_ENV_CUNIT_LANG_OK == 1);
    D_TEST_REQUIRE(D_ENV_CMOCKA_LANG_OK ==
                   ( ((D_ENV_CMOCKA_LINE < 2) ||
                      D_ENV_TEST_LANG_C99_OR_CPP11) ? 1 : 0 ));

    return true;
}

/*
d_tests_test_env_cpp_available
  Availability in C++, framework by framework, and in the roll-up.
  Tests the following:
  - each framework is available exactly when present and its language
    test holds
  - the available set's C++ group holds exactly the C++ frameworks that
    are available
*/
bool
d_tests_test_env_cpp_available(void)
{
    long cpp_available;

    D_TEST_REQUIRE(D_ENV_GTEST_AVAILABLE ==
                   ((D_ENV_GTEST_HAS_HEADER && D_ENV_GTEST_LANG_OK) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_CATCH2_AVAILABLE ==
                   ((D_ENV_CATCH2_HAS_HEADER && D_ENV_CATCH2_LANG_OK) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_DOCTEST_AVAILABLE ==
                   ( (D_ENV_DOCTEST_HAS_HEADER &&
                      D_ENV_DOCTEST_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_AVAILABLE == D_ENV_BOOST_TEST_HAS_HEADER);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_AVAILABLE ==
                   ( (D_ENV_CPPUNIT_HAS_HEADER &&
                      D_ENV_CPPUNIT_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_UNITY_AVAILABLE == D_ENV_UNITY_HAS_HEADER);
    D_TEST_REQUIRE(D_ENV_CUNIT_AVAILABLE == D_ENV_CUNIT_HAS_HEADER);

    // the available C++ frameworks, from their own flags (as #if, the flags
    // being constants)
    cpp_available = 0;

#if D_ENV_GTEST_AVAILABLE
    cpp_available |= D_ENV_TEST_FW_GTEST;
#endif

#if D_ENV_GTEST_GMOCK_AVAILABLE
    cpp_available |= D_ENV_TEST_FW_GMOCK;
#endif

#if D_ENV_CATCH2_AVAILABLE
    cpp_available |= D_ENV_TEST_FW_CATCH2;
#endif

#if D_ENV_DOCTEST_AVAILABLE
    cpp_available |= D_ENV_TEST_FW_DOCTEST;
#endif

#if D_ENV_BOOST_TEST_AVAILABLE
    cpp_available |= D_ENV_TEST_FW_BOOST_TEST;
#endif

#if D_ENV_CPPUNIT_AVAILABLE
    cpp_available |= D_ENV_TEST_FW_CPPUNIT;
#endif

    D_TEST_REQUIRE( (D_ENV_TEST_FRAMEWORKS_AVAILABLE &
                     D_ENV_TEST_FW_CPP_GROUP) == cpp_available );

    return true;
}
