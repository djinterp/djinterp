/*******************************************************************************
* djinterp [test]                                     test_suite_machine_tests.h
*
* DTest's suite for its test djin, section 3.8 of test_suite.h: the
* option_env schema of a run's options, and the reader that turns a frame
* into options.
*   The section compiles only with D_CFG_TEST_MACHINE, so the suite has a leaf
* of its own that sets it; built without it, each of its tests skips.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_suite_machine_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The djin
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_SUITE_MACHINE_TESTS_H
#define DJINTERP_TESTS_C_TEST_SUITE_MACHINE_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The djin
//------------------------------------------------------------------------------
bool
d_tests_test_suite_machine_schema(void);

bool
d_tests_test_suite_machine_defaults(void);

bool
d_tests_test_suite_machine_bound(void);

bool
d_tests_test_suite_machine_refused(void);

bool
d_tests_test_suite_machine_djin(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_suite_machine_rows
//   constant: the djin block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_suite_machine_rows[] =
{
    { "d_tests_test_suite_machine_schema",
      "fifty-eight variables, declared once, with the knobs as defaults",
      d_tests_test_suite_machine_schema, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_machine_defaults",
      "a frame that binds nothing, or none at all, reads the knobs",
      d_tests_test_suite_machine_defaults, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_machine_bound",
      "bindings made by text become a run's options",
      d_tests_test_suite_machine_bound, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_machine_refused",
      "a value out of range or unknown is refused; an unbuilt mode by name",
      d_tests_test_suite_machine_refused, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_suite_machine_djin",
      "the djin test: registered, bound by full name and the environment",
      d_tests_test_suite_machine_djin, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_suite_machine_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec
dj_internal_tests_test_suite_machine_blocks[] =
{
    { "djin",
      "a run's options as an option_env schema",
      dj_internal_tests_test_suite_machine_rows,
      sizeof(dj_internal_tests_test_suite_machine_rows) /
          sizeof(dj_internal_tests_test_suite_machine_rows[0]) }
};

// dj_internal_tests_test_suite_machine_module
//   constant: the module spec.
static const struct dj_test_module_spec
dj_internal_tests_test_suite_machine_module =
{
    "test_suite_machine",
    "modules/test/c: the test djin, a run's options as variables",
    dj_internal_tests_test_suite_machine_blocks,
    sizeof(dj_internal_tests_test_suite_machine_blocks) /
        sizeof(dj_internal_tests_test_suite_machine_blocks[0])
};

// d_tests_test_suite_machine_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_suite_machine_spec(void)
{
    return &dj_internal_tests_test_suite_machine_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_SUITE_MACHINE_TESTS_H
