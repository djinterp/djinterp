/*******************************************************************************
* djinterp [utility]                                        dvalue_alloc_tests.c
*
* The dvalue white-box suite: dvalue.c included here with malloc and realloc
* counted, so that a test can let n allocations through and fail the next,
* for every n until the operation succeeds.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dvalue/dvalue_alloc_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dvalue_alloc_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <stdlib.h>  // malloc, realloc, before they are counted
#include <string.h>  // memcmp
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"              // dj_value
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE


// the allocations still allowed; the largest size_t, all of them
static size_t dj_internal_tests_dvalue_alloc_left = (size_t)-1;

/**
 * @brief Allocates as malloc does, failing once no allocation is left.
 *
 * @param[in] _bytes  how many bytes.
 * @return the block; NULL once no allocation is left.
 */
static
void*
d_tests_dvalue_alloc_malloc(
    size_t _bytes
)
{
    if (dj_internal_tests_dvalue_alloc_left == 0u)
    {
        return NULL;
    }

    if (dj_internal_tests_dvalue_alloc_left != (size_t)-1)
    {
        --dj_internal_tests_dvalue_alloc_left;
    }

    return malloc(_bytes);
}

/**
 * @brief Resizes as realloc does, failing once no allocation is left.
 *
 * @param[in,out] _block  the block; NULL to allocate.
 * @param[in]     _bytes  how many bytes.
 * @return the block; NULL once no allocation is left, _block then kept.
 */
static
void*
d_tests_dvalue_alloc_realloc(
    void*  _block,
    size_t _bytes
)
{
    if (dj_internal_tests_dvalue_alloc_left == 0u)
    {
        return NULL;
    }

    if (dj_internal_tests_dvalue_alloc_left != (size_t)-1)
    {
        --dj_internal_tests_dvalue_alloc_left;
    }

    return realloc(_block,
                   _bytes);
}

// malloc
//   macro: dvalue.c's malloc, d_tests_dvalue_alloc_malloc.
#define malloc(_bytes)          d_tests_dvalue_alloc_malloc(_bytes)

// realloc
//   macro: dvalue.c's realloc, d_tests_dvalue_alloc_realloc.
#define realloc(_block, _bytes) d_tests_dvalue_alloc_realloc(_block, _bytes)

// djinterp: the unit under test, built against the allocator above
#include "../../../../../src/djinterp/c/util/dvalue.c"  // under test

#undef malloc
#undef realloc

/**
 * @brief Whether a table holds exactly the keys "k0" to "k<count - 1>", in
 *        order, each with its number as an integer.
 *
 * @param[in] _table  the table.
 * @param[in] _count  how many keys.
 * @return true when it does.
 */
static
bool
d_tests_dvalue_alloc_keys_are(
    const struct dj_value* _table,
    size_t                 _count
)
{
    size_t                 cursor = 0u;
    const char*            key    = NULL;
    size_t                 length = 0u;
    const struct dj_value* value  = NULL;
    size_t                 seen   = 0u;
    int64_t                whole  = 0;

    while ((value = d_value_table_walk(_table,
                                       &cursor,
                                       &key,
                                       &length)) != NULL)
    {
        char         want[32];  // filled before it is read
        const size_t n = (size_t)snprintf(want,
                                          sizeof(want),
                                          "k%lu",
                                          (unsigned long)seen);

        if ( (length != n)                   ||
             (memcmp(key,
                     want,
                     n) != 0)                ||
             (!d_value_get_integer(value,
                                   &whole))  ||
             (whole != (int64_t)seen) )
        {
            return false;
        }

        ++seen;
    }

    return ( (seen == _count) &&
             (d_value_table_count(_table) == _count) );
}

