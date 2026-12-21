/*******************************************************************************
* djinterp [text]                                          text_distance_tests.h
*
* The suite for c/text/text_distance.h, in DTest's C spec form: known
* distances, a swap counting one or two, case folded and underscores left out,
* the limit's band, and every pair of a sweep of short random texts against a
* full table worked out apart from the band.
*
*
* requires:  C17
* path:      /tests/djinterp/c/text/text_distance_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The distance
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_TEXT_TEXT_DISTANCE_TESTS_H
#define DJINTERP_TESTS_C_TEXT_TEXT_DISTANCE_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/text/text_distance.h"  // d_text_distance
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The distance
//------------------------------------------------------------------------------
/**
 * @brief Tests known distances.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_distance_known(void);

/**
 * @brief Tests the flags.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_distance_flags(void);

/**
 * @brief Tests the limit.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_distance_limit(void);

/**
 * @brief Tests a reach past the stack's band.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_distance_long(void);

/**
 * @brief Tests random texts against a full table.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_text_distance_sweep(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_text_distance_distance_rows
//   constant: the the distance block's rows.
static const struct dj_test_case_spec
dj_internal_tests_text_distance_distance_rows[] =
{
    D_TEST_CASE(d_tests_text_distance_known,
                "kitten to sitting, empty texts, a swap, and ca to abc, which "
                "is 3"),
    D_TEST_CASE(d_tests_text_distance_flags,
                "case folded, underscores left out, and a swap counting two"),
    D_TEST_CASE(d_tests_text_distance_limit,
                "the limit plus one past it, at once for lengths too far "
                "apart"),
    D_TEST_CASE(d_tests_text_distance_long,
                "long texts with no limit, through the heap"),
    D_TEST_CASE(d_tests_text_distance_sweep,
                "every pair of random texts, at each limit, both swap rules")
};

// dj_internal_tests_text_distance_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_text_distance_blocks[] =
{
    { "distance",
      "known pairs, flags, limits and a sweep",
      dj_internal_tests_text_distance_distance_rows,
      D_ARRAY_COUNT(dj_internal_tests_text_distance_distance_rows) }
};

// dj_internal_tests_text_distance_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_text_distance_module =
{
    "text_distance",
    "c/text/text_distance.h: the edit distance for did-you-mean",
    dj_internal_tests_text_distance_blocks,
    D_ARRAY_COUNT(dj_internal_tests_text_distance_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_text_distance_spec(void)
{
    return &dj_internal_tests_text_distance_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEXT_TEXT_DISTANCE_TESTS_H
