/*******************************************************************************
* djinterp [test]                                        test_env_tests_rollup.c
*
* The test-framework environment headers' suite, block "rollup":
* env_test_frameworks.h's identifiers, sets and count, against the framework
* headers' own flags.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_env_tests_rollup.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_env_tests.h"  // corresponding header


// D_INTERNAL_TEST_ENV_FRAMEWORKS
//   constant: the number of frameworks the roll-up has a bit for.
#define D_INTERNAL_TEST_ENV_FRAMEWORKS 11

// dj_internal_test_env_row
//   struct: one framework's bit, and its three flags as the framework header
// gives them.
struct dj_internal_test_env_row
{
    long bit;
    int  present;
    int  available;
    int  included;
};

/*
d_internal_tests_test_env_rows
  Fills _rows with every framework's bit and flags, in the roll-up's order.
*/
static void
d_internal_tests_test_env_rows
(
    struct dj_internal_test_env_row* _rows
)
{
    const struct dj_internal_test_env_row rows[D_INTERNAL_TEST_ENV_FRAMEWORKS] =
    {
        { D_ENV_TEST_FW_GTEST,      D_ENV_GTEST_HAS_HEADER,
          D_ENV_GTEST_AVAILABLE,       D_ENV_GTEST_INCLUDED },
        { D_ENV_TEST_FW_GMOCK,      D_ENV_GTEST_HAS_GMOCK_HEADER,
          D_ENV_GTEST_GMOCK_AVAILABLE, D_ENV_GTEST_GMOCK_INCLUDED },
        { D_ENV_TEST_FW_CATCH2,     D_ENV_CATCH2_HAS_HEADER,
          D_ENV_CATCH2_AVAILABLE,      D_ENV_CATCH2_INCLUDED },
        { D_ENV_TEST_FW_DOCTEST,    D_ENV_DOCTEST_HAS_HEADER,
          D_ENV_DOCTEST_AVAILABLE,     D_ENV_DOCTEST_INCLUDED },
        { D_ENV_TEST_FW_BOOST_TEST, D_ENV_BOOST_TEST_HAS_HEADER,
          D_ENV_BOOST_TEST_AVAILABLE,  D_ENV_BOOST_TEST_INCLUDED },
        { D_ENV_TEST_FW_CPPUNIT,    D_ENV_CPPUNIT_HAS_HEADER,
          D_ENV_CPPUNIT_AVAILABLE,     D_ENV_CPPUNIT_INCLUDED },
        { D_ENV_TEST_FW_CRITERION,  D_ENV_CRITERION_HAS_HEADER,
          D_ENV_CRITERION_AVAILABLE,   D_ENV_CRITERION_INCLUDED },
        { D_ENV_TEST_FW_UNITY,      D_ENV_UNITY_HAS_HEADER,
          D_ENV_UNITY_AVAILABLE,       D_ENV_UNITY_INCLUDED },
        { D_ENV_TEST_FW_CMOCKA,     D_ENV_CMOCKA_HAS_HEADER,
          D_ENV_CMOCKA_AVAILABLE,      D_ENV_CMOCKA_INCLUDED },
        { D_ENV_TEST_FW_LIBCHECK,   D_ENV_LIBCHECK_HAS_HEADER,
          D_ENV_LIBCHECK_AVAILABLE,    D_ENV_LIBCHECK_INCLUDED },
        { D_ENV_TEST_FW_CUNIT,      D_ENV_CUNIT_HAS_HEADER,
          D_ENV_CUNIT_AVAILABLE,       D_ENV_CUNIT_INCLUDED }
    };
    size_t i;

    for (i = 0; i < D_INTERNAL_TEST_ENV_FRAMEWORKS; ++i)
    {
        _rows[i] = rows[i];
    }

    return;
}

/*
d_internal_tests_test_env_bits
  The number of bits set in _set.
*/
static int
d_internal_tests_test_env_bits
(
    long _set
)
{
    int count;

    count = 0;

    while (_set != 0)
    {
        count += (int)(_set & 1L);
        _set >>= 1;
    }

    return count;
}

