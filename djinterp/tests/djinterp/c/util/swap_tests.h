/*******************************************************************************
* djinterp [utility]                                                swap_tests.h
*
* The suite for c/util/swap.h, in DTest's C spec form: two objects exchanged at
* every size across the two whole widths and the block, at any alignment, and the
* calls that do nothing.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/swap_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The exchange
2.  SPEC
    ----
    1.  The provider
         1.  d_tests_swap_spec
*/

#ifndef DJINTERP_TESTS_C_UTIL_SWAP_TESTS_H
#define DJINTERP_TESTS_C_UTIL_SWAP_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The exchange
//------------------------------------------------------------------------------
/**
 * @brief Tests the exchange at every size to two blocks and a tail.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_swap_sizes(void);

/**
 * @brief Tests the calls that do nothing.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_swap_nothing(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_swap_exchange_rows
//   constant: the exchange block's rows.
static const struct dj_test_case_spec
dj_internal_tests_swap_exchange_rows[] =
{
    D_TEST_CASE(d_tests_swap_sizes,
                "every size to 200 bytes, at any alignment, and no byte "
                "beside them"),
    D_TEST_CASE(d_tests_swap_nothing,
                "a NULL object, no bytes, and an object with itself")
};

// dj_internal_tests_swap_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_swap_blocks[] =
{
    { "exchange",
      "two objects of one size, exchanged",
      dj_internal_tests_swap_exchange_rows,
      D_ARRAY_COUNT(dj_internal_tests_swap_exchange_rows) }
};

// dj_internal_tests_swap_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_swap_module =
{
    "swap",
    "c/util/swap.h: the exchange of two objects of one size",
    dj_internal_tests_swap_blocks,
    D_ARRAY_COUNT(dj_internal_tests_swap_blocks)
};

// 2.1.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_swap_spec(void)
{
    return &dj_internal_tests_swap_module;
}
#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_SWAP_TESTS_H
