/*******************************************************************************
* djinterp [test]                              test_cvar_tests_table_integrity.c
*
* test_cvar.h's suite, block "cvar_table_integrity_all": every row's key and
* help text set, its command flags right, and 25 rows, 8 config and 17 metadata.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_cvar_tests_table_integrity.c
* link(s):   TBA
* author(s): TBA                                             created: 2026.10.30
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./test_cvar_tests.h"  // corresponding header


//==============================================================================
// 12. REGISTRY TABLE INTEGRITY TESTS
//==============================================================================

/*
d_tests_cvar_table_keys_non_null
  Tests that all registry rows have non-NULL key strings.
  Tests the following:
  - Every row iterated via D_TEST_REGISTRY_FOREACH has a non-NULL key
*/
bool
d_tests_cvar_table_keys_non_null(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_table_keys_non_null");

    bool result = true;

    d_test_registry_init();

    bool   all_non_null = true;
    size_t count        = 0;

    D_TEST_REGISTRY_FOREACH(row)
    {
        // a row without a key
        if (row->key == NULL)
        {
            all_non_null = false;
        }

        count++;
    }

    // test 1: all keys are non-NULL
    result = D_TEST_CHECK_MSG(_suite,
                              "table_keys_all_non_null",
                              all_non_null,
                              "All registry rows should have "
                              "non-NULL key strings") && result;

    // test 2: iteration visited at least one row
    result = D_TEST_CHECK_MSG(_suite,
                              "table_keys_iterated",
                              count > 0,
                              "D_TEST_REGISTRY_FOREACH should iterate at "
                              "least one row") && result;

    return result;
}

/*
d_tests_cvar_table_help_non_null
  Tests that all registry rows have non-NULL help text.
  Tests the following:
  - Every row has a non-NULL help member
*/
bool
d_tests_cvar_table_help_non_null(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_table_help_non_null");

    bool result = true;

    d_test_registry_init();

    bool all_non_null = true;

    D_TEST_REGISTRY_FOREACH(row)
    {
        // a row without help text
        if (row->help == NULL)
        {
            all_non_null = false;
        }
    }

    // test 1: all help strings are non-NULL
    result = D_TEST_CHECK_MSG(_suite,
                              "table_help_all_non_null",
                              all_non_null,
                              "All registry rows should have "
                              "non-NULL help text") && result;

    return result;
}

/*
d_tests_cvar_table_config_flags
  Tests that config rows have the IS_CONFIG command flag set.
  Tests the following:
  - All rows with IS_CONFIG counted via D_TEST_REGISTRY_FOREACH
  - Config count is 8
*/
bool
d_tests_cvar_table_config_flags(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_table_config_flags");

    bool result = true;

    d_test_registry_init();

    bool   all_valid    = true;
    size_t config_count = 0;

    D_TEST_REGISTRY_FOREACH(row)
    {
        // a config row
        if ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_CONFIG) != 0)
        {
            config_count++;

            // verify the row also has a non-NULL key
            if (row->key == NULL)
            {
                all_valid = false;
            }
        }
    }

    // test 1: all config rows are valid
    result = D_TEST_CHECK_MSG(_suite,
                              "table_config_flags_set",
                              all_valid,
                              "All config rows should have valid key strings")
             && result;

    // test 2: config count is 8
    result = D_TEST_CHECK_MSG(_suite,
                              "table_config_count_8",
                              config_count == 8,
                              "Should have exactly 8 config rows") && result;

    return result;
}

/*
d_tests_cvar_table_metadata_flags
  Tests that metadata rows have the IS_METADATA command flag set.
  Tests the following:
  - All rows with IS_METADATA counted via D_TEST_REGISTRY_FOREACH
  - Metadata count is 17
*/
bool
d_tests_cvar_table_metadata_flags(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_table_metadata_flags");

    bool result = true;

    d_test_registry_init();

    bool   all_valid      = true;
    size_t metadata_count = 0;

    D_TEST_REGISTRY_FOREACH(row)
    {
        // a metadata row
        if ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_METADATA) != 0)
        {
            metadata_count++;

            // verify the row also has a non-NULL key
            if (row->key == NULL)
            {
                all_valid = false;
            }
        }
    }

    // test 1: all metadata rows are valid
    result = D_TEST_CHECK_MSG(_suite,
                              "table_metadata_flags_set",
                              all_valid,
                              "All metadata rows should have valid key strings")
             && result;

    // test 2: metadata count is 17
    result = D_TEST_CHECK_MSG(_suite,
                              "table_metadata_count_17",
                              metadata_count == 17,
                              "Should have exactly 17 metadata rows") && result;

    return result;
}

/*
d_tests_cvar_table_row_counts
  Tests the total row count and config/metadata breakdown.
  Tests the following:
  - Total row count is 25
  - Config (8) + metadata (17) = 25
*/
bool
d_tests_cvar_table_row_counts(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "cvar_table_row_counts");

    bool result = true;

    d_test_registry_init();

    size_t total_count    = 0;
    size_t config_count   = 0;
    size_t metadata_count = 0;

    D_TEST_REGISTRY_FOREACH(row)
    {
        total_count++;

        // a config row
        if ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_CONFIG) != 0)
        {
            config_count++;
        }

        // a metadata row
        if ((row->command_flags & D_TEST_REGISTRY_FLAG_IS_METADATA) != 0)
        {
            metadata_count++;
        }
    }

    // test 1: total count is 25
    result = D_TEST_CHECK_MSG(_suite,
                              "table_total_count_25",
                              total_count == 25,
                              "Total registry row count should be 25")
             && result;

    // test 2: config + metadata = total
    result = D_TEST_CHECK_MSG(_suite,
                              "table_config_plus_metadata",
                              config_count + metadata_count == total_count,
                              "Config count + metadata count should "
                              "equal total count") && result;

    // test 3: explicit breakdown
    result = D_TEST_CHECK_MSG(_suite,
                              "table_breakdown_8_17",
                              ( (config_count == 8) &&
                                (metadata_count == 17) ),
                              "Should have 8 config rows and 17 metadata rows")
             && result;

    return result;
}

/*
d_tests_cvar_table_integrity_all
  Aggregation function that runs all table integrity tests.
*/
bool
d_tests_cvar_table_integrity_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "cvar_table_integrity_all");

    bool result = true;

    result = d_tests_cvar_table_keys_non_null(_suite)  && result;
    result = d_tests_cvar_table_help_non_null(_suite)  && result;
    result = d_tests_cvar_table_config_flags(_suite)   && result;
    result = d_tests_cvar_table_metadata_flags(_suite) && result;
    result = d_tests_cvar_table_row_counts(_suite)     && result;

    return result;
}
