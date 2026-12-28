/*******************************************************************************
* djinterp [test]                                             test_env_tests.hpp
*
* The test-framework environment headers' C++ suite (modules/test/env/), in
* DTest's C face (modules/test/c/test_suite.h).
*   The C suite (../c/test_env_tests.h) holds the headers to what must be true
* in C; this one holds them to what must be true in C++, at the level the
* build compiles it: the frameworks written for C++ are available exactly
* where their C++ level holds, and the C frameworks' level is C++11. Its
* overrides block pre-defines flags, as the C suite's does, for the cases a
* C translation unit cannot see.
*
*
* requires:  C++20
* path:      /tests/djinterp/modules/test/cpp/test_env_tests.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.12
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TESTS
    -----
    1.  Levels
    2.  Overrides
2.  SPEC
    ----
    1.  The provider
*/

#ifndef DJINTERP_TESTS_CPP_TEST_ENV_TESTS_HPP
#define DJINTERP_TESTS_CPP_TEST_ENV_TESTS_HPP 1

// djinterp
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_*
#include "../../../../../inc/djinterp/modules/test/env/env_test_frameworks.h"  // tested


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TESTS
//==============================================================================

// 1.1    Levels
//------------------------------------------------------------------------------
bool d_tests_test_env_cpp_levels(void);

bool d_tests_test_env_cpp_available(void);

// 1.2    Overrides
//------------------------------------------------------------------------------
bool d_tests_test_env_cpp_override_levels(void);


//==============================================================================
// 2.  SPEC
//==============================================================================

// 2.1    The provider
//------------------------------------------------------------------------------
#ifdef DTEST_SPEC_MODE

// d_tests_test_env_cpp_level_rows
//   constant: the levels block's rows.
static const struct dj_test_case_spec d_tests_test_env_cpp_level_rows[] =
{
    { "d_tests_test_env_cpp_levels",
      "each framework's language test is its level, read in C++",
      d_tests_test_env_cpp_levels, 0u, NULL, NULL, __FILE__, __LINE__ },
    { "d_tests_test_env_cpp_available",
      "in C++, available is present and the level holds, for every one",
      d_tests_test_env_cpp_available, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_test_env_cpp_override_rows
//   constant: the overrides block's rows.
static const struct dj_test_case_spec d_tests_test_env_cpp_override_rows[] =
{
    { "d_tests_test_env_cpp_override_levels",
      "a pre-defined version or line sets the C++ level it needs",
      d_tests_test_env_cpp_override_levels, 0u, NULL, NULL, __FILE__, __LINE__ }
};

// d_tests_test_env_cpp_blocks
//   constant: the module's blocks.
static const struct dj_test_block_spec d_tests_test_env_cpp_blocks[] =
{
    { "levels",
      "the framework headers in C++, as detected where the suite runs",
      d_tests_test_env_cpp_level_rows,
      sizeof(d_tests_test_env_cpp_level_rows) /
          sizeof(d_tests_test_env_cpp_level_rows[0]) },
    { "overrides",
      "flags pre-defined before the headers are read",
      d_tests_test_env_cpp_override_rows,
      sizeof(d_tests_test_env_cpp_override_rows) /
          sizeof(d_tests_test_env_cpp_override_rows[0]) }
};

// d_tests_test_env_cpp_module
//   constant: the module spec.
static const struct dj_test_module_spec d_tests_test_env_cpp_module =
{
    "test_env_cpp",
    "modules/test/env/: the test-framework environment headers, in C++",
    d_tests_test_env_cpp_blocks,
    sizeof(d_tests_test_env_cpp_blocks) /
        sizeof(d_tests_test_env_cpp_blocks[0])
};

// d_tests_test_env_cpp_spec
//   function: the suite's provider.
D_STATIC_INLINE
const struct dj_test_module_spec*
d_tests_test_env_cpp_spec(void)
{
    return &d_tests_test_env_cpp_module;
}

#endif  // DTEST_SPEC_MODE

D_EXTERN_C_END


#endif  // DJINTERP_TESTS_CPP_TEST_ENV_TESTS_HPP
