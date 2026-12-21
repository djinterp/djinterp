/*******************************************************************************
* djinterp [container]                                    registry_tests_batch.c
*
*   Unit tests for how a registry's batch that fails partway ends: all or
* nothing, the default (the knob D_CFG_CONTAINER_BATCH_ATOMIC is 1), checks
* the whole batch, its keys in the registry and against each other, before
* adding any of it; one at a time keeps the rows or aliases added before the
* failure. The call's mode, then the registry's batch flags, then the knob
* choose. Also the key list of an empty registry, which is empty: NULL with
* a count of 0.
* Part of the registry suite, on DTest's C face.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/registry/registry_tests_batch.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.28
*                                                            revised: 2026.12.21
*******************************************************************************/

// djinterp
#include "./registry_tests.h"  // dj_test_row, d_tests_registry_batch_all
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


/*
d_tests_registry_batch_rows
  Tests d_registry_add_rows and d_registry_add_rows_with in each mode.
*/
bool
d_tests_registry_batch_rows(
    struct dj_test_suite* _suite
)
{
    bool               result   = true;
    struct dj_test_row first[2] = { { "x", 1 }, { "y", 2 } };
    struct dj_test_row dup[3]   = { { "a", 1 }, { "x", 2 }, { "b", 3 } };
    struct dj_test_row twice[3] = { { "a", 1 }, { "b", 2 }, { "a", 3 } };
    struct dj_test_row nokey[3] = { { "a", 1 }, { NULL, 2 }, { "b", 3 } };
    struct dj_test_row mixed[3] = { { "a", 1 }, { "A", 2 }, { "b", 3 } };

    d_test_suite_test(_suite,
                      "registry_batch_rows");

    struct dj_registry* reg = NULL;

    // the default, all or nothing: a duplicate in the middle adds nothing
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);
    (void)d_registry_add_rows(reg,
                              first,
                              2);

    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_default_duplicate",
                               d_container_code(d_registry_add_rows(reg,
                                                                    dup,
                                                                    3)) ==
                               D_CONTAINER_STATUS_DUPLICATE,
                               "a batch with a key already there did not fail");
    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_default_unchanged",
                               ( (d_registry_count(reg) == 2) &&
                                 (d_container_code(d_registry_contains(reg,
                                                                       "a")) ==
                                  D_CONTAINER_STATUS_NO) ),
                               "a failed batch changed the registry");

    size_t added = 0;

    // a key twice in the batch, and a row without a key
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "rows_twice_in_batch",
                  ( (d_container_code(
                         d_registry_add_rows_with(
                             reg,
                             twice,
                             3,
                             D_CONTAINER_BATCH_ATOMIC,
                             &added)) == D_CONTAINER_STATUS_DUPLICATE)  &&
                    (added == 0)                                        &&
                    (d_registry_count(reg) == 2) ),
                  "a key twice in the batch was not refused whole");
    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_without_key",
                               ( (d_container_code(d_registry_add_rows_with(
                                                       reg,
                                                       nokey,
                                                       3,
                                                       D_CONTAINER_BATCH_ATOMIC,
                                                       &added)) ==
                                  D_CONTAINER_STATUS_INVALID_ARGUMENT)  &&
                                 (added == 0)                           &&
                                 (d_registry_count(reg) == 2) ),
                               "a row without a key was not refused whole");

    // one at a time: the rows before the failure stay, and are counted
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "rows_partial_duplicate",
                  ( (d_container_code(
                         d_registry_add_rows_with(
                             reg,
                             dup,
                             3,
                             D_CONTAINER_BATCH_PARTIAL,
                             &added)) == D_CONTAINER_STATUS_DUPLICATE)  &&
                    (added == 1)                                        &&
                    (d_registry_count(reg) == 3)                        &&
                    (d_container_yes(d_registry_contains(reg,
                                                         "a"))) ),
                  "one at a time did not keep the row before the failure");

    // the call's mode is not one of the three
    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_bad_mode",
                               d_container_code(d_registry_add_rows_with(
                                                    reg,
                                                    first,
                                                    2,
                                                    (enum dj_container_batch)7,
                                                    NULL)) ==
                               D_CONTAINER_STATUS_INVALID_ARGUMENT,
                               "a mode outside the three was not refused");

    d_registry_free(reg);

    // the registry's flag chooses one at a time; the call's mode overrides it
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);
    (void)d_registry_add_rows(reg,
                              first,
                              2);
    reg->flags |= (uint8_t)D_REGISTRY_FLAG_BATCH_PARTIAL;

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "rows_flag_partial",
                  ( (d_container_code(d_registry_add_rows(reg,
                                                          dup,
                                                          3)) ==
                     D_CONTAINER_STATUS_DUPLICATE) &&
                    (d_registry_count(reg) == 3) ),
                  "the batch flag did not keep the row before the failure");

    dup[0].key = "c";
    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_call_overrides_flag",
                               ( (d_container_code(d_registry_add_rows_with(
                                                       reg,
                                                       dup,
                                                       3,
                                                       D_CONTAINER_BATCH_ATOMIC,
                                                       NULL)) ==
                                  D_CONTAINER_STATUS_DUPLICATE) &&
                                 (d_registry_count(reg) == 3) ),
                               "the call's mode did not override the flag");
    dup[0].key = "a";

    d_registry_free(reg);

    // a batch that succeeds says how many it added, and finds them all
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);

    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_atomic_success",
                               ( (d_container_code(
                                      d_registry_add_rows_with(
                                          reg,
                                          first,
                                          2,
                                          D_CONTAINER_BATCH_ATOMIC,
                                          &added)) == D_CONTAINER_STATUS_OK)  &&
                                 (added == 2)                                 &&
                                 (d_container_yes(d_registry_contains(reg,
                                                                      "x")))  &&
                                 (d_container_yes(d_registry_contains(reg,
                                                                      "y"))) ),
                               "an all-or-nothing batch did not add every row");

    // frozen: nothing is added
    (void)d_registry_freeze(reg);
    result &= D_TEST_CHECK_MSG(_suite,
                               "rows_frozen",
                               d_container_code(
                                   d_registry_add_rows_with(
                                       reg,
                                       twice,
                                       3,
                                       D_CONTAINER_BATCH_ATOMIC,
                                       NULL)) == D_CONTAINER_STATUS_FROZEN,
                               "a frozen registry took a batch");

    d_registry_free(reg);

    // keys that differ only in case are the same key without case
    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);
    reg->flags |= (uint8_t)D_REGISTRY_FLAG_CASE_INSENSITIVE;

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "rows_twice_without_case",
                  ( (d_container_code(d_registry_add_rows(reg,
                                                          mixed,
                                                          3)) ==
                     D_CONTAINER_STATUS_DUPLICATE) &&
                    (d_registry_count(reg) == 0) ),
                  "keys equal without case were not refused whole");

    d_registry_free(reg);

    return result;
}

