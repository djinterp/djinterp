/*******************************************************************************
* djinterp [container]                                 min_enum_map_tests_core.c
*
*   Core operation tests for min_enum_map module.
*   Tests creation, insertion, retrieval, and removal operations.
*
*
* path:      /tests/djinterp/c/container/map/min_enum_map_tests_core.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.01.24
*                                                            revised: 2026.12.06
*******************************************************************************/

// djinterp
#include "./min_enum_map_tests.h"  // d_test_min_enum_map_create_int
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // DTest's C face


//==============================================================================
// 1.  HELPER FUNCTIONS
//==============================================================================

/*
d_test_min_enum_map_create_int
  Helper function to create a heap-allocated integer for testing.

Parameter(s):
  _value: integer value to allocate
Return:
  Pointer to newly allocated integer, or NULL on failure.
*/
int*
d_test_min_enum_map_create_int(
    int _value
)
{
    int* ptr = malloc(sizeof(int));

    if (ptr)
    {
        *ptr = _value;
    }

    return ptr;
}

/*
d_test_min_enum_map_create_string
  Helper function to create a heap-allocated string copy for testing.

Parameter(s):
  _str: string to duplicate
Return:
  Pointer to newly allocated string, or NULL on failure.
*/
char*
d_test_min_enum_map_create_string(
    const char* _str
)
{

    if (!_str)
    {
        return NULL;
    }

    size_t len = d_strnlen(_str,
                           SIZE_MAX);
    char* copy = malloc(len + 1);

    if (copy)
    {
        d_strcpy_s(copy,
                   len + 1,
                   _str);
    }

    return copy;
}


//==============================================================================
// 2.  MAP CREATION TESTS
//==============================================================================

