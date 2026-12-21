/*******************************************************************************
* djinterp [utility]                                        dvalue_alloc_tests.h
*
* The white-box suite for c/util/dvalue.c: every allocation an operation makes
* is failed in turn, and the operation must report it and leave its value as
* it was. Its source includes dvalue.c, with malloc and realloc counted, so
* its target links no copy of dvalue.c.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dvalue/dvalue_alloc_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Failed allocations
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_UTIL_DVALUE_ALLOC_TESTS_H
#define DJINTERP_TESTS_C_UTIL_DVALUE_ALLOC_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../../inc/djinterp/c/util/dvalue.h"  // d_value_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Failed allocations
//------------------------------------------------------------------------------
/**
 * @brief Tests the setters that allocate, with no allocation left.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_alloc_setters(void);

/**
 * @brief Tests a push onto a full list, with no allocation left.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_alloc_push(void);

/**
 * @brief Tests a new key's insertion, failed at each of its allocations: its
 *        key's copy, the entries' growth and the index's.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_alloc_insert(void);

/**
 * @brief Tests a deep copy, failed at each of its allocations.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_alloc_copy(void);

/**
 * @brief Tests comparisons deeper than their inline frames, with no allocation
 *        left.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_dvalue_alloc_equal(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_dvalue_alloc_rows
//   constant: the block's rows.
static const struct dj_test_case_spec dj_internal_tests_dvalue_alloc_rows[] =
{
    D_TEST_CASE(d_tests_dvalue_alloc_setters,
                "text, bytes, a list and a table refused, the value as it "
                "was"),
    D_TEST_CASE(d_tests_dvalue_alloc_push,
                "a push that cannot grow the list gives NULL, the list as "
                "it was"),
    D_TEST_CASE(d_tests_dvalue_alloc_insert,
                "an insertion failed at each allocation leaves the table's "
                "keys, order and values"),
    D_TEST_CASE(d_tests_dvalue_alloc_copy,
                "a copy failed at each allocation is nothing, and leaks "
                "nothing"),
    D_TEST_CASE(d_tests_dvalue_alloc_equal,
                "a comparison past its inline frames: -1 by its walk, the "
                "right answer by d_value_equal")
};

// dj_internal_tests_dvalue_alloc_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_dvalue_alloc_blocks[] =
{
    { "allocations",
      "each allocation failed in turn",
      dj_internal_tests_dvalue_alloc_rows,
      sizeof(dj_internal_tests_dvalue_alloc_rows) /
          sizeof(dj_internal_tests_dvalue_alloc_rows[0]) }
};

// dj_internal_tests_dvalue_alloc_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_dvalue_alloc_module =
{
    "dvalue_alloc",
    "c/util/dvalue.c when memory runs out, white box",
    dj_internal_tests_dvalue_alloc_blocks,
    sizeof(dj_internal_tests_dvalue_alloc_blocks) /
        sizeof(dj_internal_tests_dvalue_alloc_blocks[0])
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_dvalue_alloc_spec(void)
{
    return &dj_internal_tests_dvalue_alloc_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_DVALUE_ALLOC_TESTS_H
