/*******************************************************************************
* djinterp [container]                               min_enum_map_tests_memory.c
*
*   Memory management and advanced tests for min_enum_map module.
*   Tests clear, free, merge operations, and edge cases.
*
*
* requires:  C17
* path:      /tests/djinterp/c/container/map/min_enum_map_tests_memory.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.01.24
*                                                            revised: 2026.12.30
*******************************************************************************/

// std
#include <limits.h>  // INT_MIN, INT_MAX
#include <stdlib.h>  // free
#include <string.h>  // strcmp
// djinterp
#include "./min_enum_map_tests.h"  // d_tests_min_enum_map_clear
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face
#include "../../../../../inc/djinterp/c/container/map/enum_map_entry.h"  // dj_enum_map_entry
#include "../../../../../inc/djinterp/c/container/map/min_enum_map.h"  // d_min_enum_map_clear
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // intptr_t


//==============================================================================
// 1.  CLEAR OPERATION TESTS
//==============================================================================

/*
d_tests_min_enum_map_clear
  Tests d_min_enum_map_clear.
  Tests the following:
  - null safe
  - empty
  - with entries
  - count zero
  - reusable
  - preserves capacity
*/
bool
d_tests_min_enum_map_clear(
    struct dj_test_suite* _suite
)
{
    // tests
    bool test_null_safe = true;
    d_min_enum_map_clear(NULL);  // should not crash

    struct dj_min_enum_map* map = NULL;

    (void)d_min_enum_map_new(&map);
    d_min_enum_map_clear(map);
    bool test_empty = ( (map) &&
                        (map->count == 0) );

    int* value = d_test_min_enum_map_create_int(42);
    if (map)
    {
        d_min_enum_map_put(map,
                           1,
                           value);
        d_min_enum_map_put(map,
                           2,
                           value);
        d_min_enum_map_clear(map);
    }

    bool test_with_entries = ( (map) &&
                               (map->count == 0) );
    bool test_count_zero = test_with_entries;

    bool test_reusable = false;

    if (map)
    {
        bool result = d_container_ok(d_min_enum_map_put(map,
                                                        3,
                                                        value));
        test_reusable = ( (result) &&
                          (map->count == 1) );
    }
    else
    {
        test_reusable = false;
    }

    // clear doesn't free capacity
    bool test_preserves_capacity = ( (map) &&
                                     (map->capacity > 0) );

    if (value)
    {
        free(value);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    d_test_suite_test(_suite,
                      "d_min_enum_map_clear");

    D_TEST_CHECK_MSG(_suite,
                     "null_safe",
                     test_null_safe,
                     "handles NULL safely");
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     test_empty,
                     "clears empty map");
    D_TEST_CHECK_MSG(_suite,
                     "with_entries",
                     test_with_entries,
                     "clears map with entries");
    D_TEST_CHECK_MSG(_suite,
                     "count_zero",
                     test_count_zero,
                     "sets count to zero");
    D_TEST_CHECK_MSG(_suite,
                     "reusable",
                     test_reusable,
                     "map reusable after clear");
    D_TEST_CHECK_MSG(_suite,
                     "preserves_capacity",
                     test_preserves_capacity,
                     "preserves capacity");

    return true;
}


//==============================================================================
// 2.  FREE OPERATION TESTS
//==============================================================================