/*
d_tests_min_enum_map_new
  Tests d_min_enum_map_new for map creation.
  Tests the following:
  - allocates map successfully
  - initializes entries to NULL
  - initializes count to 0
  - initializes capacity to 0
  - map is ready for use
  - multiple maps can be created
*/
bool
d_tests_min_enum_map_new(
    struct dj_test_suite* _suite
)
{
    struct dj_min_enum_map* map1 = NULL;

    // test 1: allocation succeeds
    (void)d_min_enum_map_new(&map1);
    bool test_allocation = (map1 != NULL);

    // test 2: entries initialized to NULL
    bool test_entries_null = ( (map1 != NULL) &&
                               (map1->entries == NULL) );

    // test 3: count initialized to 0
    bool test_count_zero = ( (map1 != NULL) &&
                             (map1->count == 0) );

    // test 4: capacity initialized to 0
    bool test_capacity_zero = ( (map1 != NULL) &&
                                (map1->capacity == 0) );

    // test 5: ready for use (can insert immediately)
    bool test_ready_for_use = false;

    if (map1)
    {
        int* value = d_test_min_enum_map_create_int(42);
        bool result = d_container_ok(d_min_enum_map_put(
                                         map1,
                                         D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                         value));
        test_ready_for_use = result;

        if (value)
        {
            free(value);
        }
    }

    struct dj_min_enum_map* map2 = NULL;

    // test 6: multiple maps can be created
    (void)d_min_enum_map_new(&map2);
    bool test_multiple_maps = ( (map2 != NULL) &&
                                (map2 != map1) );

    // cleanup
    if (map1)
    {
        d_min_enum_map_free(map1);
    }

    if (map2)
    {
        d_min_enum_map_free(map2);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_new");

    D_TEST_CHECK_MSG(_suite,
                     "allocation",
                     test_allocation,
                     "allocates map successfully");
    D_TEST_CHECK_MSG(_suite,
                     "entries_null",
                     test_entries_null,
                     "initializes entries to NULL");
    D_TEST_CHECK_MSG(_suite,
                     "count_zero",
                     test_count_zero,
                     "initializes count to 0");
    D_TEST_CHECK_MSG(_suite,
                     "capacity_zero",
                     test_capacity_zero,
                     "initializes capacity to 0");
    D_TEST_CHECK_MSG(_suite,
                     "ready_for_use",
                     test_ready_for_use,
                     "map is ready for use");
    D_TEST_CHECK_MSG(_suite,
                     "multiple_maps",
                     test_multiple_maps,
                     "multiple maps can be created");

    return true;
}


//==============================================================================
// 3.  INSERTION TESTS
//==============================================================================

/*
d_tests_min_enum_map_put
  Tests d_min_enum_map_put for inserting entries.
  Tests the following:
  - returns false for NULL map
  - inserts single entry
  - updates count correctly
  - retrieves inserted value
  - updates existing key
  - handles multiple insertions
  - maintains sorted order
  - grows capacity when needed
*/
bool
d_tests_min_enum_map_put(
    struct dj_test_suite* _suite
)
{
    size_t i = 0;

    // allocate test values
    int* value1 = d_test_min_enum_map_create_int(10);
    int* value2 = d_test_min_enum_map_create_int(20);
    int* value3 = d_test_min_enum_map_create_int(30);

    // test 1: NULL map returns false
    bool result = d_container_ok(d_min_enum_map_put(
                                     NULL,
                                     D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                     value1));
    bool test_null_map = !(result);

    struct dj_min_enum_map* map = NULL;

    // test 2: single insert succeeds
    (void)d_min_enum_map_new(&map);

    if (map)
    {
        result = d_container_ok(d_min_enum_map_put(
                                    map,
                                    D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                    value1));
    }
    else
    {
        result = false;
    }

    bool test_single_insert = result;

    // test 3: count updated correctly
    bool test_count_update = ( (map) &&
                               (map->count == 1) );

    void* retrieved = NULL;

    // test 4: can retrieve inserted value
    if (map)
    {
        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                 &retrieved);
    }
    else
    {
        retrieved = NULL;
    }

    bool test_retrieval = (retrieved == value1);

    int* old_value = NULL;

    // test 5: update existing key (replacing value1 with value2)
    if (map)
    {
        // get old value before replacing
        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                 (void**)&old_value);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value2);
        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                 &retrieved);
    }
    else
    {
        old_value = NULL;
        retrieved = NULL;
    }

    bool test_update_existing = ( (retrieved == value2) &&
                                  ( (map) &&
                                    (map->count == 1) ) );

    // free the old value that was replaced
    if (old_value)
    {
        free(old_value);
    }

    // test 6: multiple inserts (reusing value2, and adding value3)
    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                           value2);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                           value3);
    }

    bool test_multiple_inserts = ( (map) &&
                                   (map->count == 3) );

    // test 7: maintains sorted order (keys should be ascending)
    bool test_sorted_order = false;

    if ( (map)           &&
         (map->entries)  &&
         (map->count >= 3) )
    {
        test_sorted_order = ( (map->entries[0].key < map->entries[1].key) &&
                              (map->entries[1].key < map->entries[2].key) );
    }

    size_t initial_capacity = 0;

    // test 8: capacity grows when needed
    if (map)
    {
        initial_capacity = map->capacity;
    }
    else
    {
        initial_capacity = 0;
    }

    for (i = 10; ( (i < 30) &&
                   (map) ); i++)
    {
        int* val = d_test_min_enum_map_create_int((int)i);
        d_min_enum_map_put(map,
                           (int)i,
                           val);
    }

    bool test_capacity_growth = ( (map) &&
                                  (map->capacity > initial_capacity) );

    // cleanup: free all unique values in map, then free map
    // NOTE: value2 is stored at BOTH RED and GREEN (same pointer!)
    // We need to track freed pointers to avoid double-free
    if (map)
    {
        void* freed_ptrs[50] = {0}; // enough for our test

        size_t freed_count = 0;

        for (i = 0; i < map->count; i++)
        {
            void* current = map->entries[i].value;

            if (!current)
            {
                continue;
            }

            // check if we've already freed this pointer
            bool already_freed = false;

            for (size_t j = 0; j < freed_count; j++)
            {
                if (freed_ptrs[j] == current)
                {
                    already_freed = true;
                    break;
                }
            }

            // only free if not already freed
            if (!already_freed)
            {
                free(current);
                freed_ptrs[freed_count++] = current;
            }
        }

        d_min_enum_map_free(map);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_put");

    D_TEST_CHECK_MSG(_suite,
                     "null_map",
                     test_null_map,
                     "returns false for NULL map");
    D_TEST_CHECK_MSG(_suite,
                     "single_insert",
                     test_single_insert,
                     "inserts single entry");
    D_TEST_CHECK_MSG(_suite,
                     "count_update",
                     test_count_update,
                     "updates count correctly");
    D_TEST_CHECK_MSG(_suite,
                     "retrieval",
                     test_retrieval,
                     "retrieves inserted value");
    D_TEST_CHECK_MSG(_suite,
                     "update_existing",
                     test_update_existing,
                     "updates existing key");
    D_TEST_CHECK_MSG(_suite,
                     "multiple_inserts",
                     test_multiple_inserts,
                     "handles multiple insertions");
    D_TEST_CHECK_MSG(_suite,
                     "sorted_order",
                     test_sorted_order,
                     "maintains sorted order");
    D_TEST_CHECK_MSG(_suite,
                     "capacity_growth",
                     test_capacity_growth,
                     "grows capacity when needed");

    return true;
}


