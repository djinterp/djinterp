/*******************************************************************************
* djinterp [utility]                                         sink_common_tests.h
*
* The suite for c/util/sink_common.h's searches and cuts over a span, in
* DTest's C spec form: finding a byte, a run of bytes, one of a set or none of
* a set, counting a run, and taking the head, the tail or the trimmed middle.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/sink_common_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.19
*                                                            revised: 2026.12.21
*******************************************************************************/
/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Searching
    2.  Cutting and trimming
2.  SPEC
    ----
    1.  The provider
*/
#ifndef DJINTERP_TESTS_C_UTIL_SINK_COMMON_TESTS_H
#define DJINTERP_TESTS_C_UTIL_SINK_COMMON_TESTS_H 1
// djinterp
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
// tested
#include "../../../../inc/djinterp/c/util/sink_common.h"  // dj_pack_text
D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Searching
//------------------------------------------------------------------------------
/**
 * @brief Tests finding a byte.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_find(void);

/**
 * @brief Tests finding a run of bytes.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_find_text(void);

/**
 * @brief Tests finding one of a set.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_find_any(void);

/**
 * @brief Tests finding a byte other than one, or than any of a set.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_find_not(void);

/**
 * @brief Tests counting a run.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_run(void);

// 1.2    Cutting and trimming
//------------------------------------------------------------------------------
/**
 * @brief Tests taking the head and the tail.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_head_tail(void);

/**
 * @brief Tests trimming the C locale's six spaces.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_trim(void);

/**
 * @brief Tests spans with a null pointer.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_sink_common_null(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_sink_common_find_rows
//   constant: the searching block's rows.
static const struct dj_test_case_spec
dj_internal_tests_sink_common_find_rows[] =
{
    D_TEST_CASE(d_tests_sink_common_find,
                "a byte from a place on, NUL among them; nothing past the end"),
    D_TEST_CASE(d_tests_sink_common_find_text,
                "a run of bytes from a place on; an empty one where the "
                "search begins"),
    D_TEST_CASE(d_tests_sink_common_find_any,
                "the first byte a set holds, NUL in the set too"),
    D_TEST_CASE(d_tests_sink_common_find_not,
                "the first byte that is not one, or none of a set"),
    D_TEST_CASE(d_tests_sink_common_run,
                "how many of a byte stand in a row; none past the end")
};

// dj_internal_tests_sink_common_cut_rows
//   constant: the cutting and trimming block's rows.
static const struct dj_test_case_spec
dj_internal_tests_sink_common_cut_rows[] =
{
    D_TEST_CASE(d_tests_sink_common_head_tail,
                "substr's two forms, a count or a place past the end included"),
    D_TEST_CASE(d_tests_sink_common_trim,
                "the six spaces from the left, the right and both; a span of "
                "spaces alone"),
    D_TEST_CASE(d_tests_sink_common_null,
                "a null span searches as empty and cuts to empty")
};

// dj_internal_tests_sink_common_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_sink_common_blocks[] =
{
    { "find",
      "a byte, a run of bytes, one of a set, none of a set, and runs",
      dj_internal_tests_sink_common_find_rows,
      D_ARRAY_COUNT(dj_internal_tests_sink_common_find_rows) },
    { "cut",
      "the head, the tail and the trimmed span",
      dj_internal_tests_sink_common_cut_rows,
      D_ARRAY_COUNT(dj_internal_tests_sink_common_cut_rows) }
};

// dj_internal_tests_sink_common_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_sink_common_module =
{
    "sink_common",
    "c/util/sink_common.h: spans searched, cut and trimmed",
    dj_internal_tests_sink_common_blocks,
    D_ARRAY_COUNT(dj_internal_tests_sink_common_blocks)
};

/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_sink_common_spec(void)
{
    return &dj_internal_tests_sink_common_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_SINK_COMMON_TESTS_H