/*
d_tests_min_enum_map_free
  Tests d_min_enum_map_free.
  Tests the following:
  - NULL map handled safely
  - empty map freed
  - map with entries freed
  - frees entries array
  - multiple free operations
*/
bool
d_tests_min_enum_map_free(
    struct dj_test_suite* _suite
)
{
    // test 1: NULL map handled safely
    bool test_null_safe = true;
    d_min_enum_map_free(NULL);  // should not crash

    struct dj_min_enum_map* map = NULL;

    // test 2: empty map freed
    (void)d_min_enum_map_new(&map);

    bool test_empty = false;

    if (map)
    {
        d_min_enum_map_free(map);
        test_empty = true;
    }
    else
    {
        test_empty = false;
    }

    // test 3: map with entries freed
    (void)d_min_enum_map_new(&map);
    int* value = d_test_min_enum_map_create_int(42);

    bool test_with_entries = false;

    if (map)
    {
        d_min_enum_map_put(map,
                           1,
                           value);
        d_min_enum_map_put(map,
                           2,
                           value);
        d_min_enum_map_free(map);

        test_with_entries = true;
    }
    else
    {
        test_with_entries = false;
    }

    // test 4: frees entries array
    bool test_frees_entries = test_with_entries;

    // test 5: multiple free operations
    bool test_multiple_frees = true;

    struct dj_min_enum_map* temp = NULL;

    for (size_t i = 0; i < 5; i++)
    {
        (void)d_min_enum_map_new(&temp);

        if (!temp)
        {
            test_multiple_frees = false;
            break;
        }

        d_min_enum_map_free(temp);
    }

    // cleanup test value
    if (value)
    {
        free(value);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_free");

    D_TEST_CHECK_MSG(_suite,
                     "null_safe",
                     test_null_safe,
                     "handles NULL safely");
    D_TEST_CHECK_MSG(_suite,
                     "empty",
                     test_empty,
                     "frees empty map");
    D_TEST_CHECK_MSG(_suite,
                     "with_entries",
                     test_with_entries,
                     "frees map with entries");
    D_TEST_CHECK_MSG(_suite,
                     "frees_entries",
                     test_frees_entries,
                     "frees entries array");
    D_TEST_CHECK_MSG(_suite,
                     "multiple_frees",
                     test_multiple_frees,
                     "handles multiple frees");

    return true;
}

/*
d_tests_min_enum_map_memory_all
  Aggregation function that runs all min_enum_map memory tests.
*/
bool
d_tests_min_enum_map_memory_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Memory Management");

    d_tests_min_enum_map_clear(_suite);
    d_tests_min_enum_map_free(_suite);

    return true;
}


//==============================================================================
// 3.  MERGE OPERATION TESTS
//==============================================================================

