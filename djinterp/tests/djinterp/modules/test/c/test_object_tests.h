/*******************************************************************************
* djinterp [test]                                            test_object_tests.h
*
* test_object.h's and test_metadata.h's suite in DTest's C face
* (modules/test/c/test_suite.h).
*   test_object.h is the shared test node, three scalars whose verdict is read
* out of its status; test_metadata.h is the node's container of borrowed rows,
* in insertion order. The first block holds the node's operations and its two
* construction helpers; the second, the container's.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_object_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The node
    2.  The metadata container
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_OBJECT_TESTS_H
#define DJINTERP_TESTS_C_TEST_OBJECT_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"     // D_TEST_*
#include "../../../../../inc/djinterp/modules/test/c/test_object.h"    // tested
#include "../../../../../inc/djinterp/modules/test/c/test_metadata.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The node
//------------------------------------------------------------------------------
bool d_tests_test_object_init(void);

bool d_tests_test_object_evaluate(void);

bool d_tests_test_object_set_status(void);

bool d_tests_test_object_setters(void);

bool d_tests_test_object_reads(void);

bool d_tests_test_object_result_names(void);

bool d_tests_test_object_make(void);

// 1.2    The metadata container
//------------------------------------------------------------------------------
bool d_tests_test_object_metadata_init(void);

bool d_tests_test_object_metadata_bind(void);

bool d_tests_test_object_metadata_set(void);

bool d_tests_test_object_metadata_get(void);

bool d_tests_test_object_metadata_rows(void);

bool d_tests_test_object_metadata_null(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_object_node_rows
//   constant: the node block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_object_node_rows[] =
{
    { "d_tests_test_object_init",
      "init and init_typed make D_TEST_OBJECT_INIT's node, and refuse NULL",
      d_tests_test_object_init, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_evaluate",
      "a verdict is a status: nonzero passed, zero failed",
      d_tests_test_object_evaluate, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_set_status",
      "a status is kept; one outside the set is stored as error",
      d_tests_test_object_set_status, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_setters",
      "the type and the deferred work are kept, and NULL is refused",
      d_tests_test_object_setters, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_reads",
      "the verdict, the status and deferral read back, NULL included",
      d_tests_test_object_reads, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_result_names",
      "each result has its name, anything else is unknown",
      d_tests_test_object_result_names, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_make",
      "a leaf carries its verdict; an interior node is pending",
      d_tests_test_object_make, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_object_metadata_rows
//   constant: the metadata block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_object_metadata_rows[] =
{
    { "d_tests_test_object_metadata_init",
      "init makes D_TEST_METADATA_INIT's container, and refuses NULL",
      d_tests_test_object_metadata_init, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_metadata_bind",
      "storage is bound and the container empty; NULL storage needs 0",
      d_tests_test_object_metadata_bind, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_metadata_set",
      "set adds, replaces in place, fills up, and refuses what it cannot",
      d_tests_test_object_metadata_set, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_metadata_get",
      "get gives a value or MISS, and contains tells a null value apart",
      d_tests_test_object_metadata_get, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_metadata_rows",
      "rows are counted and given back in insertion order",
      d_tests_test_object_metadata_rows, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_object_metadata_null",
      "a NULL container reads as empty and refuses writes",
      d_tests_test_object_metadata_null, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// D_INTERNAL_TESTS_TEST_OBJECT_COUNT
//   macro: the number of rows in a block's array.
#define D_INTERNAL_TESTS_TEST_OBJECT_COUNT(_rows)                              \
    (sizeof(_rows) / sizeof((_rows)[0]))

// dj_internal_tests_test_object_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_object_blocks[] =
{
    { "node",
      "the shared test node",
      dj_internal_tests_test_object_node_rows,
      D_INTERNAL_TESTS_TEST_OBJECT_COUNT(
          dj_internal_tests_test_object_node_rows) },
    { "metadata",
      "the node's container of borrowed rows",
      dj_internal_tests_test_object_metadata_rows,
      D_INTERNAL_TESTS_TEST_OBJECT_COUNT(
          dj_internal_tests_test_object_metadata_rows) }
};

// dj_internal_tests_test_object_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_object_module =
{
    "test_object",
    "modules/test/c/test_object.h and test_metadata.h: the node and its rows",
    dj_internal_tests_test_object_blocks,
    D_INTERNAL_TESTS_TEST_OBJECT_COUNT(dj_internal_tests_test_object_blocks)
};

// d_tests_test_object_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_object_spec(void)
{
    return &dj_internal_tests_test_object_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_OBJECT_TESTS_H
