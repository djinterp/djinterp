/*******************************************************************************
* djinterp [utility]                                   dvalue_tests_containers.c
*
* The dvalue suite's lists and tables: growth, order, removal, and walks over
* a table that changes under them.
*
*
* requires:  C17
* path:      /tests/djinterp/c/util/dvalue/dvalue_tests_containers.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.02
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "./dvalue_tests.h"  // corresponding header

// std
#include <stdio.h>   // snprintf
#include <string.h>  // memcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/util/dvalue.h"              // dj_value
#include "../../../../../inc/djinterp/modules/test/c/test_suite.h"  // D_TEST_REQUIRE
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // int64_t


/**
 * @brief Writes the key "k<n>".
 *
 * @param[out] _out       receives the key, terminated.
 * @param[in]  _capacity  how many bytes _out holds.
 * @param[in]  _n         the key's number.
 * @return the key's length; 0 when snprintf fails.
 */
static
size_t
d_tests_dvalue_key(
    char*  _out,
    size_t _capacity,
    size_t _n
)
{
    const int written = snprintf(_out,
                                 _capacity,
                                 "k%lu",
                                 (unsigned long)_n);

    return (written > 0) ? (size_t)written : 0u;
}

/**
 * @brief Inserts a key, by strlen, whose value is an integer.
 *
 * @param[in,out] _table    the table.
 * @param[in]     _key      the key.
 * @param[in]     _integer  its value.
 * @return true when it is inserted.
 */
static
bool
d_tests_dvalue_put(
    struct dj_value* _table,
    const char*      _key,
    int64_t          _integer
)
{
    struct dj_value* value = d_value_table_insert(_table,
                                                  _key,
                                                  strlen(_key));

    if (!value)
    {
        return false;
    }

    d_value_set_integer(value,
                        _integer);

    return true;
}

/**
 * @brief Whether a walk gives exactly some keys, in order.
 *
 * @param[in] _table  the table.
 * @param[in] _keys   the keys expected, separated by spaces.
 * @return true when it does.
 */
static
bool
d_tests_dvalue_order_is(
    const struct dj_value* _table,
    const char*            _keys
)
{
    size_t                 cursor = 0u;
    const char*            key    = NULL;
    size_t                 length = 0u;
    const char*            at     = _keys;
    const struct dj_value* value  = NULL;

    while ((value = d_value_table_walk(_table,
                                       &cursor,
                                       &key,
                                       &length)) != NULL)
    {
        const char* end = at;

        while ( (*end != '\0') &&
                (*end != ' ') )
        {
            ++end;
        }

        if ( ((size_t)(end - at) != length)  ||
             (memcmp(at,
                     key,
                     length) != 0)           ||
             (key[length] != '\0') )
        {
            return false;
        }

        at = (*end == ' ') ? end + 1 : end;
    }

    return (*at == '\0');
}

/*
d_tests_dvalue_list_push
  Values pushed onto a list.
  Tests the following:
  - each push gives a value that is nothing, at the end
  - a thousand pushes keep their order through the array's growth
  - at and get read the same value
  - a list may hold a list
*/
bool
d_tests_dvalue_list_push(void)
{
    struct dj_value*       pushed = NULL;
    const struct dj_value* read   = NULL;
    int64_t                whole  = 0;
    bool                   order  = true;

    struct dj_value list;  // filled before it is read
    d_value_init(&list);
    D_TEST_REQUIRE(d_value_set_list(&list));
    D_TEST_EXPECT(d_value_list_count(&list) == 0u);

    for (int64_t i = 0; i < 1000; ++i)
    {
        pushed = d_value_list_push(&list);
        order  = ( (order)           &&
                   (pushed != NULL)  &&
                   (d_value_tag(pushed) == D_VALUE_NONE) );
        d_value_set_integer(pushed,
                            i);
    }

    D_TEST_REQUIRE(order);

    D_TEST_EXPECT(d_value_list_count(&list) == 1000u);

    for (size_t i = 0u; i < 1000u; ++i)
    {
        order = ( (order)                        &&
                  (d_value_get_integer(d_value_list_get(&list,
                                                        i),
                                       &whole))  &&
                  (whole == (int64_t)i)          &&
                  (d_value_list_at(&list,
                                   i) == d_value_list_get(&list,
                                                          i)) );
    }

    D_TEST_EXPECT(order);

    pushed = d_value_list_push(&list);
    D_TEST_REQUIRE( (pushed != NULL) &&
                    (d_value_set_list(pushed)) );
    D_TEST_REQUIRE(d_value_list_push(pushed) != NULL);
    read = d_value_list_get(&list,
                            1000u);
    D_TEST_EXPECT( (d_value_tag(read) == D_VALUE_LIST) &&
                   (d_value_list_count(read) == 1u) );

    d_value_clear(&list);

    return true;
}

