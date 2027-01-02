/*******************************************************************************
* djinterp [test]                                               test_env_tests.h
*
* The test-framework environment headers' suite (modules/test/env/) in DTest's
* C face (modules/test/c/test_suite.h).
*   The headers detect frameworks this suite cannot count on being installed,
* so it holds them to what must be true wherever it runs: every flag is 0 or
* 1, each rolled-up flag is the conjunction it names, a version is known
* exactly when it is not 0, and the roll-up's sets and count agree with the
* framework headers. The overrides block, in a translation unit that
* pre-defines flags before any header is read, checks that a pre-defined flag
* is taken as given and that what derives from it follows.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_env_tests.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  The base
    2.  The frameworks
    3.  The roll-up
    4.  Overrides
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_C_TEST_ENV_TESTS_H
#define DJINTERP_TESTS_C_TEST_ENV_TESTS_H 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../../inc/djinterp/modules/test/env/env_test_frameworks.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    The base
//------------------------------------------------------------------------------
bool d_tests_test_env_probe(void);

bool d_tests_test_env_lang_level(void);

bool d_tests_test_env_version_encoding(void);

// 1.2    The frameworks
//------------------------------------------------------------------------------
bool d_tests_test_env_cpp_frameworks(void);

bool d_tests_test_env_c_frameworks(void);

bool d_tests_test_env_versions(void);

bool d_tests_test_env_lines(void);

// 1.3    The roll-up
//------------------------------------------------------------------------------
bool d_tests_test_env_identifiers(void);

bool d_tests_test_env_sets(void);

bool d_tests_test_env_count(void);

// 1.4    Overrides
//------------------------------------------------------------------------------
bool d_tests_test_env_override_taken(void);

bool d_tests_test_env_override_derived(void);

bool d_tests_test_env_override_rollup(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// dj_internal_tests_test_env_base_rows
//   constant: the base block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_env_base_rows[] =
{
    { "d_tests_test_env_probe",
      "the __has_include probe finds a standard header and no invented one",
      d_tests_test_env_probe, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_lang_level",
      "the C99-or-C++11 level agrees with env_lang.h",
      d_tests_test_env_lang_level, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_version_encoding",
      "versions encode in order, and an unknown one is below every release",
      d_tests_test_env_version_encoding, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_env_framework_rows
//   constant: the frameworks block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_env_framework_rows[] =
{
    { "d_tests_test_env_cpp_frameworks",
      "the C++ frameworks: available is present and the language takes it",
      d_tests_test_env_cpp_frameworks, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_c_frameworks",
      "the C frameworks: available is present and the language takes it",
      d_tests_test_env_c_frameworks, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_versions",
      "each version is its components encoded, and known when not 0",
      d_tests_test_env_versions, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_lines",
      "Catch2's and cmocka's lines follow their headers and versions",
      d_tests_test_env_lines, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_env_rollup_rows
//   constant: the roll-up block's rows.
static const struct dj_test_case_spec dj_internal_tests_test_env_rollup_rows[] =
{
    { "d_tests_test_env_identifiers",
      "each framework has its own bit, and the groups split them",
      d_tests_test_env_identifiers, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_sets",
      "each set holds exactly the frameworks its flag holds for",
      d_tests_test_env_sets, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_count",
      "the count is the available set's bits, and any is a nonempty set",
      d_tests_test_env_count, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_env_override_rows
//   constant: the overrides block's rows.
static const struct dj_test_case_spec
dj_internal_tests_test_env_override_rows[] =
{
    { "d_tests_test_env_override_taken",
      "a flag pre-defined before the headers is taken as given",
      d_tests_test_env_override_taken, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_override_derived",
      "what derives from a pre-defined flag follows it",
      d_tests_test_env_override_derived, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_override_rollup",
      "the roll-up follows the pre-defined flags",
      d_tests_test_env_override_rollup, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// dj_internal_tests_test_env_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec dj_internal_tests_test_env_blocks[] =
{
    { "base",
      "env_test.h: the probe, the language level and the version encoding",
      dj_internal_tests_test_env_base_rows,
      sizeof(dj_internal_tests_test_env_base_rows) /
          sizeof(dj_internal_tests_test_env_base_rows[0]) },
    { "frameworks",
      "the framework headers, as detected where the suite runs",
      dj_internal_tests_test_env_framework_rows,
      sizeof(dj_internal_tests_test_env_framework_rows) /
          sizeof(dj_internal_tests_test_env_framework_rows[0]) },
    { "rollup",
      "env_test_frameworks.h: identifiers, sets and count",
      dj_internal_tests_test_env_rollup_rows,
      sizeof(dj_internal_tests_test_env_rollup_rows) /
          sizeof(dj_internal_tests_test_env_rollup_rows[0]) },
    { "overrides",
      "flags pre-defined before the headers are read",
      dj_internal_tests_test_env_override_rows,
      sizeof(dj_internal_tests_test_env_override_rows) /
          sizeof(dj_internal_tests_test_env_override_rows[0]) }
};

// dj_internal_tests_test_env_module
//   constant: the module spec.
static const struct dj_test_module_spec dj_internal_tests_test_env_module =
{
    "test_env",
    "modules/test/env/: the test-framework environment headers",
    dj_internal_tests_test_env_blocks,
    sizeof(dj_internal_tests_test_env_blocks) /
    sizeof(dj_internal_tests_test_env_blocks[0])
};

// d_tests_test_env_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_env_spec(void)
{
    return &dj_internal_tests_test_env_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_C_TEST_ENV_TESTS_H
