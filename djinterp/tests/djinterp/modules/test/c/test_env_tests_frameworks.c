/*******************************************************************************
* djinterp [test]                                    test_env_tests_frameworks.c
*
* The test-framework environment headers' suite, block "frameworks": each
* framework header, as detected where the suite runs.
*   Whether a framework is installed differs from one machine to the next, so
* every check holds whatever the answer: a flag is 0 or 1, a rolled-up flag
* is the conjunction it names, and nothing reads as included, as this suite
* includes no framework.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_env_tests_frameworks.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_env_tests.h"  // corresponding header
// C standard library
#include <string.h>  // strcmp


// D_INTERNAL_TEST_ENV_IS_BOOL
//   macro: 1 when FLAG is 0 or 1.
#define D_INTERNAL_TEST_ENV_IS_BOOL(FLAG)                                      \
    ( ((FLAG) == 0) || ((FLAG) == 1) )

/*
d_internal_tests_test_env_cpp_level_ok
  Whether this translation unit is C++ at the level LEVEL names (98, 11, 14
or 17), from env_lang.h alone.
*/
static int
d_internal_tests_test_env_cpp_level_ok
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

/*
d_tests_test_env_cpp_frameworks
  The frameworks written for C++.
  Tests the following:
  - every presence, inclusion, language and availability flag is 0 or 1
  - each is available exactly when present and its language test holds
  - each language test is the C++ level its header names, so 0 in C
  - GoogleMock is available exactly when GoogleTest is and its header is
    present
  - none reads as included
*/
bool
d_tests_test_env_cpp_frameworks(void)
{
    // GoogleTest and GoogleMock
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_GTEST_HAS_HEADER));
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_GTEST_HAS_GMOCK_HEADER));
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_GTEST_LANG_OK));
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_GTEST_AVAILABLE));
    D_TEST_REQUIRE(
        D_ENV_GTEST_LANG_OK ==
        d_internal_tests_test_env_cpp_level_ok(D_ENV_GTEST_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_GTEST_AVAILABLE ==
                   ((D_ENV_GTEST_HAS_HEADER && D_ENV_GTEST_LANG_OK) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_GTEST_GMOCK_AVAILABLE ==
                   ( (D_ENV_GTEST_AVAILABLE &&
                      D_ENV_GTEST_HAS_GMOCK_HEADER) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_GTEST_INCLUDED == 0);
    D_TEST_REQUIRE(D_ENV_GTEST_GMOCK_INCLUDED == 0);

    // Catch2
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CATCH2_HAS_HEADER));
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CATCH2_LANG_OK));
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CATCH2_AVAILABLE));
    D_TEST_REQUIRE(D_ENV_CATCH2_HAS_HEADER ==
                   ( (D_ENV_CATCH2_HAS_V3_HEADER ||
                      D_ENV_CATCH2_HAS_V2_HEADER) ? 1 : 0 ));
    D_TEST_REQUIRE(
        D_ENV_CATCH2_LANG_OK ==
        d_internal_tests_test_env_cpp_level_ok(D_ENV_CATCH2_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_CATCH2_AVAILABLE ==
                   ((D_ENV_CATCH2_HAS_HEADER && D_ENV_CATCH2_LANG_OK) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_CATCH2_INCLUDED == 0);

    // doctest
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_DOCTEST_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_DOCTEST_CPP_LEVEL == 11);
    D_TEST_REQUIRE(
        D_ENV_DOCTEST_LANG_OK ==
        d_internal_tests_test_env_cpp_level_ok(D_ENV_DOCTEST_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_DOCTEST_AVAILABLE ==
                   ( (D_ENV_DOCTEST_HAS_HEADER &&
                      D_ENV_DOCTEST_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_DOCTEST_INCLUDED == 0);

    // Boost.Test
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_BOOST_TEST_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_CPP_LEVEL == 98);
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_LANG_OK ==
                   d_internal_tests_test_env_cpp_level_ok(
                       D_ENV_BOOST_TEST_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_AVAILABLE ==
                   ( (D_ENV_BOOST_TEST_HAS_HEADER &&
                      D_ENV_BOOST_TEST_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_INCLUDED == 0);

    // CppUnit
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CPPUNIT_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_CPPUNIT_CPP_LEVEL == 11);
    D_TEST_REQUIRE(
        D_ENV_CPPUNIT_LANG_OK ==
        d_internal_tests_test_env_cpp_level_ok(D_ENV_CPPUNIT_CPP_LEVEL));
    D_TEST_REQUIRE(D_ENV_CPPUNIT_AVAILABLE ==
                   ( (D_ENV_CPPUNIT_HAS_HEADER &&
                      D_ENV_CPPUNIT_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_CPPUNIT_INCLUDED == 0);

    return true;
}

/*
d_tests_test_env_c_frameworks
  The frameworks written for C.
  Tests the following:
  - every presence, inclusion, language and availability flag is 0 or 1
  - each is available exactly when present and its language test holds
  - Criterion and Check need the C99-or-C++11 level; Unity and CUnit take
    any; cmocka needs it from its 2.x line
  - none reads as included
*/
bool
d_tests_test_env_c_frameworks(void)
{
    // Criterion
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CRITERION_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_CRITERION_LANG_OK == D_ENV_TEST_LANG_C99_OR_CPP11);
    D_TEST_REQUIRE(D_ENV_CRITERION_AVAILABLE ==
                   ( (D_ENV_CRITERION_HAS_HEADER &&
                      D_ENV_CRITERION_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_CRITERION_INCLUDED == 0);

    // Unity
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_UNITY_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_UNITY_LANG_OK == 1);
    D_TEST_REQUIRE(D_ENV_UNITY_AVAILABLE == D_ENV_UNITY_HAS_HEADER);
    D_TEST_REQUIRE(D_ENV_UNITY_INCLUDED == 0);

    // cmocka
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CMOCKA_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_CMOCKA_LANG_OK ==
                   ( ((D_ENV_CMOCKA_LINE < 2) ||
                      D_ENV_TEST_LANG_C99_OR_CPP11) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_CMOCKA_AVAILABLE ==
                   ( (D_ENV_CMOCKA_HAS_HEADER &&
                      D_ENV_CMOCKA_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_CMOCKA_INCLUDED == 0);

    // Check
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_LIBCHECK_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_LIBCHECK_LANG_OK == D_ENV_TEST_LANG_C99_OR_CPP11);
    D_TEST_REQUIRE(D_ENV_LIBCHECK_AVAILABLE ==
                   ( (D_ENV_LIBCHECK_HAS_HEADER &&
                      D_ENV_LIBCHECK_LANG_OK) ? 1 : 0 ));
    D_TEST_REQUIRE(D_ENV_LIBCHECK_INCLUDED == 0);

    // CUnit
    D_TEST_REQUIRE(D_INTERNAL_TEST_ENV_IS_BOOL(D_ENV_CUNIT_HAS_HEADER));
    D_TEST_REQUIRE(D_ENV_CUNIT_LANG_OK == 1);
    D_TEST_REQUIRE(D_ENV_CUNIT_AVAILABLE == D_ENV_CUNIT_HAS_HEADER);
    D_TEST_REQUIRE(D_ENV_CUNIT_INCLUDED == 0);

    return true;
}

/*
d_tests_test_env_versions
  Each framework's version is its components in env_test.h's encoding.
  Tests the following:
  - each version is its three components encoded, and known exactly when
    it is not 0
  - an unknown version is at least no release
  - with nothing pre-defined and no framework included, the frameworks that
    publish no number, or publish it only in their API header, read 0
  - a framework whose version header is present, with its probe on, reads
    a known version; CppUnit's and CUnit's strings read "unknown"
*/
bool
d_tests_test_env_versions(void)
{
    D_TEST_REQUIRE(D_ENV_GTEST_VERSION ==
                   D_ENV_TEST_VERSION_ENCODE(D_ENV_GTEST_VERSION_MAJOR,
                                             D_ENV_GTEST_VERSION_MINOR,
                                             D_ENV_GTEST_VERSION_PATCH));
    D_TEST_REQUIRE(D_ENV_CATCH2_VERSION ==
                   D_ENV_TEST_VERSION_ENCODE(D_ENV_CATCH2_VERSION_MAJOR,
                                             D_ENV_CATCH2_VERSION_MINOR,
                                             D_ENV_CATCH2_VERSION_PATCH));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_VERSION ==
                   D_ENV_TEST_VERSION_ENCODE(D_ENV_BOOST_TEST_VERSION_MAJOR,
                                             D_ENV_BOOST_TEST_VERSION_MINOR,
                                             D_ENV_BOOST_TEST_VERSION_PATCH));
    D_TEST_REQUIRE(D_ENV_CMOCKA_VERSION ==
                   D_ENV_TEST_VERSION_ENCODE(D_ENV_CMOCKA_VERSION_MAJOR,
                                             D_ENV_CMOCKA_VERSION_MINOR,
                                             D_ENV_CMOCKA_VERSION_PATCH));

    D_TEST_REQUIRE(D_ENV_CATCH2_VERSION_KNOWN ==
                   ((D_ENV_CATCH2_VERSION != 0) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_VERSION_KNOWN ==
                   ((D_ENV_BOOST_TEST_VERSION != 0) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_CMOCKA_VERSION_KNOWN ==
                   ((D_ENV_CMOCKA_VERSION != 0) ? 1 : 0));

    // nothing pre-defined, nothing included: these cannot be known
    D_TEST_REQUIRE(D_ENV_GTEST_VERSION == 0);
    D_TEST_REQUIRE(D_ENV_GTEST_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(!D_ENV_GTEST_VERSION_AT_LEAST(0, 0, 1));
    D_TEST_REQUIRE(D_ENV_DOCTEST_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(D_ENV_CRITERION_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(D_ENV_UNITY_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(D_ENV_LIBCHECK_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(D_ENV_CUNIT_VERSION_KNOWN == 0);
    D_TEST_REQUIRE(strcmp(D_ENV_CPPUNIT_VERSION_STRING, "unknown") == 0);
    D_TEST_REQUIRE(strcmp(D_ENV_CUNIT_VERSION_STRING, "unknown") == 0);

    // a version header present, with its probe on, gives a version
#if ( (D_ENV_CATCH2_HAS_VERSION_HEADER) &&                                     \
      (D_CFG_ENV_CATCH2_PROBE_VERSION) )
    D_TEST_REQUIRE(D_ENV_CATCH2_VERSION_MAJOR >= 3);
#endif

#if ( (D_ENV_BOOST_TEST_HAS_VERSION_HEADER) &&                                 \
      (D_CFG_ENV_BOOST_TEST_PROBE_VERSION) )
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_VERSION_MAJOR >= 1);
    D_TEST_REQUIRE(D_ENV_BOOST_TEST_VERSION_KNOWN == 1);
#endif

#if ( (D_ENV_CMOCKA_HAS_VERSION_HEADER) &&                                     \
      (D_CFG_ENV_CMOCKA_PROBE_VERSION) )
    D_TEST_REQUIRE(D_ENV_CMOCKA_VERSION_MAJOR >= 2);
#endif

    return true;
}

/*
d_tests_test_env_lines
  Catch2's and cmocka's release lines, and the C++ levels that follow.
  Tests the following:
  - Catch2's line is the version's major where known, else 3 with a v3
    header, 2 with a v2 header, 0 with neither; its level is 11 for v2
    and 14 otherwise
  - cmocka's line is the version's major where known, else 2 with the
    version header, 1 with only cmocka.h, 0 with neither
  - GoogleTest's level, with its version unknown, is 14; CppUnit's is 11
*/
bool
d_tests_test_env_lines(void)
{
    int catch2_line;
    int cmocka_line;

    // the lines' rules, written out again (as #if, the conditions being
    // constants)
#if D_ENV_CATCH2_VERSION_KNOWN
    catch2_line = D_ENV_CATCH2_VERSION_MAJOR;
#elif D_ENV_CATCH2_HAS_V3_HEADER
    catch2_line = 3;
#elif D_ENV_CATCH2_HAS_V2_HEADER
    catch2_line = 2;
#else
    catch2_line = 0;
#endif

    D_TEST_REQUIRE(D_ENV_CATCH2_LINE == catch2_line);
    D_TEST_REQUIRE(D_ENV_CATCH2_CPP_LEVEL ==
                   ((D_ENV_CATCH2_LINE == 2) ? 11 : 14));

#if D_ENV_CMOCKA_VERSION_KNOWN
    cmocka_line = D_ENV_CMOCKA_VERSION_MAJOR;
#elif D_ENV_CMOCKA_HAS_VERSION_HEADER
    cmocka_line = 2;
#elif D_ENV_CMOCKA_HAS_HEADER
    cmocka_line = 1;
#else
    cmocka_line = 0;
#endif

    D_TEST_REQUIRE(D_ENV_CMOCKA_LINE == cmocka_line);

    D_TEST_REQUIRE(D_ENV_GTEST_CPP_LEVEL == 14);
    D_TEST_REQUIRE(D_ENV_CPPUNIT_CPP_LEVEL == 11);

    return true;
}