/*
d_tests_test_env_identifiers
  One bit for each framework, and two groups that split them.
  Tests the following:
  - each identifier is one bit, and no two are the same
  - the C++ and the C groups share no bit, and together are every bit
  - the whole set has one bit for each framework
*/
bool
d_tests_test_env_identifiers(void)
{
    struct dj_internal_test_env_row rows[D_INTERNAL_TEST_ENV_FRAMEWORKS];
    long                            seen;
    size_t                          i;

    d_internal_tests_test_env_rows(rows);
    seen = 0;

    for (i = 0; i < D_INTERNAL_TEST_ENV_FRAMEWORKS; ++i)
    {
        D_TEST_REQUIRE(d_internal_tests_test_env_bits(rows[i].bit) == 1);
        D_TEST_REQUIRE((seen & rows[i].bit) == 0);
        seen |= rows[i].bit;
    }

    D_TEST_REQUIRE((D_ENV_TEST_FW_CPP_GROUP & D_ENV_TEST_FW_C_GROUP) == 0);
    D_TEST_REQUIRE((D_ENV_TEST_FW_CPP_GROUP | D_ENV_TEST_FW_C_GROUP) ==
                   D_ENV_TEST_FW_ALL);
    D_TEST_REQUIRE(D_ENV_TEST_FW_ALL == seen);
    D_TEST_REQUIRE(d_internal_tests_test_env_bits(D_ENV_TEST_FW_ALL) ==
                   D_INTERNAL_TEST_ENV_FRAMEWORKS);

    return true;
}

/*
d_tests_test_env_sets
  Each set holds a framework's bit exactly when its framework header's flag
holds.
  Tests the following:
  - the present, available and included sets, framework by framework
  - what is available is present
  - in C, nothing written for C++ is available
  - nothing reads as included, as this suite includes no framework
*/
bool
d_tests_test_env_sets(void)
{
    struct dj_internal_test_env_row rows[D_INTERNAL_TEST_ENV_FRAMEWORKS];
    const long                      present   = D_ENV_TEST_FRAMEWORKS_PRESENT;
    const long                      available = D_ENV_TEST_FRAMEWORKS_AVAILABLE;
    const long                      included  = D_ENV_TEST_FRAMEWORKS_INCLUDED;
    size_t                          i;

    d_internal_tests_test_env_rows(rows);

    for (i = 0; i < D_INTERNAL_TEST_ENV_FRAMEWORKS; ++i)
    {
        D_TEST_REQUIRE( ((present & rows[i].bit) != 0) ==
                        (rows[i].present != 0) );
        D_TEST_REQUIRE( ((available & rows[i].bit) != 0) ==
                        (rows[i].available != 0) );
        D_TEST_REQUIRE( ((included & rows[i].bit) != 0) ==
                        (rows[i].included != 0) );
    }

    D_TEST_REQUIRE((available & ~present) == 0);
    D_TEST_REQUIRE(included == 0);

#if !D_ENV_LANG_USING_CPP
    D_TEST_REQUIRE((available & D_ENV_TEST_FW_CPP_GROUP) == 0);
#endif

    return true;
}

/*
d_tests_test_env_count
  The count and the tests on the available set.
  Tests the following:
  - the count is the number of bits in the available set
  - any is 1 exactly when the available set is not empty
  - D_ENV_TEST_HAS_FRAMEWORK answers each framework as its flag does, and
    holds for the empty set
*/
bool
d_tests_test_env_count(void)
{
    struct dj_internal_test_env_row rows[D_INTERNAL_TEST_ENV_FRAMEWORKS];
    size_t                          i;

    d_internal_tests_test_env_rows(rows);

    D_TEST_REQUIRE(
        D_ENV_TEST_FRAMEWORK_COUNT ==
        d_internal_tests_test_env_bits(D_ENV_TEST_FRAMEWORKS_AVAILABLE));
    D_TEST_REQUIRE(D_ENV_TEST_HAS_ANY_FRAMEWORK ==
                   ((D_ENV_TEST_FRAMEWORKS_AVAILABLE != 0) ? 1 : 0));
    D_TEST_REQUIRE(D_ENV_TEST_HAS_FRAMEWORK(0));

    for (i = 0; i < D_INTERNAL_TEST_ENV_FRAMEWORKS; ++i)
    {
        D_TEST_REQUIRE( (D_ENV_TEST_HAS_FRAMEWORK(rows[i].bit) ? 1 : 0) ==
                        (rows[i].available != 0) );
    }

    return true;
}
