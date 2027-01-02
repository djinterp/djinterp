/*******************************************************************************
* djinterp [utility]                                                nest_tests.h
*
* The suite for c/util/nest.h, in DTest's C spec form: one walker over six
* shapes of node, by pointer, by index, by offset and through a function; its
* payloads; and what it answers where there is nothing to walk.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/nest_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2027.01.01
*                                                            revised: 2027.01.01
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Shapes linked by pointer
    2.  Shapes linked in an arena
    3.  Links that a function gives
    4.  Payloads and bounds
2.  SPEC
    ----
    1.  The provider
         1.  d_tests_nest_spec
*/

#ifndef DJINTERP_TESTS_C_UTIL_NEST_TESTS_H
#define DJINTERP_TESTS_C_UTIL_NEST_TESTS_H 1

// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Shapes linked by pointer
//------------------------------------------------------------------------------
/**
 * @brief Tests the first-child, next-sibling shape.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_siblings(void);

/**
 * @brief Tests an array of children that the node points to.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_array_by_pointer(void);

/**
 * @brief Tests an array of children inside the node.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_array_inside(void);

// 1.2    Shapes linked in an arena
//------------------------------------------------------------------------------
/**
 * @brief Tests links kept as subscripts.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_index(void);

/**
 * @brief Tests links kept as displacements.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_offset(void);

// 1.3    Links that a function gives
//------------------------------------------------------------------------------
/**
 * @brief Tests a link that a function resolves.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_resolver(void);

// 1.4    Payloads and bounds
//------------------------------------------------------------------------------
/**
 * @brief Tests a payload in the node and one it points to.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_payload(void);

/**
 * @brief Tests what the walker refuses.
 *
 * @return true if every check passed, else false.
 */
bool
d_tests_nest_nothing(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE
// dj_internal_tests_nest_pointers_rows
//   constant: the pointers block's rows.
static const struct dj_test_case_spec
dj_internal_tests_nest_pointers_rows[] =
{
    D_TEST_CASE(d_tests_nest_siblings,
                "children, siblings, parent, root and leaf, and the three "
                "loops"),
    D_TEST_CASE(d_tests_nest_array_by_pointer,
                "a count and an array beside it, as a file tree keeps"),
    D_TEST_CASE(d_tests_nest_array_inside,
                "the slots themselves in the node")
};

// dj_internal_tests_nest_arena_rows
//   constant: the arena block's rows.
static const struct dj_test_case_spec
dj_internal_tests_nest_arena_rows[] =
{
    D_TEST_CASE(d_tests_nest_index,
                "an index absent at zero, or at all ones, and one past the "
                "end"),
    D_TEST_CASE(d_tests_nest_offset,
                "from the base and from the node, and a subtree that is "
                "moved")
};

// dj_internal_tests_nest_resolver_rows
//   constant: the resolver block's rows.
static const struct dj_test_case_spec
dj_internal_tests_nest_resolver_rows[] =
{
    D_TEST_CASE(d_tests_nest_resolver,
                "a function of the view, and one that the node keeps")
};

// dj_internal_tests_nest_bounds_rows
//   constant: the bounds block's rows.
static const struct dj_test_case_spec
dj_internal_tests_nest_bounds_rows[] =
{
    D_TEST_CASE(d_tests_nest_payload,
                "its address, its width and a copy of it"),
    D_TEST_CASE(d_tests_nest_nothing,
                "no view, no node, a link past the node, and a chain that "
                "loops")
};

// dj_internal_tests_nest_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_nest_blocks[] =
{
    { "pointers",
      "nodes linked by address",
      dj_internal_tests_nest_pointers_rows,
      D_ARRAY_COUNT(dj_internal_tests_nest_pointers_rows) },
    { "arena",
      "nodes linked by index and by offset",
      dj_internal_tests_nest_arena_rows,
      D_ARRAY_COUNT(dj_internal_tests_nest_arena_rows) },
    { "resolver",
      "neighbours that are computed",
      dj_internal_tests_nest_resolver_rows,
      D_ARRAY_COUNT(dj_internal_tests_nest_resolver_rows) },
    { "bounds",
      "payloads, and where there is nothing to walk",
      dj_internal_tests_nest_bounds_rows,
      D_ARRAY_COUNT(dj_internal_tests_nest_bounds_rows) }
};

// dj_internal_tests_nest_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_nest_module =
{
    "nest",
    "c/util/nest.h: one walker over any shape of n-ary node",
    dj_internal_tests_nest_blocks,
    D_ARRAY_COUNT(dj_internal_tests_nest_blocks)
};

// 2.1.1
/**
 * @brief The suite's provider: the module spec DTest's runner reads.
 *
 * @return the module spec.
 */
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_nest_spec(void)
{
    return &dj_internal_tests_nest_module;
}
#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_UTIL_NEST_TESTS_H
