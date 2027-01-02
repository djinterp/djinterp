/*******************************************************************************
* djinterp [test]                                   test_cvar_tests_predicates.c
*
* test_cvar.h's suite, block "cvar_predicate_all": each row's command_flags,
* IS_CONFIG and IS_METADATA where they belong and nowhere else, IS_REQUIRED on
* none.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_cvar_tests_predicates.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.30
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_cvar_tests.h"  // corresponding header

// std
#include <string.h>  // memset


//==============================================================================
// 11. PREDICATE FUNCTION TESTS
//==============================================================================

/*
  The first five tests read each row's command_flags; the sixth calls the three
predicates themselves, d_test_registry_is_config_row,
d_test_registry_is_metadata_row and d_test_registry_is_required_row, which
test_cvar.c defines with external linkage for the registry iterator. The
FOREACH_CONFIG and FOREACH_METADATA macros that pass them to it are tested in
section XII (table integrity).
*/

/*
d_tests_cvar_predicate_config_true
  Tests that config entries have the IS_CONFIG command flag set.
  Tests the following:
  - "config-enabled" row has IS_CONFIG bit set
  - "timeout" row has IS_CONFIG bit set
*/
bool
d_tests_cvar_predicate_config_true(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_predicate_config_true");

    bool result = true;

    d_test_registry_init();

    // test 1: config-enabled has IS_CONFIG
    struct dj_test_registry_row* row = d_test_registry_find("config-enabled");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_config_true_enabled",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_CONFIG) != 0) ),
                              "'config-enabled' should have IS_CONFIG "
                              "command flag") && result;

    // test 2: timeout has IS_CONFIG
    row = d_test_registry_find("timeout");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_config_true_timeout",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_CONFIG) != 0) ),
                              "'timeout' should have IS_CONFIG command flag")
             && result;

    return result;
}

/*
d_tests_cvar_predicate_config_false
  Tests that metadata entries do NOT have the IS_CONFIG command flag.
  Tests the following:
  - "authors" row does not have IS_CONFIG bit set
  - "name" row does not have IS_CONFIG bit set
*/
bool
d_tests_cvar_predicate_config_false(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_predicate_config_false");

    bool result = true;

    d_test_registry_init();

    // test 1: authors does NOT have IS_CONFIG
    struct dj_test_registry_row* row = d_test_registry_find("authors");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_config_false_authors",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_CONFIG) == 0) ),
                              "'authors' should not have IS_CONFIG "
                              "command flag") && result;

    // test 2: name does NOT have IS_CONFIG
    row = d_test_registry_find("name");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_config_false_name",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_CONFIG) == 0) ),
                              "'name' should not have IS_CONFIG command flag")
             && result;

    return result;
}

/*
d_tests_cvar_predicate_metadata_true
  Tests that metadata entries have the IS_METADATA command flag set.
  Tests the following:
  - "authors" row has IS_METADATA bit set
  - "description" row has IS_METADATA bit set
*/
bool
d_tests_cvar_predicate_metadata_true(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_predicate_metadata_true");

    bool result = true;

    d_test_registry_init();

    // test 1: authors has IS_METADATA
    struct dj_test_registry_row* row = d_test_registry_find("authors");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_metadata_true_authors",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_METADATA) != 0) ),
                              "'authors' should have IS_METADATA command flag")
             && result;

    // test 2: description has IS_METADATA
    row = d_test_registry_find("description");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_metadata_true_description",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_METADATA) != 0) ),
                              "'description' should have IS_METADATA "
                              "command flag") && result;

    return result;
}

/*
d_tests_cvar_predicate_metadata_false
  Tests that config entries do NOT have the IS_METADATA command flag.
  Tests the following:
  - "config-enabled" row does not have IS_METADATA bit set
  - "skip" row does not have IS_METADATA bit set
*/
bool
d_tests_cvar_predicate_metadata_false(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_predicate_metadata_false");

    bool result = true;

    d_test_registry_init();

    // test 1: config-enabled does NOT have IS_METADATA
    struct dj_test_registry_row* row = d_test_registry_find("config-enabled");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_metadata_false_enabled",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_METADATA) == 0) ),
                              "'config-enabled' should not have IS_METADATA "
                              "command flag") && result;

    // test 2: skip does NOT have IS_METADATA
    row = d_test_registry_find("skip");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_metadata_false_skip",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_METADATA) == 0) ),
                              "'skip' should not have IS_METADATA command flag")
             && result;

    return result;
}