//==============================================================================
// 4.  RETRIEVAL TESTS
//==============================================================================

/*
d_tests_min_enum_map_get
  Tests d_min_enum_map_get for retrieving values.
  Tests the following:
  - returns NULL for NULL map
  - returns NULL for empty map
  - retrieves existing value
  - returns NULL for missing key
  - retrieves correct value among many
  - handles NULL values correctly
*/
bool
d_tests_min_enum_map_get(
    struct dj_test_suite* _suite
)
{
    void* result = NULL;

    // test 1: NULL map returns NULL
    (void)d_min_enum_map_get(NULL,
                             D_TEST_COLOR_MIN_ENUM_MAP_RED,
                             &result);
    bool test_null_map = (result == NULL);

    struct dj_min_enum_map* map = NULL;

    // test 2: empty map returns NULL
    (void)d_min_enum_map_new(&map);
    result = NULL;

    if (map)
    {
        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                 &result);
    }

    bool test_empty_map = (result == NULL);

    // test 3: retrieves existing value
    int* value1 = d_test_min_enum_map_create_int(42);

    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value1);
        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                 &result);
    }
    else
    {
        result = NULL;
    }

    bool test_existing_value = (result == value1);

    // test 4: returns NULL for missing key
    result = NULL;

    if (map)
    {
        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                                 &result);
    }

    bool test_missing_key = (result == NULL);

    // test 5: retrieves correct value among many
    int* value2 = d_test_min_enum_map_create_int(99);

    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                           value2);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                           value1);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_YELLOW,
                           value2);

        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                                 &result);
    }
    else
    {
        result = NULL;
    }

    bool test_correct_among_many = (result == value2);

    // test 6: handles NULL value correctly
    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_PURPLE,
                           NULL);

        (void)d_min_enum_map_get(map,
                                 D_TEST_COLOR_MIN_ENUM_MAP_PURPLE,
                                 &result);
    }
    else
    {
        result = (void*)1;  // non-NULL for failure
    }

    // note: getting NULL could mean "not found" or "value is NULL"
    // We need to use contains to distinguish
    bool contains = map
                        ? d_container_yes(d_min_enum_map_contains(
                                              map,
                                              D_TEST_COLOR_MIN_ENUM_MAP_PURPLE))
                        : false;
    bool test_null_value = ( (result == NULL) &&
                             (contains) );

    // cleanup
    if (value1)
    {
        free(value1);
    }

    if (value2)
    {
        free(value2);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_get");

    D_TEST_CHECK_MSG(_suite,
                     "null_map",
                     test_null_map,
                     "returns NULL for NULL map");
    D_TEST_CHECK_MSG(_suite,
                     "empty_map",
                     test_empty_map,
                     "returns NULL for empty map");
    D_TEST_CHECK_MSG(_suite,
                     "existing_value",
                     test_existing_value,
                     "retrieves existing value");
    D_TEST_CHECK_MSG(_suite,
                     "missing_key",
                     test_missing_key,
                     "returns NULL for missing key");
    D_TEST_CHECK_MSG(_suite,
                     "correct_among_many",
                     test_correct_among_many,
                     "retrieves correct value among many");
    D_TEST_CHECK_MSG(_suite,
                     "null_value",
                     test_null_value,
                     "handles NULL values correctly");

    return true;
}