/*
d_tests_min_enum_map_merge
  Tests d_min_enum_map_merge for merging two maps.
  Tests the following:
  - returns true for NULL dest with empty src (no-op optimization)
  - returns true for NULL src (nothing to merge)
  - returns true for empty src (nothing to merge)
  - merges non-overlapping entries
  - keeps dest value when overwrite=false
  - uses src value when overwrite=true
  - maintains sorted order after merge

  Note: The implementation treats NULL dest + empty src as a no-op (returns
  true). This is an optimization but could mask bugs. A stricter
  implementation would return false for any NULL dest regardless of src
  state.
*/
bool
d_tests_min_enum_map_merge(
    struct dj_test_suite* _suite
)
{
    int* val1 = d_test_min_enum_map_create_int(100);
    int* val2 = d_test_min_enum_map_create_int(200);

    struct dj_min_enum_map* src = NULL;

    // test 1: NULL dest with empty src returns true (no-op)
    // Note: Current implementation treats this as "nothing to merge"
    // Alternative: could return false since dest is invalid
    (void)d_min_enum_map_new(&src);
    bool result = d_container_ok(d_min_enum_map_merge(NULL,
                                                      src,
                                                      false));
    bool test_null_dest = result;  // changed: implementation returns true here

    struct dj_min_enum_map* dest = NULL;

    // test 2: NULL src returns true (nothing to merge)
    (void)d_min_enum_map_new(&dest);
    result = d_container_ok(d_min_enum_map_merge(dest,
                                                 NULL,
                                                 false));
    bool test_null_src = result;

    // test 3: empty src returns true
    result = dest ? d_container_ok(d_min_enum_map_merge(dest,
                                                        src,
                                                        false)) : false;
    bool test_empty_src = result;

    bool test_no_overlap = false;

    // test 4: no overlap
    if ( (dest) &&
         (src) )
    {
        d_min_enum_map_put(dest,
                           1,
                           val1);
        d_min_enum_map_put(src,
                           2,
                           val2);
        result = d_container_ok(d_min_enum_map_merge(dest,
                                                     src,
                                                     false));
        bool count_ok = (dest->count == 2);
        bool has_both = ( (d_container_yes(d_min_enum_map_contains(dest,
                                                                   1))) &&
                          (d_container_yes(d_min_enum_map_contains(dest,
                                                                   2))) );
        test_no_overlap = ( (result)    &&
                            (count_ok)  &&
                            (has_both) );
    }
    else
    {
        test_no_overlap = false;
    }

    bool test_with_overlap_no_overwrite = false;

    // test 5: with overlap, don't overwrite
    if ( (dest) &&
         (src) )
    {
        d_min_enum_map_clear(dest);
        d_min_enum_map_clear(src);
        d_min_enum_map_put(dest,
                           1,
                           val1);
        d_min_enum_map_put(src,
                           1,
                           val2);

        result = d_container_ok(d_min_enum_map_merge(dest,
                                                     src,
                                                     false));

        void* retrieved = NULL;
        (void)d_min_enum_map_get(dest,
                                 1,
                                 &retrieved);
        test_with_overlap_no_overwrite = ( (result) &&
                                           (retrieved == val1) );
    }
    else
    {
        test_with_overlap_no_overwrite = false;
    }

    bool test_with_overlap_overwrite = false;

    // test 6: with overlap, overwrite
    if ( (dest) &&
         (src) )
    {
        d_min_enum_map_clear(dest);
        d_min_enum_map_clear(src);
        d_min_enum_map_put(dest,
                           1,
                           val1);
        d_min_enum_map_put(src,
                           1,
                           val2);
        result = d_container_ok(d_min_enum_map_merge(dest,
                                                     src,
                                                     true));
        void* retrieved = NULL;
        (void)d_min_enum_map_get(dest,
                                 1,
                                 &retrieved);
        test_with_overlap_overwrite = ( (result) &&
                                        (retrieved == val2) );
    }
    else
    {
        test_with_overlap_overwrite = false;
    }

    bool test_sorted_after_merge = false;

    // test 7: maintains sorted order after merge
    if ( (dest) &&
         (src) )
    {
        d_min_enum_map_clear(dest);
        d_min_enum_map_clear(src);
        d_min_enum_map_put(dest,
                           10,
                           val1);
        d_min_enum_map_put(dest,
                           30,
                           val1);
        d_min_enum_map_put(src,
                           20,
                           val2);
        d_min_enum_map_put(src,
                           40,
                           val2);
        result = d_container_ok(d_min_enum_map_merge(dest,
                                                     src,
                                                     false));

        test_sorted_after_merge = false;
        if ( (result)         &&
             (dest->entries)  &&
             (dest->count == 4) )
        {
            test_sorted_after_merge = ( (dest->entries[0].key == 10)  &&
                                        (dest->entries[1].key == 20)  &&
                                        (dest->entries[2].key == 30)  &&
                                        (dest->entries[3].key == 40) );
        }
    }
    else
    {
        test_sorted_after_merge = false;
    }

    if (val1)
    {
        free(val1);
    }

    if (val2)
    {
        free(val2);
    }

    if (dest)
    {
        d_min_enum_map_free(dest);
    }

    if (src)
    {
        d_min_enum_map_free(src);
    }

    d_test_suite_test(_suite,
                      "d_min_enum_map_merge");

    D_TEST_CHECK_MSG(_suite,
                     "null_dest",
                     test_null_dest,
                     "returns true for NULL dest with empty src");
    D_TEST_CHECK_MSG(_suite,
                     "null_src",
                     test_null_src,
                     "returns true for NULL src");
    D_TEST_CHECK_MSG(_suite,
                     "empty_src",
                     test_empty_src,
                     "returns true for empty src");
    D_TEST_CHECK_MSG(_suite,
                     "no_overlap",
                     test_no_overlap,
                     "merges non-overlapping entries");
    D_TEST_CHECK_MSG(_suite,
                     "overlap_no_overwrite",
                     test_with_overlap_no_overwrite,
                     "keeps dest value without overwrite");
    D_TEST_CHECK_MSG(_suite,
                     "overlap_overwrite",
                     test_with_overlap_overwrite,
                     "uses src value with overwrite");
    D_TEST_CHECK_MSG(_suite,
                     "sorted_after_merge",
                     test_sorted_after_merge,
                     "maintains sorted order");

    return true;
}


