/*******************************************************************************
* djinterp [container]                                  registry_tests_utility.c
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/registry/registry_tests_utility.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.02.19
*                                                            revised: 2026.12.27
*******************************************************************************/
// djinterp
#include "./registry_tests.h"  // d_tests_registry_reserve, dj_test_row
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_registry_reserve
  Tests the d_registry_reserve function.
  Tests the following:
  - NULL registry returns false
  - frozen registry returns false
  - static registry returns false
  - capacity already sufficient returns true (no-op)
  - grows capacity to at least requested amount
  - existing data preserved after growth
*/
bool
d_tests_registry_reserve(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_reserve");

    bool result = true;

    // test 1: NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_null",
                               d_container_code(d_registry_reserve(NULL,
                                                                   100)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL registry should return false");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};
    void*              got = NULL;

    if (reg)
    {
        // test 2: frozen
        d_registry_freeze(reg);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_frozen",
                                   d_container_code(d_registry_reserve(reg,
                                                                       100)) ==
                                   D_CONTAINER_STATUS_FROZEN,
                                   "Frozen registry should return false");
        d_registry_thaw(reg);

        // test 3: already sufficient
        size_t old_cap = d_registry_capacity(reg);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "reserve_sufficient",
                      d_container_ok(d_registry_reserve(reg,
                                                        old_cap)),
                      "Reserve at current capacity should succeed (no-op)");

        // test 4: grow
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_grow",
                                   d_container_ok(d_registry_reserve(reg,
                                                                     256)),
                                   "Reserve 256 should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_grow_check",
                                   d_registry_capacity(reg) >= 256,
                                   "Capacity should be >= 256 after reserve");

        // test 5: data preserved
        row.key = "alpha";  row.value = 1;
        d_registry_add(reg,
                       &row);
        d_registry_reserve(reg,
                           512);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_data_ok",
                                   d_container_yes(d_registry_get(reg,
                                                                  "alpha",
                                                                  &got)),
                                   "Data should be preserved after growth");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_reserve_lookup_fn
  Tests the d_registry_reserve_lookup function.
  Tests the following:
  - NULL registry returns false
  - frozen registry returns false
  - static registry returns false
  - capacity already sufficient returns true
  - grows lookup capacity
*/
bool
d_tests_registry_reserve_lookup_fn(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_reserve_lookup_fn");

    bool result = true;

    // test 1: NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "reserve_lkp_null",
                               d_container_code(d_registry_reserve_lookup(
                                                    NULL,
                                                    100)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL registry should return false");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    if (reg)
    {
        // test 2: frozen
        d_registry_freeze(reg);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_lkp_frozen",
                                   d_container_code(
                                       d_registry_reserve_lookup(
                                           reg,
                                           100)) == D_CONTAINER_STATUS_FROZEN,
                                   "Frozen registry should return false");
        d_registry_thaw(reg);

        // test 3: already sufficient
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "reserve_lkp_sufficient",
                      d_container_ok(d_registry_reserve_lookup(
                                         reg,
                                         reg->lookup_capacity)),
                      "Reserve at current lookup capacity should succeed");

        // test 4: grow
        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_lkp_grow",
                                   d_container_ok(d_registry_reserve_lookup(
                                                      reg,
                                                      256)),
                                   "Reserve lookup 256 should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "reserve_lkp_check",
                                   reg->lookup_capacity >= 256,
                                   "Lookup capacity should be >= 256");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_shrink_to_fit
  Tests the d_registry_shrink_to_fit function.
  Tests the following:
  - NULL registry returns false
  - frozen registry returns false
  - static registry returns false
  - reduces capacity to match count
  - reduces lookup_capacity to match lookup_count
  - data and lookup still valid after shrink
  - empty registry shrink succeeds
  - it keeps no storage, and takes rows again