/*
d_tests_min_enum_map_contains
  Tests d_min_enum_map_contains for checking key existence.
  Tests the following:
  - returns false for NULL map
  - returns false for empty map
  - returns true for existing key
  - returns false for missing key
  - distinguishes NULL value from missing key
  - works after removals
*/
bool
d_tests_min_enum_map_contains(
    struct dj_test_suite* _suite
)
{
    // test 1: NULL map returns false
    bool result = d_container_yes(d_min_enum_map_contains(
                                      NULL,
                                      D_TEST_COLOR_MIN_ENUM_MAP_RED));
    bool test_null_map = !(result);

    struct dj_min_enum_map* map = NULL;

    // test 2: empty map returns false
    (void)d_min_enum_map_new(&map);
    result = map
                 ? d_container_yes(d_min_enum_map_contains(
                                       map,
                                       D_TEST_COLOR_MIN_ENUM_MAP_RED))
                 : false;
    bool test_empty_map = !(result);

    // test 3: returns true for existing key
    int* value1 = d_test_min_enum_map_create_int(42);

    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value1);
        result = d_container_yes(d_min_enum_map_contains(
                                     map,
                                     D_TEST_COLOR_MIN_ENUM_MAP_RED));
    }
    else
    {
        result = false;
    }

    bool test_existing_key = result;

    // test 4: returns false for missing key
    result = map
                 ? d_container_yes(d_min_enum_map_contains(
                                       map,
                                       D_TEST_COLOR_MIN_ENUM_MAP_BLUE))
                 : true;
    bool test_missing_key = !result;

    // test 5: distinguishes NULL value from missing key
    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                           NULL);
    }

    bool contains_null = map
                             ? d_container_yes(
                                   d_min_enum_map_contains(
                                       map,
                                       D_TEST_COLOR_MIN_ENUM_MAP_GREEN))
                             : false;
    bool contains_missing = map
                                ? d_container_yes(
                                      d_min_enum_map_contains(
                                          map,
                                          D_TEST_COLOR_MIN_ENUM_MAP_PURPLE))
                                : true;
    bool test_null_value_distinction = ( (contains_null) &&
                                         (!contains_missing) );

    // test 6: works after removals
    if (map)
    {
        d_min_enum_map_remove(map,
                              D_TEST_COLOR_MIN_ENUM_MAP_RED);

        result = d_container_yes(d_min_enum_map_contains(
                                     map,
                                     D_TEST_COLOR_MIN_ENUM_MAP_RED));
    }
    else
    {
        result = true;
    }

    bool test_after_removal = !result;

    // cleanup
    if (value1)
    {
        free(value1);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_contains");

    D_TEST_CHECK_MSG(_suite,
                     "null_map",
                     test_null_map,
                     "returns false for NULL map");
    D_TEST_CHECK_MSG(_suite,
                     "empty_map",
                     test_empty_map,
                     "returns false for empty map");
    D_TEST_CHECK_MSG(_suite,
                     "existing_key",
                     test_existing_key,
                     "returns true for existing key");
    D_TEST_CHECK_MSG(_suite,
                     "missing_key",
                     test_missing_key,
                     "returns false for missing key");
    D_TEST_CHECK_MSG(_suite,
                     "null_value_distinction",
                     test_null_value_distinction,
                     "distinguishes NULL value from missing");
    D_TEST_CHECK_MSG(_suite,
                     "after_removal",
                     test_after_removal,
                     "works after removals");

    return true;
}