/*
d_tests_dvalue_list_remove
  Values removed from a list.
  Tests the following:
  - a value in the middle goes, and the ones after move down
  - the last value goes
  - a removed value's text is freed with it (the sanitizers watch)
*/
bool
d_tests_dvalue_list_remove(void)
{
    int64_t whole = 0;

    struct dj_value list;  // filled before it is read
    d_value_init(&list);
    D_TEST_REQUIRE(d_value_set_list(&list));

    for (int64_t i = 0; i < 5; ++i)
    {
        struct dj_value* pushed = d_value_list_push(&list);

        D_TEST_REQUIRE(pushed != NULL);
        d_value_set_integer(pushed,
                            i);
    }

    D_TEST_REQUIRE(d_value_set_text(d_value_list_at(&list,
                                                    2u),
                                    "two",
                                    3u));
    D_TEST_EXPECT(d_value_list_remove(&list,
                                      2u));
    D_TEST_EXPECT(d_value_list_count(&list) == 4u);
    D_TEST_EXPECT( (d_value_get_integer(d_value_list_get(&list,
                                                         2u),
                                        &whole)) &&
                   (whole == 3) );

    D_TEST_EXPECT(d_value_list_remove(&list,
                                      3u));
    D_TEST_EXPECT(d_value_list_count(&list) == 3u);
    D_TEST_EXPECT( (d_value_get_integer(d_value_list_get(&list,
                                                         2u),
                                        &whole)) &&
                   (whole == 3) );

    d_value_clear(&list);

    return true;
}

/*
d_tests_dvalue_list_refused
  What a list refuses.
  Tests the following:
  - pushing onto, reading from or removing from what is not a list
  - reading or removing past the end
  - the count of what is not a list is 0
*/
bool
d_tests_dvalue_list_refused(void)
{
    struct dj_value value;  // filled before it is read

    d_value_init(&value);
    d_value_set_integer(&value,
                        1);

    D_TEST_EXPECT(d_value_list_push(&value) == NULL);
    D_TEST_EXPECT(d_value_list_at(&value,
                                  0u) == NULL);
    D_TEST_EXPECT(d_value_list_get(&value,
                                   0u) == NULL);
    D_TEST_EXPECT(!d_value_list_remove(&value,
                                       0u));
    D_TEST_EXPECT(d_value_list_count(&value) == 0u);
    D_TEST_EXPECT(d_value_list_push(NULL) == NULL);
    D_TEST_EXPECT(d_value_list_count(NULL) == 0u);

    D_TEST_REQUIRE(d_value_set_list(&value));
    D_TEST_EXPECT(d_value_list_at(&value,
                                  0u) == NULL);
    D_TEST_EXPECT(!d_value_list_remove(&value,
                                       0u));
    D_TEST_REQUIRE(d_value_list_push(&value) != NULL);
    D_TEST_EXPECT(d_value_list_get(&value,
                                   1u) == NULL);
    D_TEST_EXPECT(d_value_tag(d_value_list_get(&value,
                                               0u)) == D_VALUE_NONE);

    d_value_clear(&value);

    return true;
}