/*
d_tests_dvalue_alloc_setters
  The setters that allocate, with no allocation left.
  Tests the following:
  - text, bytes, a list and a table each give false
  - the value keeps the text it held
*/
bool
d_tests_dvalue_alloc_setters(void)
{
    size_t length = 0u;
    bool   kept   = false;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);
    D_TEST_REQUIRE(d_value_set_text(&value,
                                    "kept",
                                    4u));

    dj_internal_tests_dvalue_alloc_left = 0u;
    D_TEST_EXPECT(!d_value_set_text(&value,
                                    "new",
                                    3u));
    D_TEST_EXPECT(!d_value_set_bytes(&value,
                                     (const uint8_t*)"new",
                                     3u));
    D_TEST_EXPECT(!d_value_set_list(&value));
    D_TEST_EXPECT(!d_value_set_table(&value));
    dj_internal_tests_dvalue_alloc_left = (size_t)-1;

    kept = ( (d_value_tag(&value) == D_VALUE_TEXT)  &&
             (d_value_text(&value,
                           &length) != NULL)        &&
             (length == 4u)                         &&
             (memcmp(d_value_text(&value,
                                  NULL),
                     "kept",
                     4u) == 0) );
    D_TEST_EXPECT(kept);

    d_value_clear(&value);

    return true;
}

/*
d_tests_dvalue_alloc_push
  A push onto a full list, with no allocation left.
  Tests the following:
  - the push gives NULL
  - the list keeps its count and values, and takes the push once memory is
    back
*/
bool
d_tests_dvalue_alloc_push(void)
{
    struct dj_value* pushed = NULL;
    int64_t          whole  = 0;
    bool             made   = true;

    struct dj_value list;  // filled before it is read
    d_value_init(&list);
    D_TEST_REQUIRE(d_value_set_list(&list));

    // pushes until the array is full: its capacity is a power of two
    for (int64_t i = 0; i < 8; ++i)
    {
        pushed = d_value_list_push(&list);
        made   = ( (made) &&
                   (pushed != NULL) );
        d_value_set_integer(pushed,
                            i);
    }

    D_TEST_REQUIRE(made);
    D_TEST_REQUIRE(list.as.list->count == list.as.list->capacity);

    dj_internal_tests_dvalue_alloc_left = 0u;
    D_TEST_EXPECT(d_value_list_push(&list) == NULL);
    dj_internal_tests_dvalue_alloc_left = (size_t)-1;

    D_TEST_EXPECT(d_value_list_count(&list) == 8u);
    D_TEST_EXPECT( (d_value_get_integer(d_value_list_get(&list,
                                                         7u),
                                        &whole)) &&
                   (whole == 7) );
    D_TEST_EXPECT(d_value_list_push(&list) != NULL);
    D_TEST_EXPECT(d_value_list_count(&list) == 9u);

    d_value_clear(&list);

    return true;
}

/*
d_tests_dvalue_alloc_insert
  A new key's insertion, failed at each of its allocations: its key's copy,
the entries' growth and the index's.
  Tests the following:
  - for every count of keys up to 40, every way the next insertion can fail
    gives NULL and leaves the keys, their order and their values
  - the same insertion succeeds once memory is back
*/
bool
d_tests_dvalue_alloc_insert(void)
{
    bool   right = true;
    size_t tried = 0u;

    struct dj_value table;  // filled before it is read
    d_value_init(&table);
    D_TEST_REQUIRE(d_value_set_table(&table));

    for (size_t count = 0u; count < 40u; ++count)
    {
        char             key[32];  // filled before it is read
        const size_t     n     = (size_t)snprintf(key,
                                                  sizeof(key),
                                                  "k%lu",
                                                  (unsigned long)count);
        struct dj_value* value = NULL;

        // fail the first allocation, then the second, until none fails
        for (size_t allowed = 0u; ; ++allowed)
        {
            dj_internal_tests_dvalue_alloc_left = allowed;
            value = d_value_table_insert(&table,
                                         key,
                                         n);
            dj_internal_tests_dvalue_alloc_left = (size_t)-1;

            if (value)
            {
                break;
            }

            ++tried;
            right = ( (right)                         &&
                      (d_value_table_get(&table,
                                         key,
                                         n) == NULL)  &&
                      (d_tests_dvalue_alloc_keys_are(&table,
                                                     count)) );
        }

        d_value_set_integer(value,
                            (int64_t)count);
        right = ( (right) &&
                  (d_tests_dvalue_alloc_keys_are(&table,
                                                 count + 1u)) );
    }

    D_TEST_EXPECT(right);
    D_TEST_EXPECT(tried >= 40u);

    d_value_clear(&table);

    return true;
}