/*
d_tests_min_enum_map_count
  Tests d_min_enum_map_count for getting entry count.
  Tests the following:
  - returns 0 for NULL map
  - returns 0 for empty map
  - returns correct count after inserts
  - updates after removals
  - updates after clear
  - handles updates (no count change)
*/
bool
d_tests_min_enum_map_count(
    struct dj_test_suite* _suite
)
{
    // test 1: NULL map returns 0
    size_t count         = d_min_enum_map_count(NULL);
    bool   test_null_map = (count == 0);

    struct dj_min_enum_map* map = NULL;

    // test 2: empty map returns 0
    (void)d_min_enum_map_new(&map);
    count          = d_min_enum_map_count(map);
    bool test_empty_map = (count == 0);

    // test 3: correct count after inserts
    int* value1 = d_test_min_enum_map_create_int(42);

    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value1);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                           value1);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                           value1);
        count = d_min_enum_map_count(map);
    }
    else
    {
        count = 999;
    }

    bool test_after_inserts = (count == 3);

    // test 4: updates after removals
    if (map)
    {
        d_min_enum_map_remove(map,
                              D_TEST_COLOR_MIN_ENUM_MAP_GREEN);
        count = d_min_enum_map_count(map);
    }
    else
    {
        count = 999;
    }

    bool test_after_removals = (count == 2);

    // test 5: updates after clear
    if (map)
    {
        d_min_enum_map_clear(map);
        count = d_min_enum_map_count(map);
    }
    else
    {
        count = 999;
    }

    bool test_after_clear = (count == 0);

    bool test_after_update = false;

    // test 6: no change on update
    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value1);
        size_t count1 = d_min_enum_map_count(map);
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value1);  // update
        size_t count2 = d_min_enum_map_count(map);
        test_after_update = ( (count1 == 1) &&
                              (count2 == 1) );
    }
    else
    {
        test_after_update = false;
    }

    // cleanup
    if (value1)
    {
        free(value1);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_count");

    D_TEST_CHECK_MSG(_suite,
                     "null_map",
                     test_null_map,
                     "returns 0 for NULL map");
    D_TEST_CHECK_MSG(_suite,
                     "empty_map",
                     test_empty_map,
                     "returns 0 for empty map");
    D_TEST_CHECK_MSG(_suite,
                     "after_inserts",
                     test_after_inserts,
                     "returns correct count after inserts");
    D_TEST_CHECK_MSG(_suite,
                     "after_removals",
                     test_after_removals,
                     "updates after removals");
    D_TEST_CHECK_MSG(_suite,
                     "after_clear",
                     test_after_clear,
                     "updates after clear");
    D_TEST_CHECK_MSG(_suite,
                     "after_update",
                     test_after_update,
                     "no change on update");

    return true;
}


//==============================================================================
// 5.  REMOVAL TESTS
//==============================================================================

