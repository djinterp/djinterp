/*******************************************************************************
* djinterp [test]                                   test_object_tests_metadata.c
*
* test_metadata.h's suite, block "metadata": the node's container of borrowed
* rows.
*   The storage is the caller's, bound and never grown; rows keep insertion
* order; a key a row already holds is replaced in place, which a test build
* always does (D_CFG_TEST_METADATA_REPLACE); and a NULL container reads as
* empty and refuses writes.
*
*
* requires:  C17
* path:      /tests/djinterp/modules/test/c/test_object_tests_metadata.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "./test_object_tests.h"  // corresponding header

// std
#include <string.h>  // memset


/*
d_internal_tests_test_object_ready
  An initialised container over `_storage`.
*/
static bool
d_internal_tests_test_object_ready(
    struct dj_test_metadata* _metadata,
    struct dj_test_kv*       _storage,
    size_t                   _capacity
)
{
    return ( (d_test_metadata_init(_metadata) == D_TEST_OBJECT_OK) &&
             (d_test_metadata_bind(_metadata,
                                   _storage,
                                   _capacity) == D_TEST_OBJECT_OK) );
}

/*
d_tests_test_object_metadata_init
  The two ways of saying "an empty container" agree.
  Tests the following:
  - D_TEST_METADATA_INIT has no rows, no count and no capacity
  - init empties a dirtied container to it
  - init refuses NULL
*/
bool
d_tests_test_object_metadata_init(void)
{
    const struct dj_test_metadata empty = D_TEST_METADATA_INIT;
    struct dj_test_kv             storage[2];
    struct dj_test_metadata       metadata;

    memset(&metadata, 0x3c, sizeof(metadata));
    metadata.rows = storage;

    D_TEST_REQUIRE(d_test_metadata_init(&metadata) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(metadata.rows == empty.rows);
    D_TEST_REQUIRE(metadata.count == empty.count);
    D_TEST_REQUIRE(metadata.capacity == empty.capacity);
    D_TEST_REQUIRE(empty.rows == NULL);
    D_TEST_REQUIRE(empty.count == 0u);
    D_TEST_REQUIRE(empty.capacity == 0u);

    D_TEST_REQUIRE(d_test_metadata_init(NULL) == D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_metadata_bind
  Storage is bound, and the container is empty after.
  Tests the following:
  - binding sets the rows and capacity, with no rows held
  - binding again over a container with rows empties it
  - NULL storage is allowed with no capacity and refused with one, and a
    NULL container is refused
*/
bool
d_tests_test_object_metadata_bind(void)
{
    struct dj_test_kv       storage[3];
    struct dj_test_metadata metadata;
    int                     value = 1;

    D_TEST_REQUIRE(d_internal_tests_test_object_ready(&metadata, storage, 3));
    D_TEST_REQUIRE(metadata.rows == storage);
    D_TEST_REQUIRE(metadata.capacity == 3u);
    D_TEST_REQUIRE(d_test_metadata_count(&metadata) == 0u);

    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)1,
                                       &value) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_test_metadata_bind(&metadata, storage, 3) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_test_metadata_count(&metadata) == 0u);

    D_TEST_REQUIRE(d_test_metadata_bind(&metadata, NULL, 0) ==
                   D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_test_metadata_bind(&metadata, NULL, 2) ==
                   D_TEST_OBJECT_INVALID);
    D_TEST_REQUIRE(d_test_metadata_bind(NULL, storage, 3) ==
                   D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_metadata_set
  set adds a row, replaces a key's row in place, fills up and refuses.
  Tests the following:
  - two new keys add two rows, each OK
  - the first key again is REPLACED, keeps its row's place and adds none
  - a full container returns FULL for a new key, and still replaces an old
    one
  - D_TEST_NO_KEY and a NULL container are refused
*/
bool
d_tests_test_object_metadata_set(void)
{
    struct dj_test_kv       storage[2];
    struct dj_test_metadata metadata;
    int                     a = 1;
    int                     b = 2;
    int                     c = 3;

    D_TEST_REQUIRE(d_internal_tests_test_object_ready(&metadata, storage, 2));

    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)10,
                                       &a) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)20,
                                       &b) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_test_metadata_count(&metadata) == 2u);

#if D_CFG_TEST_METADATA_REPLACE
    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)10,
                                       &c) == D_TEST_OBJECT_REPLACED);
    D_TEST_REQUIRE(d_test_metadata_count(&metadata) == 2u);
    D_TEST_REQUIRE(d_test_metadata_row(&metadata, 0)->key ==
                   (dj_test_key_id)10);
    D_TEST_REQUIRE(d_test_metadata_get(&metadata, (dj_test_key_id)10) == &c);