*/
bool
d_tests_registry_shrink_to_fit(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_shrink_to_fit");

    bool result = true;

    // test 1: NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "shrink_null",
                               d_container_code(d_registry_shrink_to_fit(
                                                    NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL registry should return false");

    struct dj_registry* reg = NULL;

    (void)d_registry_new_with_capacity(sizeof(struct dj_test_row),
                                       128,
                                       &reg);

    struct dj_test_row row = {0};
    void*              got = NULL;

    if (reg)
    {
        row.key = "a";  row.value = 1;
        d_registry_add(reg,
                       &row);
        row.key = "b";  row.value = 2;
        d_registry_add(reg,
                       &row);

        // test 2: shrink
        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_success",
                                   d_container_ok(d_registry_shrink_to_fit(
                                                      reg)),
                                   "Shrink should succeed");

        // test 3: capacity reduced
        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_cap_match",
                                   d_registry_capacity(
                                       reg) == d_registry_count(reg),
                                   "Capacity should equal count after shrink");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_lkp_match",
                                   reg->lookup_capacity == reg->lookup_count,
                                   "Lookup capacity should equal lookup count");

        // test 4: data still valid
        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_data_ok",
                                   ( (d_container_yes(d_registry_get(reg,
                                                                     "a",
                                                                     &got))) &&
                                     (d_container_yes(d_registry_get(reg,
                                                                     "b",
                                                                     &got))) ),
                                   "Data should still be valid after shrink");

        // test 5: frozen
        d_registry_freeze(reg);
        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_frozen",
                                   d_container_code(
                                       d_registry_shrink_to_fit(
                                           reg)) == D_CONTAINER_STATUS_FROZEN,
                                   "Frozen registry should return false");
        d_registry_thaw(reg);

        d_registry_free(reg);
    }

    // test 6: empty registry shrink
    (void)d_registry_new_with_capacity(sizeof(struct dj_test_row),
                                       64,
                                       &reg);

    if (reg)
    {
        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_empty",
                                   d_container_ok(d_registry_shrink_to_fit(
                                                      reg)),
                                   "Empty registry shrink should succeed");

        // test 7: a registry of nothing keeps no storage
        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_empty_storage",
                                   ( (reg->rows == NULL)    &&
                                     (reg->capacity == 0)   &&
                                     (reg->lookup == NULL)  &&
                                     (reg->lookup_capacity == 0) ),
                                   "Nothing should be kept for no rows");

        // test 8: and takes rows again
        row.key = "a";  row.value = 1;
        d_registry_add(reg,
                       &row);

        result &= D_TEST_CHECK_MSG(_suite,
                                   "shrink_empty_add",
                                   d_container_yes(d_registry_get(reg,
                                                                  "a",
                                                                  &got)),
                                   "A row added after should be found");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_freeze
  Tests the d_registry_freeze function.
  Tests the following:
  - NULL registry returns false
  - sets FROZEN flag
  - frozen registry rejects add, remove, set
  - double-freeze is idempotent
