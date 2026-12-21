/*******************************************************************************
* djinterp [core]                                                   dbit_tests.h
*
* The suite for c/dbit.h, in DTest's C spec form: the set bits and the trailing
* zeros of 32-bit and 64-bit values, and values read and written least or most
* significant byte first, at any alignment. The leaf builds it twice, once at
* each tier.
*
*
* requires:  C17
* path:      /tests/djinterp/c/dbit_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Bit counts
    2.  Byte order
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_DBIT_TESTS_H
#define DJINTERP_TESTS_C_DBIT_TESTS_H 1
// djinterp
#include "../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../inc/djinterp/c/dbit.h"  // d_bit_*, d_load_*, d_store_*
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Bit counts
//------------------------------------------------------------------------------
/**
 * @brief Tests counting set bits.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dbit_count_ones(void);

/**
 * @brief Tests counting trailing zeros.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dbit_trailing_zeros(void);

// 1.2    Byte order
//------------------------------------------------------------------------------
/**
 * @brief Tests little-endian loads and stores.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dbit_little_endian(void);

/**
 * @brief Tests big-endian loads and stores.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dbit_big_endian(void);

/**
 * @brief Tests loads and stores at an odd address.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dbit_unaligned(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_dbit_count_rows
//   constant: the bit counts block's rows.
static const struct dj_test_case_spec
dj_internal_tests_dbit_count_rows[] =
{
    D_TEST_CASE(d_tests_dbit_count_ones,
                "0, 1, every bit, alternating bits, and each bit alone, at 32 "
                "and 64 bits"),
    D_TEST_CASE(d_tests_dbit_trailing_zeros,
                "each bit alone gives its index, with the bits above it set "
                "too; 0 gives the width")
};

// dj_internal_tests_dbit_order_rows
//   constant: the byte order block's rows.
static const struct dj_test_case_spec
dj_internal_tests_dbit_order_rows[] =
{
    D_TEST_CASE(d_tests_dbit_little_endian,
                "16, 32 and 64 bits read and written least significant byte "
                "first"),
    D_TEST_CASE(d_tests_dbit_big_endian,
                "16, 32 and 64 bits read and written most significant byte "
                "first"),
    D_TEST_CASE(d_tests_dbit_unaligned,
                "a field one byte past an aligned address reads and writes as "
                "any other")
};

// dj_internal_tests_dbit_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_dbit_blocks[] =
{
    { "count",
      "set bits and trailing zeros",
      dj_internal_tests_dbit_count_rows,
      D_ARRAY_COUNT(dj_internal_tests_dbit_count_rows) },
    { "order",
      "values read and written in a fixed order",
      dj_internal_tests_dbit_order_rows,
      D_ARRAY_COUNT(dj_internal_tests_dbit_order_rows) }
};

// dj_internal_tests_dbit_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_dbit_module =
{
    "dbit",
    "c/dbit.h: bit counts, and loads and stores in a fixed byte order",
    dj_internal_tests_dbit_blocks,
    D_ARRAY_COUNT(dj_internal_tests_dbit_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dbit_spec(void)
{
    return &dj_internal_tests_dbit_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_DBIT_TESTS_H