/*
d_tests_dvalue_alloc_copy
  A deep copy, failed at each of its allocations.
  Tests the following:
  - each failure gives false, and the destination is nothing
  - nothing is leaked (the sanitizers watch)
  - with memory back, the copy is equal to its source
*/
bool
d_tests_dvalue_alloc_copy(void)
{
    struct dj_value* item  = NULL;
    bool             right = true;
    size_t           tried = 0u;

    struct dj_value source;  // filled before it is read
    d_value_init(&source);
    struct dj_value copy;  // filled before it is read
    d_value_init(&copy);

    // [ "a", { "k": [1, "b"], "j": bytes }, [] ]
    D_TEST_REQUIRE(d_value_set_list(&source));
    D_TEST_REQUIRE(d_value_set_text(d_value_list_push(&source),
                                    "a",
                                    1u));
    item = d_value_list_push(&source);
    D_TEST_REQUIRE( (item != NULL) &&
                    (d_value_set_table(item)) );
    item = d_value_table_insert(item,
                                "k",
                                1u);
    D_TEST_REQUIRE( (item != NULL) &&
                    (d_value_set_list(item)) );
    d_value_set_integer(d_value_list_push(item),
                        1);
    D_TEST_REQUIRE(d_value_set_text(d_value_list_push(item),
                                    "b",
                                    1u));
    D_TEST_REQUIRE(d_value_set_bytes(d_value_table_insert(d_value_list_at(
                                                              &source,
                                                              1u),
                                                          "j",
                                                          1u),
                                     (const uint8_t*)"\x01",
                                     1u));
    D_TEST_REQUIRE(d_value_set_list(d_value_list_push(&source)));

    for (size_t allowed = 0u; ; ++allowed)
    {
        bool made = false;

        D_TEST_REQUIRE(d_value_set_text(&copy,
                                        "old",
                                        3u));
        dj_internal_tests_dvalue_alloc_left = allowed;
        made = d_value_copy(&copy,
                            &source);
        dj_internal_tests_dvalue_alloc_left = (size_t)-1;

        if (made)
        {
            break;
        }

        ++tried;
        right = ( (right) &&
                  (d_value_tag(&copy) == D_VALUE_NONE) );
    }

    D_TEST_EXPECT(right);
    D_TEST_EXPECT(tried >= 10u);
    D_TEST_EXPECT(d_value_equal(&copy,
                                &source));

    d_value_clear(&copy);
    d_value_clear(&source);

    return true;
}

/*
d_tests_dvalue_alloc_equal
  Comparisons deeper than their inline frames, with no allocation left.
  Tests the following:
  - d_value_equal_with gives -1, memory having run out
  - d_value_equal still answers rightly, equal and not
*/
bool
d_tests_dvalue_alloc_equal(void)
{
    struct dj_value* at   = NULL;
    bool             made = true;

    struct dj_value a;  // filled before it is read
    d_value_init(&a);
    struct dj_value b;  // filled before it is read
    d_value_init(&b);

    at = &a;

    for (size_t i = 0u;
         ( (made) &&
           (i < 100u) );
         ++i)
    {
        made = d_value_set_list(at);
        at   = (made) ? d_value_list_push(at) : NULL;
        made = (at != NULL);
    }

    D_TEST_REQUIRE(made);
    d_value_set_integer(at,
                        1);
    D_TEST_REQUIRE(d_value_copy(&b,
                                &a));

    dj_internal_tests_dvalue_alloc_left = 0u;
    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == -1);
    D_TEST_EXPECT(d_value_equal(&a,
                                &b));
    d_value_set_integer(at,
                        2);
    D_TEST_EXPECT(!d_value_equal(&a,
                                 &b));
    dj_internal_tests_dvalue_alloc_left = (size_t)-1;

    D_TEST_EXPECT(d_value_equal_with(&a,
                                     &b,
                                     NULL,
                                     NULL,
                                     0u) == 0);

    d_value_clear(&a);
    d_value_clear(&b);

    return true;
}