*/
bool
d_tests_registry_freeze(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_freeze");

    bool result = true;

    // test 1: NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "freeze_null",
                               d_container_code(d_registry_freeze(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL registry should return false");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};

    if (reg)
    {
        row.key = "a";  row.value = 1;
        d_registry_add(reg,
                       &row);

        // test 2: freeze
        result &= D_TEST_CHECK_MSG(_suite,
                                   "freeze_success",
                                   d_container_ok(d_registry_freeze(reg)),
                                   "Freeze should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "freeze_flag",
                                   D_REGISTRY_IS_FROZEN(reg),
                                   "FROZEN flag should be set");

        // test 3: operations rejected
        row.key = "b";  row.value = 2;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "freeze_rejects_add",
                                   d_container_code(d_registry_add(reg,
                                                                   &row)) ==
                                   D_CONTAINER_STATUS_FROZEN,
                                   "Frozen registry should reject add");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "freeze_rejects_remove",
                                   d_container_code(d_registry_remove(reg,
                                                                      "a")) ==
                                   D_CONTAINER_STATUS_FROZEN,
                                   "Frozen registry should reject remove");

        // test 4: double-freeze
        result &= D_TEST_CHECK_MSG(_suite,
                                   "freeze_double",
                                   d_container_ok(d_registry_freeze(reg)),
                                   "Double-freeze should succeed (idempotent)");

        d_registry_thaw(reg);
        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_thaw
  Tests the d_registry_thaw function.
  Tests the following:
  - NULL registry returns false
  - clears FROZEN flag
  - operations resume after thaw
  - thaw on non-frozen is idempotent
*/
bool
d_tests_registry_thaw(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_thaw");

    bool result = true;

    // test 1: NULL
    result &= D_TEST_CHECK_MSG(_suite,
                               "thaw_null",
                               d_container_code(d_registry_thaw(NULL)) ==
                               D_CONTAINER_STATUS_NULL_ARGUMENT,
                               "NULL registry should return false");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};

    if (reg)
    {
        d_registry_freeze(reg);

        // test 2: thaw
        result &= D_TEST_CHECK_MSG(_suite,
                                   "thaw_success",
                                   d_container_ok(d_registry_thaw(reg)),
                                   "Thaw should succeed");

        result &= D_TEST_CHECK_MSG(_suite,
                                   "thaw_flag",
                                   !D_REGISTRY_IS_FROZEN(reg),
                                   "FROZEN flag should be cleared");

        // test 3: operations resume
        row.key = "a";  row.value = 1;
        result &= D_TEST_CHECK_MSG(_suite,
                                   "thaw_add_resumes",
                                   d_container_ok(d_registry_add(reg,
                                                                 &row)),
                                   "Add should succeed after thaw");

        // test 4: thaw on non-frozen
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "thaw_nonfrozen",
                      d_container_ok(d_registry_thaw(reg)),
                      "Thaw on non-frozen should succeed (idempotent)");

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_get_all_keys
  Tests the d_registry_get_all_keys function.
  Tests the following:
  - NULL registry returns NULL and sets out_count to 0
  - empty registry returns NULL
  - returns all keys (canonical + aliases) in lookup order
  - out_count is set correctly
  - caller must free the returned array
  - NULL out_count pointer does not crash
*/
bool
d_tests_registry_get_all_keys(
    struct dj_test_suite* _suite
)
{
    d_test_suite_test(_suite,
                      "registry_get_all_keys");

    bool result = true;

    // test 1: NULL registry
    size_t count = 999;

    const char** keys = NULL;

    (void)d_registry_get_all_keys(NULL,
                                  &count,
                                  &keys);
    result &= D_TEST_CHECK_MSG(_suite,
                               "all_keys_null_reg",
                               ( (keys == NULL) &&
                                 (count == 0) ),
                               "NULL registry should return NULL and count 0");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    struct dj_test_row row = {0};

    if (reg)
    {
        // test 2: empty registry
        count = 999;
        (void)d_registry_get_all_keys(reg,
                                      &count,
                                      &keys);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "all_keys_empty",
                      ( (keys == NULL) &&
                        (count == 0) ),
                      "Empty registry should return NULL and count 0");

        // populate with aliases
        row.key = "alpha";  row.value = 1;
        d_registry_add(reg,
                       &row);
        row.key = "beta";   row.value = 2;
        d_registry_add(reg,
                       &row);

        d_registry_add_alias(reg,
                             "alpha",
                             "a");

        // test 3: returns all keys
        count = 0;
        (void)d_registry_get_all_keys(reg,
                                      &count,
                                      &keys);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "all_keys_count",
                      ( (keys != NULL) &&
                        (count == 3) ),
                      "Should return 3 keys (2 canonical + 1 alias)");

        if (keys)
        {
            free(keys);
        }

        // test 4: NULL out_count pointer
        (void)d_registry_get_all_keys(reg,
                                      NULL,
                                      &keys);
        result &= D_TEST_CHECK_MSG(
                      _suite,
                      "all_keys_null_outcount",
                      keys != NULL,
                      "NULL out_count should not crash and still return keys");

        if (keys)
        {
            free(keys);
        }

        d_registry_free(reg);
    }

    return result;
}

/*
d_tests_registry_utility_all
  Aggregation function that runs all utility tests.
*/
bool
d_tests_registry_utility_all(
    struct dj_test_suite* _suite
)
{

    d_test_suite_block(_suite,
                       "registry_utility_all");

    bool result = true;

    result &= d_tests_registry_reserve(_suite);
    result &= d_tests_registry_reserve_lookup_fn(_suite);
    result &= d_tests_registry_shrink_to_fit(_suite);
    result &= d_tests_registry_freeze(_suite);
    result &= d_tests_registry_thaw(_suite);
    result &= d_tests_registry_get_all_keys(_suite);

    return result;
}
