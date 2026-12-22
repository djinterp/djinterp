/*******************************************************************************
* djinterp [utility]                                               dhash_tests.h
*
* The suite for c/util/dhash.h, in DTest's C spec form: FNV-1a 64's published
* values, a value's bytes folded least significant first, the word-at-a-time
* fold, length-framed fields, FNV-1a 32's published values, splitmix64's
* finaliser and generator, and the combine.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dhash_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.22
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  FNV-1a 64
    2.  Mixing
    3.  FNV-1a 32
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_UTIL_DHASH_TESTS_H
#define DJINTERP_TESTS_C_UTIL_DHASH_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/util/dhash.h"  // d_hash_*
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    FNV-1a 64
//------------------------------------------------------------------------------
/**
 * @brief Tests FNV-1a 64 against its published values.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_fnv_published(void);

/**
 * @brief Tests folding in pieces.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_fnv_pieces(void);

/**
 * @brief Tests folding a value's bytes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_fnv_values(void);

/**
 * @brief Tests the word-at-a-time fold.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_fnv_fold(void);

/**
 * @brief Tests folding fields.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_fnv_fields(void);

// 1.2    Mixing
//------------------------------------------------------------------------------
/**
 * @brief Tests splitmix64's finaliser.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_splitmix(void);

/**
 * @brief Tests the combine.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_combine(void);

/**
 * @brief Tests splitmix64's generator.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_splitmix_next(void);

// 1.3    FNV-1a 32
//------------------------------------------------------------------------------
/**
 * @brief Tests FNV-1a 32 against its published values.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dhash_fnv32(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_dhash_fnv_rows
//   constant: the fnv-1a 64 block's rows.
static const struct dj_test_case_spec
dj_internal_tests_dhash_fnv_rows[] =
{
    D_TEST_CASE(d_tests_dhash_fnv_published,
                "the empty text, \"a\" and \"foobar\" give FNV's published "
                "digests"),
    D_TEST_CASE(d_tests_dhash_fnv_pieces,
                "a byte at a time, a run, and a text in pieces all give one "
                "digest"),
    D_TEST_CASE(d_tests_dhash_fnv_values,
                "a 32-bit and a 64-bit value fold as their bytes, least "
                "significant first"),
    D_TEST_CASE(d_tests_dhash_fnv_fold,
                "one exclusive or and one multiply by the prime"),
    D_TEST_CASE(d_tests_dhash_fnv_fields,
                "a field is its 32-bit length then its bytes; adjacent fields "
                "stay apart")
};

// dj_internal_tests_dhash_mix_rows
//   constant: the mixing block's rows.
static const struct dj_test_case_spec
dj_internal_tests_dhash_mix_rows[] =
{
    D_TEST_CASE(d_tests_dhash_splitmix,
                "splitmix64's first output from seed 0, and its fixed point "
                "at 0"),
    D_TEST_CASE(d_tests_dhash_combine,
                "boost's hash_combine and splitmix64's first multiply, on "
                "known values"),
    D_TEST_CASE(d_tests_dhash_splitmix_next,
                "from a state of 0, splitmix64's published sequence")
};

// dj_internal_tests_dhash_fnv32_rows
//   constant: the fnv-1a 32 block's rows.
static const struct dj_test_case_spec
dj_internal_tests_dhash_fnv32_rows[] =
{
    D_TEST_CASE(d_tests_dhash_fnv32,
                "the empty text, \"a\" and \"foobar\" give FNV's published "
                "32-bit digests; a run in pieces gives one digest")
};

// dj_internal_tests_dhash_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_dhash_blocks[] =
{
    { "fnv",
      "bytes, text and values folded into a digest",
      dj_internal_tests_dhash_fnv_rows,
      D_ARRAY_COUNT(dj_internal_tests_dhash_fnv_rows) },
    { "mix",
      "splitmix64's finaliser and the combine",
      dj_internal_tests_dhash_mix_rows,
      D_ARRAY_COUNT(dj_internal_tests_dhash_mix_rows) },
    { "fnv32",
      "bytes and text folded into a 32-bit digest",
      dj_internal_tests_dhash_fnv32_rows,
      D_ARRAY_COUNT(dj_internal_tests_dhash_fnv32_rows) }
};

// dj_internal_tests_dhash_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_dhash_module =
{
    "dhash",
    "c/util/dhash.h: FNV-1a 64 and 32, splitmix64 and a combine",
    dj_internal_tests_dhash_blocks,
    D_ARRAY_COUNT(dj_internal_tests_dhash_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dhash_spec(void)
{
    return &dj_internal_tests_dhash_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_DHASH_TESTS_H