/*
d_tests_min_enum_map_remove
  Tests d_min_enum_map_remove for removing entries.
  Tests the following:
  - returns false for NULL map
  - returns false for empty map
  - removes existing entry
  - returns false for missing key
  - maintains sorted order after removal
  - handles removal from middle
  - handles removal from end
  - handles removal from beginning
*/
bool
d_tests_min_enum_map_remove(
    struct dj_test_suite* _suite
)
{
    // test 1: NULL map returns false
    bool result = d_container_ok(d_min_enum_map_remove(
                                     NULL,
                                     D_TEST_COLOR_MIN_ENUM_MAP_RED));
    bool test_null_map = !(result);

    struct dj_min_enum_map* map = NULL;

    // test 2: empty map returns false
    (void)d_min_enum_map_new(&map);
    result = map
                 ? d_container_ok(d_min_enum_map_remove(
                                      map,
                                      D_TEST_COLOR_MIN_ENUM_MAP_RED))
                 : false;
    bool test_empty_map = !result;

    // test 3: removes existing entry
    int* value1 = d_test_min_enum_map_create_int(42);

    bool test_existing_entry = false;

    if (map)
    {
        d_min_enum_map_put(map,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value1);
        result = d_container_ok(d_min_enum_map_remove(
                                    map,
                                    D_TEST_COLOR_MIN_ENUM_MAP_RED));
        bool still_contains = d_container_yes(
                                  d_min_enum_map_contains(
                                      map,
                                      D_TEST_COLOR_MIN_ENUM_MAP_RED));
        test_existing_entry = ( (result) &&
                                (!still_contains) );
    }
    else
    {
        test_existing_entry = false;
    }

    // test 4: returns false for missing key
    result = map
                 ? d_container_ok(d_min_enum_map_remove(
                                      map,
                                      D_TEST_COLOR_MIN_ENUM_MAP_BLUE))
                 : true;
    bool test_missing_key = !result;

    // test 5: maintains sorted order after removal
    if (map)
    {
        d_min_enum_map_put(map,
                           10,
                           value1);
        d_min_enum_map_put(map,
                           20,
                           value1);
        d_min_enum_map_put(map,
                           30,
                           value1);
        d_min_enum_map_put(map,
                           40,
                           value1);
        d_min_enum_map_remove(map,
                              20);
    }

    bool test_sorted_after_removal = false;

    if ( (map)           &&
         (map->entries)  &&
         (map->count >= 3) )
    {
        test_sorted_after_removal = (map->entries[0].key == 10)  &&
                                    (map->entries[1].key == 30)  &&
                                    (map->entries[2].key == 40);
    }

    // test 6: remove from middle
    bool test_remove_middle = test_sorted_after_removal;  // already tested

    // test 7: remove from end
    if (map)
    {
        result = d_container_ok(d_min_enum_map_remove(map,
                                                      40));
    }
    else
    {
        result = false;
    }

    bool count_ok   = ( (map) &&
                        (map->count == 2) );
    bool last_ok    = ( (map)           &&
                        (map->entries)  &&
                        (map->entries[map->count - 1].key == 30) );
    bool test_remove_end = ( (result)    &&
                             (count_ok)  &&
                             (last_ok) );

    // test 8: remove from beginning
    if (map)
    {
        result = d_container_ok(d_min_enum_map_remove(map,
                                                      10));
    }
    else
    {
        result = false;
    }

    count_ok = ( (map) &&
                 (map->count == 1) );
    bool first_ok = ( (map)           &&
                      (map->entries)  &&
                      (map->entries[0].key == 30) );
    bool test_remove_beginning = ( (result)    &&
                                   (count_ok)  &&
                                   (first_ok) );

    // cleanup
    if (value1)
    {
        free(value1);
    }

    if (map)
    {
        d_min_enum_map_free(map);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_remove");

    D_TEST_CHECK_MSG(_suite,
                     "null_map",
                     test_null_map,
                     "returns false for NULL map");
    D_TEST_CHECK_MSG(_suite,
                     "empty_map",
                     test_empty_map,
                     "returns false for empty map");
    D_TEST_CHECK_MSG(_suite,
                     "existing_entry",
                     test_existing_entry,
                     "removes existing entry");
    D_TEST_CHECK_MSG(_suite,
                     "missing_key",
                     test_missing_key,
                     "returns false for missing key");
    D_TEST_CHECK_MSG(_suite,
                     "sorted_after_removal",
                     test_sorted_after_removal,
                     "maintains sorted order");
    D_TEST_CHECK_MSG(_suite,
                     "remove_middle",
                     test_remove_middle,
                     "removes from middle");
    D_TEST_CHECK_MSG(_suite,
                     "remove_end",
                     test_remove_end,
                     "removes from end");
    D_TEST_CHECK_MSG(_suite,
                     "remove_beginning",
                     test_remove_beginning,
                     "removes from beginning");

    return true;
}


//==============================================================================
// 6.  MAP COPY TESTS
//==============================================================================

/*
d_tests_min_enum_map_new_copy
  Tests d_min_enum_map_new_copy for creating a copy of an existing map.
  Tests the following:
  - returns NULL for NULL source
  - copies empty map successfully
  - copy has correct count
  - copy's capacity is its count (it holds exactly its entries)
  - copy retrieves same values
  - copy maintains sorted order
  - copy is independent (modifying copy doesn't affect original)
  - original is independent (modifying original doesn't affect copy)
*/
bool
d_tests_min_enum_map_new_copy(
    struct dj_test_suite* _suite
)
{
    // allocate test values
    int* value1 = d_test_min_enum_map_create_int(10);
    int* value2 = d_test_min_enum_map_create_int(20);
    int* value3 = d_test_min_enum_map_create_int(30);
    int* value4 = d_test_min_enum_map_create_int(40);

    struct dj_min_enum_map* copy = NULL;

    // test 1: NULL source returns NULL
    (void)d_min_enum_map_new_copy(NULL,
                                  &copy);
    bool test_null_source = (copy == NULL);

    struct dj_min_enum_map* original = NULL;

    // test 2: copy of empty map
    (void)d_min_enum_map_new(&original);
    (void)d_min_enum_map_new_copy(original,
                                  &copy);
    bool test_empty_copy = ( (copy != NULL)      &&
                             (copy != original)  &&
                             (copy->count == 0) );

    if (copy)
    {
        d_min_enum_map_free(copy);
        copy = NULL;
    }

    // populate original for remaining tests
    if (original)
    {
        d_min_enum_map_put(original,
                           D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                           value1);
        d_min_enum_map_put(original,
                           D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                           value2);
        d_min_enum_map_put(original,
                           D_TEST_COLOR_MIN_ENUM_MAP_YELLOW,
                           value3);
        d_min_enum_map_put(original,
                           D_TEST_COLOR_MIN_ENUM_MAP_RED,
                           value4);
    }

    (void)d_min_enum_map_new_copy(original,
                                  &copy);

    // test 3: count matches
    bool test_count_matches = ( (original)  &&
                                (copy)      &&
                                (copy->count == original->count) );

    //   test 4: the copy holds exactly its entries: it allocates the
    // source's count, so its capacity is that count, not the source's
    bool test_capacity_matches = ( (original)  &&
                                   (copy)      &&
                                   (copy->capacity == copy->count) );

    // test 5: all values retrievable and correct
    bool test_values_match = false;

    if ( (original) &&
         (copy) )
    {
        void* v1 = NULL;
        (void)d_min_enum_map_get(copy,
                                 D_TEST_COLOR_MIN_ENUM_MAP_BLUE,
                                 &v1);
        void* v2 = NULL;
        (void)d_min_enum_map_get(copy,
                                 D_TEST_COLOR_MIN_ENUM_MAP_GREEN,
                                 &v2);
        void* v3 = NULL;
        (void)d_min_enum_map_get(copy,
                                 D_TEST_COLOR_MIN_ENUM_MAP_YELLOW,
                                 &v3);
        void* v4 = NULL;
        (void)d_min_enum_map_get(copy,
                                 D_TEST_COLOR_MIN_ENUM_MAP_RED,
                                 &v4);

        test_values_match = ( (v1 == value1)  &&
                              (v2 == value2)  &&
                              (v3 == value3)  &&
                              (v4 == value4) );
    }

    // test 6: copy maintains sorted order
    bool test_sorted_order = false;

    if ( (copy)           &&
         (copy->entries)  &&
         (copy->count >= 4) )
    {
        test_sorted_order = ( (copy->entries[0].key < copy->entries[1].key)  &&
                              (copy->entries[1].key < copy->entries[2].key)  &&
                              (copy->entries[2].key < copy->entries[3].key) );
    }

    // test 7: modifying copy doesn't affect original
    bool test_copy_independent = false;

    if ( (original) &&
         (copy) )
    {
        d_min_enum_map_put(copy,
                           D_TEST_COLOR_MIN_ENUM_MAP_PURPLE,
                           value1);
        d_min_enum_map_remove(copy,
                              D_TEST_COLOR_MIN_ENUM_MAP_RED);

        test_copy_independent =
            ( (d_min_enum_map_count(original) == 4)                      &&
              (!d_container_yes(d_min_enum_map_contains(
                                    original,
                                    D_TEST_COLOR_MIN_ENUM_MAP_PURPLE)))  &&
              (d_container_yes(d_min_enum_map_contains(
                                   original,
                                   D_TEST_COLOR_MIN_ENUM_MAP_RED))) );
    }

    // test 8: modifying original doesn't affect copy
    bool test_original_independent = false;

    if ( (original) &&
         (copy) )
    {
        d_min_enum_map_put(original,
                           D_TEST_COLOR_MIN_ENUM_MAP_ORANGE,
                           value2);
        d_min_enum_map_remove(original,
                              D_TEST_COLOR_MIN_ENUM_MAP_BLUE);

        test_original_independent =
            ( (!d_container_yes(d_min_enum_map_contains(
                                    copy,
                                    D_TEST_COLOR_MIN_ENUM_MAP_ORANGE))) &&
              (d_container_yes(d_min_enum_map_contains(
                                   copy,
                                   D_TEST_COLOR_MIN_ENUM_MAP_BLUE))) );
    }

    // cleanup
    if (value1)
    {
        free(value1);
    }

    if (value2)
    {
        free(value2);
    }

    if (value3)
    {
        free(value3);
    }

    if (value4)
    {
        free(value4);
    }

    if (original)
    {
        d_min_enum_map_free(original);
    }

    if (copy)
    {
        d_min_enum_map_free(copy);
    }

    // build result tree
    d_test_suite_test(_suite,
                      "d_min_enum_map_new_copy");

    D_TEST_CHECK_MSG(_suite,
                     "null_source",
                     test_null_source,
                     "returns NULL for NULL source");
    D_TEST_CHECK_MSG(_suite,
                     "empty_copy",
                     test_empty_copy,
                     "copies empty map successfully");
    D_TEST_CHECK_MSG(_suite,
                     "count_matches",
                     test_count_matches,
                     "copy has correct count");
    D_TEST_CHECK_MSG(_suite,
                     "capacity_compact",
                     test_capacity_matches,
                     "copy's capacity is its count");
    D_TEST_CHECK_MSG(_suite,
                     "values_match",
                     test_values_match,
                     "copy retrieves same values");
    D_TEST_CHECK_MSG(_suite,
                     "sorted_order",
                     test_sorted_order,
                     "copy maintains sorted order");
    D_TEST_CHECK_MSG(_suite,
                     "copy_independent",
                     test_copy_independent,
                     "modifying copy preserves original");
    D_TEST_CHECK_MSG(_suite,
                     "original_independent",
                     test_original_independent,
                     "modifying original preserves copy");

    return true;
}


//==============================================================================
// 7.  CORE OPERATIONS AGGREGATOR
//==============================================================================

/*
d_tests_min_enum_map_core_all
  Runs all core operation tests.
  Tests the following:
  - d_min_enum_map_new
  - d_min_enum_map_put
  - d_min_enum_map_get
  - d_min_enum_map_contains
  - d_min_enum_map_count
  - d_min_enum_map_remove
*/
bool
d_tests_min_enum_map_core_all(
    struct dj_test_suite* _suite
)
{
    d_test_suite_block(_suite,
                       "Core Map Operations");

    d_tests_min_enum_map_new(_suite);
    d_tests_min_enum_map_new_copy(_suite);
    d_tests_min_enum_map_put(_suite);
    d_tests_min_enum_map_get(_suite);
    d_tests_min_enum_map_contains(_suite);
    d_tests_min_enum_map_count(_suite);
    d_tests_min_enum_map_remove(_suite);

    return true;
}
