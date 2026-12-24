/*******************************************************************************
* djinterp [re_std]                             restd_numeric_tests_midpoint.cpp
*
* re_std::midpoint's block, and the suite's module. Its constant expressions
* hold the integers at their limits, where a distance taken in the signed type
* would overflow and so not be a constant: that header fails this file's
* build. The tests check the same at run time, from values the compiler
* cannot see, and the pointers.
*
*
* requires:  C++11
* path:      /tests/re_std/cpp/numeric/restd_numeric_tests_midpoint.cpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.22
*******************************************************************************/
#include "restd_numeric_tests.hpp"  // corresponding header

// std
#include <climits>  // INT_MAX, INT_MIN, LLONG_MAX, LLONG_MIN, SHRT_MAX
// re_std
#include "re_std/cpp/numeric/midpoint.hpp"  // re_std::midpoint


// the constant expressions
//------------------------------------------------------------------------------

static_assert(re_std::midpoint(INT_MAX, INT_MIN) == 0,
              "midpoint(INT_MAX, INT_MIN) is 0");
static_assert(re_std::midpoint(INT_MIN, INT_MAX) == -1,
              "midpoint(INT_MIN, INT_MAX) is -1, toward INT_MIN");
static_assert(re_std::midpoint(LLONG_MAX, LLONG_MIN) == 0,
              "midpoint(LLONG_MAX, LLONG_MIN) is 0");
static_assert(re_std::midpoint(static_cast<short>(SHRT_MIN),
                               static_cast<short>(SHRT_MAX)) == -1,
              "a short's limits, through the promotion to int");
static_assert(re_std::midpoint(static_cast<signed char>(SCHAR_MAX),
                               static_cast<signed char>(SCHAR_MIN)) == 0,
              "a signed char's limits");
static_assert(re_std::midpoint(0u, UINT_MAX) == (UINT_MAX / 2u),
              "unsigned, rounded toward 0");
static_assert(re_std::midpoint(UINT_MAX, 0u) == ((UINT_MAX / 2u) + 1u),
              "unsigned, rounded toward UINT_MAX");

// the tests
//------------------------------------------------------------------------------

/*
restd_numeric_midpoint_limits
  Integers at their limits, from values the compiler cannot see.
  Tests the following:
  - INT_MAX and INT_MIN meet at 0 one way and -1 the other
  - LLONG_MAX and LLONG_MIN meet at 0
  - a short's distance, -1 to 1, is not taken as a negative int
*/
static bool
restd_numeric_midpoint_limits(void)
{
    volatile int       high  = INT_MAX;
    volatile int       low   = INT_MIN;
    volatile long long highs = LLONG_MAX;
    volatile long long lows  = LLONG_MIN;
    volatile short     one   = 1;
    volatile short     minus = -1;

    D_TEST_EXPECT(re_std::midpoint(static_cast<int>(high),
                                   static_cast<int>(low)) == 0);
    D_TEST_EXPECT(re_std::midpoint(static_cast<int>(low),
                                   static_cast<int>(high)) == -1);
    D_TEST_EXPECT(re_std::midpoint(static_cast<long long>(highs),
                                   static_cast<long long>(lows)) == 0);
    D_TEST_EXPECT(re_std::midpoint(static_cast<short>(one),
                                   static_cast<short>(minus)) == 0);
    D_TEST_EXPECT(re_std::midpoint(static_cast<short>(minus),
                                   static_cast<short>(one)) == 0);

    return true;
}

/*
restd_numeric_midpoint_round
  Rounding toward the first argument.
  Tests the following:
  - 7 and 10 meet at 8; 10 and 7 at 9
  - -7 and -10 meet at -8; a value and itself at itself
  - unsigned 0 and UINT_MAX meet below the middle, the other way above
*/
static bool
restd_numeric_midpoint_round(void)
{
    volatile int      seven = 7;
    volatile unsigned top   = UINT_MAX;

    D_TEST_EXPECT(re_std::midpoint(static_cast<int>(seven), 10) == 8);
    D_TEST_EXPECT(re_std::midpoint(10, static_cast<int>(seven)) == 9);
    D_TEST_EXPECT(re_std::midpoint(-static_cast<int>(seven), -10) == -8);
    D_TEST_EXPECT(re_std::midpoint(static_cast<int>(seven),
                                   static_cast<int>(seven)) == 7);
    D_TEST_EXPECT(re_std::midpoint(0u,
                                   static_cast<unsigned>(top)) ==
                  (UINT_MAX / 2u));
    D_TEST_EXPECT(re_std::midpoint(static_cast<unsigned>(top),
                                   0u) == ((UINT_MAX / 2u) + 1u));

    return true;
}

/*
restd_numeric_midpoint_pointers
  Pointers into one array.
  Tests the following:
  - the first and one past the last of nine meet at the fifth
  - the other way, rounded toward the first argument, at the fifth too
*/
static bool
restd_numeric_midpoint_pointers(void)
{
    int nine[9] = { 0, 1, 2, 3, 4, 5, 6, 7, 8 };

    D_TEST_EXPECT(re_std::midpoint(nine,
                                   nine + 9) == (nine + 4));
    D_TEST_EXPECT(re_std::midpoint(nine + 9,
                                   nine) == (nine + 5));

    return true;
}

// the block and the module
//------------------------------------------------------------------------------

// restd_numeric_midpoint_rows
//   constant: the midpoint block's rows.
static const struct dj_test_case_spec restd_numeric_midpoint_rows[] =
{
    D_TEST_CASE(restd_numeric_midpoint_limits,
                "integers at their limits meet without overflow"),
    D_TEST_CASE(restd_numeric_midpoint_round,
                "the half is rounded toward the first argument"),
    D_TEST_CASE(restd_numeric_midpoint_pointers,
                "pointers into one array meet halfway")
};

/*
restd_numeric_midpoint_block
  Its rows are a file constant, so the block may be copied.
*/
struct dj_test_block_spec
restd_numeric_midpoint_block(void)
{
    struct dj_test_block_spec block = {};

    block.name       = "midpoint";
    block.descriptor = "re_std::midpoint over integers and pointers";
    block.tests      = restd_numeric_midpoint_rows;
    block.count      = sizeof(restd_numeric_midpoint_rows) /
                       sizeof(restd_numeric_midpoint_rows[0]);

    return block;
}

/*
restd_numeric_tests_spec
  The suite's module: its blocks, each from its file's provider, made on the
first call and kept.
*/
const struct dj_test_module_spec*
restd_numeric_tests_spec(void)
{
    static struct dj_test_block_spec  blocks[1];
    static struct dj_test_module_spec module;
    static bool                       made = false;

    // made once
    if (!made)
    {
        blocks[0] = restd_numeric_midpoint_block();

        module.name       = "numeric";
        module.descriptor = "re_std/cpp/numeric: re_std::midpoint";
        module.blocks     = blocks;
        module.count      = sizeof(blocks) / sizeof(blocks[0]);
        made              = true;
    }

    return &module;
}