/*
d_tests_cvar_predicate_required_false
  Tests that no current rows have the IS_REQUIRED command flag.
  Tests the following:
  - "config-enabled" does not have IS_REQUIRED
  - "authors" does not have IS_REQUIRED
  - "name" does not have IS_REQUIRED
*/
bool
d_tests_cvar_predicate_required_false(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_predicate_required_false");

    bool result = true;

    d_test_registry_init();

    // test 1: config-enabled is NOT required
    struct dj_test_registry_row* row = d_test_registry_find("config-enabled");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_required_false_enabled",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_REQUIRED) == 0) ),
                              "'config-enabled' should not have "
                              "IS_REQUIRED flag") && result;

    // test 2: authors is NOT required
    row = d_test_registry_find("authors");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_required_false_authors",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_REQUIRED) == 0) ),
                              "'authors' should not have IS_REQUIRED flag")
             && result;

    // test 3: name is NOT required
    row = d_test_registry_find("name");

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_required_false_name",
                              ( (row != NULL) &&
                                ((row->command_flags
                                  & D_TEST_REGISTRY_FLAG_IS_REQUIRED) == 0) ),
                              "'name' should not have IS_REQUIRED flag")
             && result;

    return result;
}

/*
d_tests_cvar_predicate_functions
  Tests the three predicates by calling them.
  Tests the following:
  - on every row of the registry, each predicate says what the row's own
    command_flags bit says, with and without a context
  - a row with all three bits set is all three, and one with none is none
*/
bool
d_tests_cvar_predicate_functions(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_predicate_functions");

    bool   result = true;
    bool   agree  = true;
    size_t rows   = 0;

    d_test_registry_init();

    // test 1: each predicate agrees with its bit on every row
    D_TEST_REGISTRY_FOREACH(row)
    {
        const bool config   =
            ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_CONFIG) != 0);
        const bool metadata =
            ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_METADATA) != 0);
        const bool required =
            ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_REQUIRED) != 0);

        agree = ( agree                                                 &&
                  (d_test_registry_is_config_row(row, NULL) == config)  &&
                  (d_test_registry_is_metadata_row(row, NULL) ==
                       metadata)                                        &&
                  (d_test_registry_is_required_row(row, NULL) ==
                       required)                                        &&
                  (d_test_registry_is_config_row(row, &rows) == config) );
        rows++;
    }

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_functions_every_row",
                              ( (rows > 0) &&
                                agree ),
                              "each predicate should say what its row's "
                              "flag says") && result;

    // test 2: a row with every bit, and one with none
    struct dj_test_registry_row all;
    struct dj_test_registry_row none;

    memset(&all, 0, sizeof(all));
    memset(&none, 0, sizeof(none));
    all.command_flags = (uint16_t)(D_TEST_REGISTRY_FLAG_IS_CONFIG   |
                                   D_TEST_REGISTRY_FLAG_IS_METADATA |
                                   D_TEST_REGISTRY_FLAG_IS_REQUIRED);

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_functions_all_bits",
                              ( d_test_registry_is_config_row(&all, NULL)    &&
                                d_test_registry_is_metadata_row(&all, NULL)  &&
                                d_test_registry_is_required_row(&all, NULL) ),
                              "a row with every bit should be every kind")
             && result;

    result = D_TEST_CHECK_MSG(_suite,
                              "predicate_functions_no_bits",
                              ( (!d_test_registry_is_config_row(&none,
                                                                NULL))    &&
                                (!d_test_registry_is_metadata_row(&none,
                                                                  NULL))  &&
                                (!d_test_registry_is_required_row(&none,
                                                                  NULL)) ),
                              "a row with no bit should be no kind")
             && result;

    return result;
}

/*
d_tests_cvar_predicate_all
  Aggregation function that runs all predicate function tests.
*/
bool
d_tests_cvar_predicate_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "cvar_predicate_all");

    bool result = true;

    result = d_tests_cvar_predicate_config_true(_suite)    && result;
    result = d_tests_cvar_predicate_config_false(_suite)   && result;
    result = d_tests_cvar_predicate_metadata_true(_suite)  && result;
    result = d_tests_cvar_predicate_metadata_false(_suite) && result;
    result = d_tests_cvar_predicate_required_false(_suite) && result;
    result = d_tests_cvar_predicate_functions(_suite)      && result;

    return result;
}