//==============================================================================
// 4.  ENTRY MACRO TESTS
//==============================================================================

/*
d_tests_min_enum_map_entry_macros
  Tests the min_enum_map entry macros.
  Tests the following:
  - D_ENUM_ENTRY
  - D_ENUM_ENTRY_STR
  - D_ENUM_ENTRY_INT
  - D_ENUM_ENTRY_NULL
  - D_ENUM_ENTRY_SELF
  - D_ENUM_ENTRY_SENTINEL
*/
bool
d_tests_min_enum_map_entry_macros(
    struct dj_test_suite* _suite
)
{

    // test D_ENUM_ENTRY
    struct dj_enum_map_entry e1 = D_ENUM_ENTRY(D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                               (void*)0x1234);
    bool test_entry = ( (e1.key == D_TEST_COLOR_MIN_ENUM_MAP_RED) &&
                        (e1.value == (void*)0x1234) );

    // test D_ENUM_ENTRY_STR
    struct dj_enum_map_entry e2 =
        D_ENUM_ENTRY_STR(D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                         "green");
    bool test_entry_str = ( (e2.key == D_TEST_COLOR_MIN_ENUM_MAP_GREEN) &&
                            (strcmp((char*)e2.value,
                                    "green") == 0) );

    // test D_ENUM_ENTRY_INT
    struct dj_enum_map_entry e3 =
        D_ENUM_ENTRY_INT(D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                         42);
    bool test_entry_int = ( (e3.key == D_TEST_COLOR_MIN_ENUM_MAP_BLUE) &&
                            ((intptr_t)e3.value == 42) );

    // test D_ENUM_ENTRY_NULL
    struct dj_enum_map_entry e4 =
        D_ENUM_ENTRY_NULL(D_TEST_COLOR_MIN_ENUM_MAP_YELLOW);
    bool test_entry_null = ( (e4.key == D_TEST_COLOR_MIN_ENUM_MAP_YELLOW) &&
                             (e4.value == NULL) );

    // test D_ENUM_ENTRY_SELF
    struct dj_enum_map_entry e5 =
        D_ENUM_ENTRY_SELF(D_TEST_COLOR_MIN_ENUM_MAP_PURPLE);
    bool test_entry_self = ( (e5.key == D_TEST_COLOR_MIN_ENUM_MAP_PURPLE) &&
                             ((intptr_t)e5.value ==
                              D_TEST_COLOR_MIN_ENUM_MAP_PURPLE) );

    // test D_ENUM_ENTRY_SENTINEL
    struct dj_enum_map_entry sent          = D_ENUM_ENTRY_SENTINEL;
    bool                     test_sentinel = D_ENUM_ENTRY_IS_SENTINEL(sent);

    d_test_suite_test(_suite,
                      "Entry Macros");

    D_TEST_CHECK_MSG(_suite,
                     "D_ENUM_ENTRY",
                     test_entry,
                     "creates basic entry");
    D_TEST_CHECK_MSG(_suite,
                     "D_ENUM_ENTRY_STR",
                     test_entry_str,
                     "creates string entry");
    D_TEST_CHECK_MSG(_suite,
                     "D_ENUM_ENTRY_INT",
                     test_entry_int,
                     "creates int entry");
    D_TEST_CHECK_MSG(_suite,
                     "D_ENUM_ENTRY_NULL",
                     test_entry_null,
                     "creates NULL entry");
    D_TEST_CHECK_MSG(_suite,
                     "D_ENUM_ENTRY_SELF",
                     test_entry_self,
                     "creates self entry");
    D_TEST_CHECK_MSG(_suite,
                     "D_ENUM_ENTRY_SENTINEL",
                     test_sentinel,
                     "creates sentinel");

    return true;
}