/*
d_tests_dvalue_table_keys
  Keys of any bytes.
  Tests the following:
  - the empty key, and keys that differ only past a NUL, are three keys
  - a key inserted again gives the value it has, not a new one
  - find and get read the same value; a key not there is NULL
  - five thousand keys, through the index's growth, each found with its value
  - a key deleted is gone, and deleting it again is false
*/
bool
d_tests_dvalue_table_keys(void)
{
    struct dj_value* value = NULL;
    int64_t          whole = 0;
    bool             found = true;

    struct dj_value table;  // filled before it is read
    d_value_init(&table);
    D_TEST_REQUIRE(d_value_set_table(&table));

    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "",
                                      1));
    value = d_value_table_insert(&table,
                                 "a\0b",
                                 3u);
    D_TEST_REQUIRE(value != NULL);
    d_value_set_integer(value,
                        2);
    value = d_value_table_insert(&table,
                                 "a\0c",
                                 3u);
    D_TEST_REQUIRE(value != NULL);
    d_value_set_integer(value,
                        3);
    D_TEST_EXPECT(d_value_table_count(&table) == 3u);

    D_TEST_EXPECT( (d_value_get_integer(d_value_table_get(&table,
                                                          "a\0b",
                                                          3u),
                                        &whole)) &&
                   (whole == 2) );
    D_TEST_EXPECT( (d_value_get_integer(d_value_table_get(&table,
                                                          NULL,
                                                          0u),
                                        &whole)) &&
                   (whole == 1) );
    D_TEST_EXPECT(d_value_table_get(&table,
                                    "a",
                                    1u) == NULL);

    value = d_value_table_insert(&table,
                                 "a\0c",
                                 3u);
    D_TEST_EXPECT( (d_value_get_integer(value,
                                        &whole)) &&
                   (whole == 3) );
    D_TEST_EXPECT(d_value_table_count(&table) == 3u);
    D_TEST_EXPECT(d_value_table_find(&table,
                                     "a\0c",
                                     3u) ==
                  d_value_table_get(&table,
                                    "a\0c",
                                    3u));

    char key[32];  // filled before it is read
    for (size_t i = 0u; i < 5000u; ++i)
    {
        const size_t length = d_tests_dvalue_key(key,
                                                 sizeof(key),
                                                 i);

        value = d_value_table_insert(&table,
                                     key,
                                     length);
        found = ( (found) &&
                  (value != NULL) );
        d_value_set_integer(value,
                            (int64_t)i);
    }

    D_TEST_REQUIRE(found);

    D_TEST_EXPECT(d_value_table_count(&table) == 5003u);

    for (size_t i = 0u; i < 5000u; ++i)
    {
        const size_t length = d_tests_dvalue_key(key,
                                                 sizeof(key),
                                                 i);

        found = ( (found)                        &&
                  (d_value_get_integer(d_value_table_get(&table,
                                                         key,
                                                         length),
                                       &whole))  &&
                  (whole == (int64_t)i) );
    }

    D_TEST_EXPECT(found);

    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "a\0b",
                                       3u));
    D_TEST_EXPECT(d_value_table_get(&table,
                                    "a\0b",
                                    3u) == NULL);
    D_TEST_EXPECT(!d_value_table_delete(&table,
                                        "a\0b",
                                        3u));
    D_TEST_EXPECT(d_value_table_count(&table) == 5002u);

    d_value_clear(&table);

    return true;
}

/*
d_tests_dvalue_table_order
  The order of a table's keys.
  Tests the following:
  - a walk gives the keys in the order they were first inserted
  - setting a key's value again keeps its place
  - a key deleted and inserted again goes last
  - next and walk agree, and a walk's key is NUL-terminated
  - a walk past the end stays past it
*/
bool
d_tests_dvalue_table_order(void)
{
    size_t           cursor = 0u;
    const char*      key    = NULL;
    size_t           length = 0u;
    struct dj_value* value  = NULL;

    struct dj_value table;  // filled before it is read
    d_value_init(&table);
    D_TEST_REQUIRE(d_value_set_table(&table));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          ""));

    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "zeta",
                                      1));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "alpha",
                                      2));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "mid",
                                      3));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          "zeta alpha mid"));

    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "zeta",
                                      4));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          "zeta alpha mid"));

    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "zeta",
                                       4u));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          "alpha mid"));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "zeta",
                                      5));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          "alpha mid zeta"));

    value = d_value_table_next(&table,
                               &cursor,
                               &key,
                               &length);
    D_TEST_EXPECT( (value == d_value_table_find(&table,
                                                "alpha",
                                                5u))  &&
                   (length == 5u)                     &&
                   (key[5] == '\0') );
    D_TEST_REQUIRE(d_value_table_next(&table,
                                      &cursor,
                                      NULL,
                                      NULL) != NULL);
    D_TEST_REQUIRE(d_value_table_next(&table,
                                      &cursor,
                                      NULL,
                                      NULL) != NULL);
    D_TEST_EXPECT(d_value_table_next(&table,
                                     &cursor,
                                     NULL,
                                     NULL) == NULL);
    D_TEST_EXPECT(d_value_table_next(&table,
                                     &cursor,
                                     NULL,
                                     NULL) == NULL);

    // every key gone: the table walks as empty, and fills again in order
    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "alpha",
                                       5u));
    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "mid",
                                       3u));
    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "zeta",
                                       4u));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          ""));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "b",
                                      1));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "a",
                                      1));
    D_TEST_EXPECT(d_tests_dvalue_order_is(&table,
                                          "b a"));

    d_value_clear(&table);

    return true;
}

