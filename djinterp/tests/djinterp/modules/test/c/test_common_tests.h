/*******************************************************************************
* djinterp [test]                                            test_common_tests.h
*
* test_common.h's suite in DTest's C face (modules/test/c/test_suite.h).
*   test_common.h is the DTest vocabulary: the status value set, the three
* identifier types and the five operations on a status. The first block holds
* what a build fixes at compile time; the second, the operations, among them
* the regression for their argument width (the arguments are int64_t, so no
* configured width narrows a value before it is checked).
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_common_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.06
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Values and identifiers
    2.  Operations
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_COMMON_TESTS_H
#define DJINTERP_TESTS_C_TEST_COMMON_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"   // D_TEST_*
#include "../../../../../inc/djinterp/modules/test/c/test_common.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Values and identifiers
//------------------------------------------------------------------------------
bool d_tests_test_common_status_values(void);

bool d_tests_test_common_identifier_types(void);

// 1.2    Operations
//------------------------------------------------------------------------------
bool d_tests_test_common_is_valid(void);

bool d_tests_test_common_or_error(void);

bool d_tests_test_common_is_terminal(void);

bool d_tests_test_common_name(void);

bool d_tests_test_common_worse_of(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_common_value_rows
//   constant: the values block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_common_value_rows[] =
{
    { "d_tests_test_common_status_values",
      "the five statuses are 0 to 4, dense, and both notations agree",
      d_tests_test_common_status_values, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_common_identifier_types",
      "the three types have the signedness and widths their knobs require",
      d_tests_test_common_identifier_types, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_common_operation_rows
//   constant: the operations block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_common_operation_rows[] =
{
    { "d_tests_test_common_is_valid",
      "only 0 to 4 are statuses, at any width the caller holds",
      d_tests_test_common_is_valid, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_common_or_error",
      "a status passes through, anything else becomes error",
      d_tests_test_common_or_error, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_common_is_terminal",
      "every status but pending is an outcome",
      d_tests_test_common_is_terminal, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_common_name",
      "each status has its own name, anything else is unknown",
      d_tests_test_common_name, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_common_worse_of",
      "error > failed > skipped > pending > passed, and invalid is error",
      d_tests_test_common_worse_of, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_common_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_common_blocks[] =
{
    { "values",
      "what a build fixes at compile time",
      dj_internal_tests_test_common_value_rows,
      sizeof(dj_internal_tests_test_common_value_rows) /
          sizeof(dj_internal_tests_test_common_value_rows[0]) },
    { "operations",
      "the five operations on a status",
      dj_internal_tests_test_common_operation_rows,
      sizeof(dj_internal_tests_test_common_operation_rows) /
          sizeof(dj_internal_tests_test_common_operation_rows[0]) }
};

// dj_internal_tests_test_common_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_common_module =
{
    "test_common",
    "modules/test/c/test_common.h: the DTest vocabulary",
    dj_internal_tests_test_common_blocks,
    sizeof(dj_internal_tests_test_common_blocks) /
    sizeof(dj_internal_tests_test_common_blocks[0])
};

// d_tests_test_common_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_common_spec(void)
{
    return &dj_internal_tests_test_common_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_COMMON_TESTS_H