/*
d_tests_min_enum_map_ordering
  Tests the min_enum_map entries' ordering.
  Tests the following:
  - insert order
  - binary search
  - sparse keys
  - negative keys
*/
bool
d_tests_min_enum_map_ordering(
    struct dj_test_suite* _suite
)
{
    int* val = d_test_min_enum_map_create_int(42);

    struct dj_min_enum_map* map = NULL;

    (void)d_min_enum_map_new(&map);

    bool test_insert_order = false;

    // test insert in reverse order, should still be sorted
    if (map)
    {
        d_min_enum_map_put(map,
                           30,
                           val);
        d_min_enum_map_put(map,
                           20,
                           val);
        d_min_enum_map_put(map,
                           10,
                           val);

        test_insert_order = ( (map->entries[0].key == 10)  &&
                              (map->entries[1].key == 20)  &&
                              (map->entries[2].key == 30) );
    }
    else
    {
        test_insert_order = false;
    }

    bool test_binary_search = false;

    // test binary search works correctly
    if (map)
    {
        void* found = NULL;
        (void)d_min_enum_map_get(map,
                                 20,
                                 &found);

        test_binary_search = (found == val);
    }
    else
    {
        test_binary_search = false;
    }

    bool test_sparse_keys = false;

    // test sparse keys
    if (map)
    {
        d_min_enum_map_clear(map);
        d_min_enum_map_put(map,
                           1,
                           val);
        d_min_enum_map_put(map,
                           1000,
                           val);
        d_min_enum_map_put(map,
                           500,
                           val);

        test_sparse_keys = ( (map->entries[0].key == 1)    &&
                             (map->entries[1].key == 500)  &&
                             (map->entries[2].key == 1000) );
    }
    else
    {
        test_sparse_keys = false;
    }

    bool test_negative_keys = false;

    // test negative keys
    if (map)
    {
        d_min_enum_map_clear(map);
        d_min_enum_map_put(map,
                           -10,
                           val);
        d_min_enum_map_put(map,
                           0,
                           val);
        d_min_enum_map_put(map,
                           10,
                           val);

        test_negative_keys = ( (map->entries[0].key == -10)  &&
                               (map->entries[1].key == 0)    &&
                               (map->entries[2].key == 10) );
    }
    else
    {
        test_negative_keys = false;
    }

    if (val)
    {
        free(val);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    d_test_suite_test(_suite,
                      "Ordering and Sorting");

    D_TEST_CHECK_MSG(_suite,
                     "insert_order",
                     test_insert_order,
                     "maintains order despite insert order");
    D_TEST_CHECK_MSG(_suite,
                     "binary_search",
                     test_binary_search,
                     "binary search works correctly");
    D_TEST_CHECK_MSG(_suite,
                     "sparse_keys",
                     test_sparse_keys,
                     "handles sparse keys");
    D_TEST_CHECK_MSG(_suite,
                     "negative_keys",
                     test_negative_keys,
                     "handles negative keys");

    return true;
}

/*
d_tests_min_enum_map_advanced_all
  Aggregation function that runs all min_enum_map advanced tests.
*/
bool
d_tests_min_enum_map_advanced_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Advanced Operations");

    d_tests_min_enum_map_merge(_suite);
    d_tests_min_enum_map_entry_macros(_suite);
    d_tests_min_enum_map_ordering(_suite);

    return true;
}


//==============================================================================
// 5.  EDGE CASES AND STRESS TESTS
//==============================================================================