/*
d_tests_dvalue_table_walk_changing
  A walk over a table that changes under it.
  Tests the following:
  - a key ahead of the walk, deleted, is skipped
  - a key inserted during the walk is reached, last
  - the key the walk stands on, deleted, does not lose the walk its place
  - a walk survives the squeeze of dead entries that a later insertion makes
*/
bool
d_tests_dvalue_table_walk_changing(void)
{
    size_t      cursor = 0u;
    const char* key    = NULL;
    size_t      length = 0u;
    size_t      seen   = 0u;
    bool        right  = true;

    struct dj_value table;  // filled before it is read
    d_value_init(&table);
    D_TEST_REQUIRE(d_value_set_table(&table));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "a",
                                      1));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "b",
                                      2));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "c",
                                      3));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "d",
                                      4));

    // on a: c deleted, e inserted
    D_TEST_REQUIRE(d_value_table_next(&table,
                                      &cursor,
                                      &key,
                                      &length) != NULL);
    D_TEST_EXPECT( (length == 1u) &&
                   (key[0] == 'a') );
    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "c",
                                       1u));
    D_TEST_REQUIRE(d_tests_dvalue_put(&table,
                                      "e",
                                      5));

    // on b: b itself deleted
    D_TEST_REQUIRE(d_value_table_next(&table,
                                      &cursor,
                                      &key,
                                      &length) != NULL);
    D_TEST_EXPECT( (length == 1u) &&
                   (key[0] == 'b') );
    D_TEST_EXPECT(d_value_table_delete(&table,
                                       "b",
                                       1u));

    D_TEST_REQUIRE(d_value_table_next(&table,
                                      &cursor,
                                      &key,
                                      &length) != NULL);
    D_TEST_EXPECT( (length == 1u) &&
                   (key[0] == 'd') );
    D_TEST_REQUIRE(d_value_table_next(&table,
                                      &cursor,
                                      &key,
                                      &length) != NULL);
    D_TEST_EXPECT( (length == 1u) &&
                   (key[0] == 'e') );
    D_TEST_EXPECT(d_value_table_next(&table,
                                     &cursor,
                                     &key,
                                     &length) == NULL);

    // a walk on the 50th of 100 keys; the first 50 deleted, 200 inserted, so
    // the dead are squeezed out under it
    d_value_clear(&table);
    D_TEST_REQUIRE(d_value_set_table(&table));

    char name[32];  // filled before it is read
    for (size_t i = 0u; i < 100u; ++i)
    {
        const size_t n = d_tests_dvalue_key(name,
                                            sizeof(name),
                                            i);

        right = ( (right) &&
                  (d_value_table_insert(&table,
                                        name,
                                        n) != NULL) );
    }

    cursor = 0u;

    for (size_t i = 0u; i < 50u; ++i)
    {
        right = ( (right) &&
                  (d_value_table_next(&table,
                                      &cursor,
                                      NULL,
                                      NULL) != NULL) );
    }

    for (size_t i = 0u; i < 50u; ++i)
    {
        const size_t n = d_tests_dvalue_key(name,
                                            sizeof(name),
                                            i);

        right = ( (right) &&
                  (d_value_table_delete(&table,
                                        name,
                                        n)) );
    }

    for (size_t i = 100u; i < 300u; ++i)
    {
        const size_t n = d_tests_dvalue_key(name,
                                            sizeof(name),
                                            i);

        right = ( (right) &&
                  (d_value_table_insert(&table,
                                        name,
                                        n) != NULL) );
    }

    D_TEST_REQUIRE(right);

    // the walk goes on from k50, through k299
    for (size_t i = 50u; i < 300u; ++i)
    {
        const size_t n = d_tests_dvalue_key(name,
                                            sizeof(name),
                                            i);

        right = ( (right)                                &&
                  (d_value_table_next(&table,
                                      &cursor,
                                      &key,
                                      &length) != NULL)  &&
                  (length == n)                          &&
                  (memcmp(key,
                          name,
                          n) == 0) );
        ++seen;
    }

    D_TEST_EXPECT(right);
    D_TEST_EXPECT(seen == 250u);
    D_TEST_EXPECT(d_value_table_next(&table,
                                     &cursor,
                                     NULL,
                                     NULL) == NULL);

    d_value_clear(&table);

    return true;
}