/*
d_tests_registry_batch_aliases
  Tests d_registry_add_aliases and d_registry_add_aliases_with in each mode.
*/
bool
d_tests_registry_batch_aliases(
    struct dj_test_suite* _suite
)
{
    bool               result     = true;
    struct dj_test_row row        = { "alpha", 1 };
    struct dj_test_row other      = { "beta", 2 };
    const char*        dup[3]     = { "new1", "beta", "new2" };
    const char*        twice[3]   = { "n1", "n2", "n1" };
    const char*        missing[2] = { "m1", NULL };
    const char*        fine[2]    = { "f1", "f2" };

    d_test_suite_test(_suite,
                      "registry_batch_aliases");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);
    (void)d_registry_add(reg,
                         &row);
    (void)d_registry_add(reg,
                         &other);

    // the default, all or nothing
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "aliases_default_duplicate",
                  ( (d_container_code(d_registry_add_aliases(reg,
                                                             "alpha",
                                                             dup,
                                                             3)) ==
                     D_CONTAINER_STATUS_DUPLICATE) &&
                    (d_container_code(d_registry_contains(
                                          reg,
                                          "new1")) == D_CONTAINER_STATUS_NO) ),
                  "a failed alias batch added an alias");

    size_t added = 0;

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "aliases_twice_in_batch",
                  ( (d_container_code(
                         d_registry_add_aliases_with(
                             reg,
                             "alpha",
                             twice,
                             3,
                             D_CONTAINER_BATCH_ATOMIC,
                             &added)) == D_CONTAINER_STATUS_DUPLICATE)  &&
                    (added == 0)                                        &&
                    (d_container_code(d_registry_contains(
                                          reg,
                                          "n1")) == D_CONTAINER_STATUS_NO) ),
                  "an alias twice in the batch was not refused whole");

    result &= D_TEST_CHECK_MSG(_suite,
                               "aliases_null_alias",
                               ( (d_container_code(d_registry_add_aliases_with(
                                                       reg,
                                                       "alpha",
                                                       missing,
                                                       2,
                                                       D_CONTAINER_BATCH_ATOMIC,
                                                       NULL)) ==
                                  D_CONTAINER_STATUS_NULL_ARGUMENT) &&
                                 (d_container_code(d_registry_contains(reg,
                                                                       "m1")) ==
                                  D_CONTAINER_STATUS_NO) ),
                               "a NULL alias was not refused whole");

    result &= D_TEST_CHECK_MSG(_suite,
                               "aliases_key_missing",
                               d_container_code(
                                   d_registry_add_aliases_with(
                                       reg,
                                       "gamma",
                                       fine,
                                       2,
                                       D_CONTAINER_BATCH_ATOMIC,
                                       NULL)) == D_CONTAINER_STATUS_NO,
                               "aliases for a key not there did not answer NO");

    // one at a time keeps the alias before the failure
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "aliases_partial",
                  ( (d_container_code(
                         d_registry_add_aliases_with(
                             reg,
                             "alpha",
                             dup,
                             3,
                             D_CONTAINER_BATCH_PARTIAL,
                             &added)) == D_CONTAINER_STATUS_DUPLICATE)  &&
                    (added == 1)                                        &&
                    (d_container_yes(d_registry_contains(reg,
                                                         "new1"))) ),
                  "one at a time did not keep the alias before the failure");

    void* got = NULL;

    // a batch that succeeds: every alias finds its row
    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "aliases_atomic_success",
                  ( (d_container_code(d_registry_add_aliases_with(
                                          reg,
                                          "alpha",
                                          fine,
                                          2,
                                          D_CONTAINER_BATCH_ATOMIC,
                                          &added)) == D_CONTAINER_STATUS_OK)  &&
                    (added == 2)                                              &&
                    (d_container_yes(d_registry_get(reg,
                                                    "f2",
                                                    &got)))                   &&
                    (((struct dj_test_row*)got)->value == 1) ),
                  "an all-or-nothing alias batch did not add every alias");

    d_registry_free(reg);

    return result;
}

/*
d_tests_registry_batch_empty_keys
  Tests that the key list of an empty registry is empty: NULL, with a count
of 0, and OK.
*/
bool
d_tests_registry_batch_empty_keys(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    d_test_suite_test(_suite,
                      "registry_empty_keys");

    struct dj_registry* reg = NULL;

    (void)d_registry_new(sizeof(struct dj_test_row),
                         &reg);
    size_t count = 7;

    const char** keys = NULL;

    result &= D_TEST_CHECK_MSG(
                  _suite,
                  "empty_keys",
                  ( (d_container_code(d_registry_get_all_keys(
                                          reg,
                                          &count,
                                          &keys)) == D_CONTAINER_STATUS_OK)  &&
                    (keys == NULL)                                           &&
                    (count == 0) ),
                  "an empty registry's key list is not NULL with OK");

    d_registry_free(reg);

    return result;
}

/*
d_tests_registry_batch_all
  Runs the batch tests.
*/
bool
d_tests_registry_batch_all(
    struct dj_test_suite* _suite
)
{
    bool result = true;

    result &= d_tests_registry_batch_rows(_suite);
    result &= d_tests_registry_batch_aliases(_suite);
    result &= d_tests_registry_batch_empty_keys(_suite);

    return result;
}