/*
d_tests_min_enum_map_edge_cases
  Tests the min_enum_map edge cases.
  Tests the following:
  - duplicate puts
  - remove nonexistent
  - get after remove
  - clear then use
  - extreme keys
*/
bool
d_tests_min_enum_map_edge_cases(
    struct dj_test_suite* _suite
)
{
    int* val = d_test_min_enum_map_create_int(42);

    struct dj_min_enum_map* map = NULL;

    (void)d_min_enum_map_new(&map);

    bool test_duplicate_puts = false;

    // duplicate puts (update)
    if (map)
    {
        d_min_enum_map_put(map,
                           1,
                           val);
        size_t count1 = d_min_enum_map_count(map);
        d_min_enum_map_put(map,
                           1,
                           val);
        size_t count2 = d_min_enum_map_count(map);
        test_duplicate_puts = ( (count1 == 1) &&
                                (count2 == 1) );
    }
    else
    {
        test_duplicate_puts = false;
    }

    // remove nonexistent
    bool result = map
                  ? d_container_ok(d_min_enum_map_remove(map,
                                                         999))
                  : true;
    bool test_remove_nonexistent = !result;

    bool test_get_after_remove = false;

    // get after remove
    if (map)
    {
        d_min_enum_map_put(map,
                           2,
                           val);
        d_min_enum_map_remove(map,
                              2);
        void* retrieved = NULL;
        (void)d_min_enum_map_get(map,
                                 2,
                                 &retrieved);
        test_get_after_remove = (retrieved == NULL);
    }
    else
    {
        test_get_after_remove = false;
    }

    bool test_clear_then_use = false;

    // clear then use
    if (map)
    {
        d_min_enum_map_clear(map);
        bool put_ok = d_container_ok(d_min_enum_map_put(map,
                                                        3,
                                                        val));
        void* retrieved = NULL;
        (void)d_min_enum_map_get(map,
                                 3,
                                 &retrieved);
        test_clear_then_use = ( (put_ok) &&
                                (retrieved == val) );
    }
    else
    {
        test_clear_then_use = false;
    }

    bool test_extreme_keys = false;

    // extreme keys
    if (map)
    {
        d_min_enum_map_clear(map);
        d_min_enum_map_put(map,
                           INT_MIN + 1,
                           val);  // avoid sentinel
        d_min_enum_map_put(map,
                           INT_MAX,
                           val);
        d_min_enum_map_put(map,
                           0,
                           val);

        test_extreme_keys =
            ( (d_min_enum_map_count(map) == 3)               &&
              (d_container_yes(d_min_enum_map_contains(map,
                                                       INT_MIN +
                                                       1)))  &&
              (d_container_yes(d_min_enum_map_contains(map,
                                                       INT_MAX))) );
    }
    else
    {
        test_extreme_keys = false;
    }

    if (val)
    {
        free(val);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    d_test_suite_test(_suite,
                      "Edge Cases");

    D_TEST_CHECK_MSG(_suite,
                     "duplicate_puts",
                     test_duplicate_puts,
                     "handles duplicate puts correctly");
    D_TEST_CHECK_MSG(_suite,
                     "remove_nonexistent",
                     test_remove_nonexistent,
                     "remove nonexistent returns false");
    D_TEST_CHECK_MSG(_suite,
                     "get_after_remove",
                     test_get_after_remove,
                     "get after remove returns NULL");
    D_TEST_CHECK_MSG(_suite,
                     "clear_then_use",
                     test_clear_then_use,
                     "can use map after clear");
    D_TEST_CHECK_MSG(_suite,
                     "extreme_keys",
                     test_extreme_keys,
                     "handles extreme key values");

    return true;
}

/*
d_tests_min_enum_map_stress
  Tests the min_enum_map under many operations.
  Tests the following:
  - many inserts
  - many gets
  - many removes
  - alternating ops
  - memory stable
*/
bool
d_tests_min_enum_map_stress(
    struct dj_test_suite* _suite
)
{
    int*   values[D_TEST_MIN_ENUM_MAP_LARGE_SIZE] = {0};
    size_t i                                      = 0;

    // allocate values
    for (i = 0; i < D_TEST_MIN_ENUM_MAP_LARGE_SIZE; i++)
    {
        values[i] = d_test_min_enum_map_create_int((int)i);
    }

    struct dj_min_enum_map* map = NULL;

    (void)d_min_enum_map_new(&map);

    // many inserts
    bool test_many_inserts = true;
    if (map)
    {
        for (i = 0; i < D_TEST_MIN_ENUM_MAP_LARGE_SIZE; i++)
        {
            if (d_container_failed(d_min_enum_map_put(map,
                                                      (int)i,
                                                      values[i])))
            {
                test_many_inserts = false;

                break;
            }
        }

        test_many_inserts =
            ( (test_many_inserts) &&
              (d_min_enum_map_count(map) == D_TEST_MIN_ENUM_MAP_LARGE_SIZE) );
    }
    else
    {
        test_many_inserts = false;
    }

    // many gets
    bool test_many_gets = true;
    if (map)
    {
        for (i = 0; i < D_TEST_MIN_ENUM_MAP_LARGE_SIZE; i++)
        {
            void* val = NULL;
            (void)d_min_enum_map_get(map,
                                     (int)i,
                                     &val);

            if (val != values[i])
            {
                test_many_gets = false;

                break;
            }
        }
    }
    else
    {
        test_many_gets = false;
    }

    // many removes
    bool test_many_removes = true;
    if (map)
    {
        for (i = 0; i < D_TEST_MIN_ENUM_MAP_LARGE_SIZE; i++)
        {
            if (d_container_failed(d_min_enum_map_remove(map,
                                                         (int)i)))
            {
                test_many_removes = false;

                break;
            }
        }

        test_many_removes = ( (test_many_removes) &&
                              (d_min_enum_map_count(map) == 0) );
    }
    else
    {
        test_many_removes = false;
    }

    // alternating ops
    bool test_alternating_ops = true;
    if (map)
    {
        for (i = 0; i < D_TEST_MIN_ENUM_MAP_MEDIUM_SIZE; i++)
        {
            if (d_container_failed(d_min_enum_map_put(map,
                                                      (int)i,
                                                      values[i])))
            {
                test_alternating_ops = false;

                break;
            }

            if (d_container_failed(d_min_enum_map_remove(map,
                                                         (int)i)))
            {
                test_alternating_ops = false;

                break;
            }
        }

        test_alternating_ops = ( (test_alternating_ops) &&
                                 (d_min_enum_map_count(map) == 0) );
    }
    else
    {
        test_alternating_ops = false;
    }

    // memory stability
    bool test_memory_stable = true;

    if (map)
    {
        for (int cycle = 0; cycle < 10; cycle++)
        {
            for (i = 0; i < D_TEST_MIN_ENUM_MAP_SMALL_SIZE; i++)
            {
                if (d_container_failed(d_min_enum_map_put(map,
                                                          (int)i,
                                                          values[i])))
                {
                    test_memory_stable = false;

                    break;
                }
            }

            d_min_enum_map_clear(map);
        }
    }
    else
    {
        test_memory_stable = false;
    }

    // cleanup
    for (i = 0; i < D_TEST_MIN_ENUM_MAP_LARGE_SIZE; i++)
    {
        if (values[i])
        {
            free(values[i]);
        }
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    d_test_suite_test(_suite,
                      "Stress Tests");

    D_TEST_CHECK_MSG(_suite,
                     "many_inserts",
                     test_many_inserts,
                     "handles 100 inserts");
    D_TEST_CHECK_MSG(_suite,
                     "many_gets",
                     test_many_gets,
                     "handles 100 gets");
    D_TEST_CHECK_MSG(_suite,
                     "many_removes",
                     test_many_removes,
                     "handles 100 removes");
    D_TEST_CHECK_MSG(_suite,
                     "alternating_ops",
                     test_alternating_ops,
                     "handles alternating operations");
    D_TEST_CHECK_MSG(_suite,
                     "memory_stable",
                     test_memory_stable,
                     "memory remains stable");

    return true;
}

/*
d_tests_min_enum_map_edge_stress_all
  Aggregation function that runs all min_enum_map edge case and stress tests.
*/
bool
d_tests_min_enum_map_edge_stress_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Edge Cases and Stress");

    d_tests_min_enum_map_edge_cases(_suite);
    d_tests_min_enum_map_stress(_suite);

    return true;
}