#endif  // D_CFG_TEST_METADATA_REPLACE

    // full: a new key does not fit
    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)30,
                                       &c) == D_TEST_OBJECT_FULL);
    D_TEST_REQUIRE(d_test_metadata_count(&metadata) == 2u);
    D_TEST_REQUIRE(!d_test_metadata_contains(&metadata, (dj_test_key_id)30));

    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       D_TEST_NO_KEY,
                                       &a) == D_TEST_OBJECT_INVALID);
    D_TEST_REQUIRE(d_test_metadata_set(NULL,
                                       (dj_test_key_id)10,
                                       &a) == D_TEST_OBJECT_INVALID);

    return true;
}

/*
d_tests_test_object_metadata_get
  A value, or MISS; and a key with a null value is present.
  Tests the following:
  - a key's value is the pointer it was given
  - an absent key and D_TEST_NO_KEY give MISS, and are not contained
  - a key whose value is NULL gives NULL too, and is contained, which is how
    the two are told apart
*/
bool
d_tests_test_object_metadata_get(void)
{
    struct dj_test_kv       storage[3];
    struct dj_test_metadata metadata;
    int                     a = 1;

    D_TEST_REQUIRE(d_internal_tests_test_object_ready(&metadata, storage, 3));
    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)1,
                                       &a) == D_TEST_OBJECT_OK);
    D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                       (dj_test_key_id)2,
                                       NULL) == D_TEST_OBJECT_OK);

    D_TEST_REQUIRE(d_test_metadata_get(&metadata, (dj_test_key_id)1) == &a);
    D_TEST_REQUIRE(d_test_metadata_contains(&metadata, (dj_test_key_id)1) == 1);

    D_TEST_REQUIRE(d_test_metadata_get(&metadata, (dj_test_key_id)7) ==
                   D_TEST_METADATA_MISS);
    D_TEST_REQUIRE(d_test_metadata_contains(&metadata, (dj_test_key_id)7) == 0);
    D_TEST_REQUIRE(d_test_metadata_get(&metadata, D_TEST_NO_KEY) ==
                   D_TEST_METADATA_MISS);
    D_TEST_REQUIRE(d_test_metadata_contains(&metadata, D_TEST_NO_KEY) == 0);

    D_TEST_REQUIRE(d_test_metadata_get(&metadata, (dj_test_key_id)2) == NULL);
    D_TEST_REQUIRE(d_test_metadata_contains(&metadata, (dj_test_key_id)2) == 1);

    return true;
}

/*
d_tests_test_object_metadata_rows
  Rows keep the order they were added in.
  Tests the following:
  - three keys come back by position in the order they were set, each with
    its value
  - a position past the last row gives NULL
*/
bool
d_tests_test_object_metadata_rows(void)
{
    struct dj_test_kv       storage[4];
    struct dj_test_metadata metadata;
    int                     values[3] = { 7, 8, 9 };
    const dj_test_key_id    keys[3]   =
        { (dj_test_key_id)30, (dj_test_key_id)10, (dj_test_key_id)20 };

    D_TEST_REQUIRE(d_internal_tests_test_object_ready(&metadata, storage, 4));

    for (size_t i = 0; i < 3; i++)
    {
        D_TEST_REQUIRE(d_test_metadata_set(&metadata,
                                           keys[i],
                                           &values[i]) == D_TEST_OBJECT_OK);
    }

    D_TEST_REQUIRE(d_test_metadata_count(&metadata) == 3u);

    for (size_t i = 0; i < 3; i++)
    {
        const struct dj_test_kv* const row = d_test_metadata_row(&metadata, i);

        D_TEST_REQUIRE(row != NULL);
        D_TEST_REQUIRE(row->key == keys[i]);
        D_TEST_REQUIRE(row->value == &values[i]);
    }

    D_TEST_REQUIRE(d_test_metadata_row(&metadata, 3) == NULL);

    return true;
}

/*
d_tests_test_object_metadata_null
  A node that was never given a container is the ordinary case.
  Tests the following:
  - a NULL container counts 0, contains nothing, gives MISS and no row
  - it refuses a set
*/
bool
d_tests_test_object_metadata_null(void)
{
    int a = 1;

    D_TEST_REQUIRE(d_test_metadata_count(NULL) == 0u);
    D_TEST_REQUIRE(d_test_metadata_contains(NULL, (dj_test_key_id)1) == 0);
    D_TEST_REQUIRE(d_test_metadata_get(NULL, (dj_test_key_id)1) ==
                   D_TEST_METADATA_MISS);
    D_TEST_REQUIRE(d_test_metadata_row(NULL, 0) == NULL);
    D_TEST_REQUIRE(d_test_metadata_set(NULL,
                                       (dj_test_key_id)1,
                                       &a) == D_TEST_OBJECT_INVALID);

    return true;
}
