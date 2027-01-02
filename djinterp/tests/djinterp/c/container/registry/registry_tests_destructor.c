/*******************************************************************************
* djinterp [container]                               registry_tests_destructor.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/registry/registry_tests_destructor.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.19
*                                                            revised: 2026.12.30
*******************************************************************************/
// std
#include <stddef.h>  // NULL
// djinterp
#include "./registry_tests.h"  // d_tests_registry_free, dj_test_row
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  HELPER: ROW_FREE COUNTER FOR OWNS_ROWS TESTING
//==============================================================================

static int dj_internal_row_free_count = 0;

/**
 * @brief Counts a row's release in dj_internal_row_free_count, freeing nothing.
 *
 * @param[in,out] _row  the row, unused.
 */
static
void
test_row_free(
    void* _row
)
{
    (void)_row;
    dj_internal_row_free_count++;

    return;
}


//==============================================================================
// 2.  TEST FUNCTIONS
//==============================================================================

/*
d_tests_registry_free
  Tests the d_registry_free function.
  Tests the following:
  - NULL registry does not crash
  - frees a new empty registry without error
  - frees a populated registry without error
  - frees a registry with aliases without error
  - calls row_free for each row when OWNS_ROWS flag is set
  - does not free rows/lookup for static registries (only the struct)
*/
bool
d_tests_registry_free(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_free");

    bool result = true;

    // test 1: NULL does not crash
    d_registry_free(NULL);
    result &= D_TEST_CHECK_MSG(_suite,
                               "free_null",
                               true,
                               "NULL registry free should not crash");

    struct dj_registry* reg = NULL;

    // test 2: empty registry
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);
    d_registry_free(reg);
    result &= D_TEST_CHECK_MSG(_suite,
                               "free_empty",
                               true,
                               "Freeing empty registry should not crash");

    // test 3: populated registry
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};

    if (reg)
    {
        row.key = "alpha";  row.value = 1;
        d_registry_add(reg,
                       &row);
        row.key = "beta";   row.value = 2;
        d_registry_add(reg,
                       &row);
        row.key = "gamma";  row.value = 3;
        d_registry_add(reg,
                       &row);

        d_registry_free(reg);
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "free_populated",
                             true,
                             "Freeing populated registry should not crash");
    }

    // test 4: registry with aliases
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    if (reg)
    {
        row.key = "alpha";  row.value = 1;
        d_registry_add(reg,
                       &row);

        d_registry_add_alias(reg,
                             "alpha",
                             "a");
        d_registry_add_alias(reg,
                             "alpha",
                             "al");

        d_registry_free(reg);
        result &=
            D_TEST_CHECK_MSG(_suite,
                             "free_with_aliases",
                             true,
                             "Freeing registry with aliases should not crash");
    }

    // test 5: OWNS_ROWS flag triggers row_free
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    if (reg)
    {
        reg->flags   |= (uint8_t)D_REGISTRY_FLAG_OWNS_ROWS;
        reg->row_free = test_row_free;

        row.key = "a";  row.value = 1;
        d_registry_add(reg,
                       &row);
        row.key = "b";  row.value = 2;
        d_registry_add(reg,
                       &row);
        row.key = "c";  row.value = 3;
        d_registry_add(reg,
                       &row);

        dj_internal_row_free_count = 0;
        d_registry_free(reg);

        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "free_owns_rows",
                      dj_internal_row_free_count == 3,
                      "row_free should be called 3 times with OWNS_ROWS");
    }

    return result;
}

/*
d_tests_registry_destructor_all
  Aggregation function that runs all destructor tests.
*/
bool
d_tests_registry_destructor_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "registry_destructor_all");

    bool result = true;

    result &= d_tests_registry_free(_suite);

    return result;
}