/*
d_tests_dvalue_table_churn
  Many insertions and deletions.
  Tests the following:
  - ten thousand rounds, each inserting a key and deleting the one inserted
    eight rounds before, leave the last eight, in order, with their values
  - the table's count follows every round
*/
bool
d_tests_dvalue_table_churn(void)
{
    size_t      cursor = 0u;
    const char* key    = NULL;
    size_t      length = 0u;
    bool        right  = true;
    int64_t     whole  = 0;

    struct dj_value table;  // filled before it is read
    d_value_init(&table);
    D_TEST_REQUIRE(d_value_set_table(&table));

    char name[32];  // filled before it is read
    for (size_t i = 0u; i < 10000u; ++i)
    {
        const size_t     n     = d_tests_dvalue_key(name,
                                                    sizeof(name),
                                                    i);
        struct dj_value* value = d_value_table_insert(&table,
                                                      name,
                                                      n);

        right = ( (right) &&
                  (value != NULL) );
        d_value_set_integer(value,
                            (int64_t)i);

        if (i >= 8u)
        {
            const size_t old = d_tests_dvalue_key(name,
                                                  sizeof(name),
                                                  i - 8u);

            right = ( (right) &&
                      (d_value_table_delete(&table,
                                            name,
                                            old)) );
        }

        right = ( (right) &&
                  (d_value_table_count(&table) == ((i < 8u) ? i + 1u : 8u)) );
    }

    D_TEST_EXPECT(right);

    for (size_t i = 9992u; i < 10000u; ++i)
    {
        const size_t           n     = d_tests_dvalue_key(name,
                                                          sizeof(name),
                                                          i);
        const struct dj_value* value = d_value_table_walk(&table,
                                                          &cursor,
                                                          &key,
                                                          &length);

        right = ( (right)                        &&
                  (value != NULL)                &&
                  (length == n)                  &&
                  (memcmp(key,
                          name,
                          n) == 0)               &&
                  (d_value_get_integer(value,
                                       &whole))  &&
                  (whole == (int64_t)i) );
    }

    D_TEST_EXPECT(right);
    D_TEST_EXPECT(d_value_table_walk(&table,
                                     &cursor,
                                     NULL,
                                     NULL) == NULL);

    d_value_clear(&table);

    return true;
}

/*
d_tests_dvalue_table_refused
  What a table refuses.
  Tests the following:
  - insert, find, get, delete and a walk on what is not a table
  - a NULL key with a length; a walk with no cursor
  - the count of what is not a table is 0
*/
bool
d_tests_dvalue_table_refused(void)
{
    size_t cursor = 0u;

    struct dj_value value;  // filled before it is read
    d_value_init(&value);
    D_TEST_REQUIRE(d_value_set_list(&value));

    D_TEST_EXPECT(d_value_table_insert(&value,
                                       "k",
                                       1u) == NULL);
    D_TEST_EXPECT(d_value_table_find(&value,
                                     "k",
                                     1u) == NULL);
    D_TEST_EXPECT(d_value_table_get(&value,
                                    "k",
                                    1u) == NULL);
    D_TEST_EXPECT(!d_value_table_delete(&value,
                                        "k",
                                        1u));
    D_TEST_EXPECT(d_value_table_next(&value,
                                     &cursor,
                                     NULL,
                                     NULL) == NULL);
    D_TEST_EXPECT(d_value_table_count(&value) == 0u);
    D_TEST_EXPECT(d_value_table_count(NULL) == 0u);

    D_TEST_REQUIRE(d_value_set_table(&value));
    D_TEST_EXPECT(d_value_table_insert(&value,
                                       NULL,
                                       1u) == NULL);
    D_TEST_EXPECT(d_value_table_get(&value,
                                    NULL,
                                    1u) == NULL);
    D_TEST_EXPECT(!d_value_table_delete(&value,
                                        NULL,
                                        1u));
    D_TEST_EXPECT(d_value_table_walk(&value,
                                     NULL,
                                     NULL,
                                     NULL) == NULL);
    D_TEST_EXPECT(d_value_table_count(&value) == 0u);

    d_value_clear(&value);

    return true;
}
