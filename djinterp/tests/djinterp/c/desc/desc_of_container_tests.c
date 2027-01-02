/*******************************************************************************
* djinterp [desc]                                      desc_of_container_tests.c
*
*   The suite of desc's describers of the containers' types
* (desc/of/container_desc.h), in DTest's C face: a registry, over real ones
* that its own functions made, an enum map and a pointer vector; their prose
* at each ring, their facts, and the names and keys they hold.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_container_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // snprintf
#include <stdlib.h>  // free
#include <string.h>  // strstr
// djinterp
#include "../../../../inc/djinterp/c/desc/of/container_desc.h"  // describers
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // int32_t, uint32_t

#if D_INTERNAL_DESC_OF_CONTAINER


//==============================================================================
// 1.  HELPERS
//==============================================================================

// dj_tests_container_row
//   struct: a registry's row of the suite's own: its key first, as a
// registry's rows have it.
struct dj_tests_container_row
{
    const char* key;
    int32_t     number;
};

/**
 * @brief A row's destructor, for the registry that is told to use one.
 *
 * @param[in,out] _row  the row, left as it is.
 */
static
void
d_internal_tests_container_row_free(
    void* _row
)
{
    (void)_row;

    return;
}

/**
 * @brief Checks an object's prose at a ring, in a build that has it all.
 *
 * @param[in,out] _suite     the suite.
 * @param[in]     _name      the check's name.
 * @param[in]     _type      the type's description.
 * @param[in]     _object    the object.
 * @param[in]     _ring      the ring.
 * @param[in]     _expected  the prose.
 */
static
void
d_internal_tests_container_says(
    struct dj_test_suite*      _suite,
    const char*                _name,
    const struct dj_desc_type* _type,
    const void*                _object,
    uint32_t                   _ring,
    const char*                _expected
)
{
#if D_TESTS_OF_FULL_BUILD
    char text[512] = { 0 };

    (void)d_tests_of_say(_type,
                         _object,
                         _ring,
                         text,
                         sizeof(text));
    D_TESTS_OF_SAYS(_suite,
                    _name,
                    text,
                    _expected);
#else
    (void)_suite;
    (void)_name;
    (void)_type;
    (void)_object;
    (void)_ring;
    (void)_expected;
#endif

    return;
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_desc_of_container_layout
  The containers' records against their types.
  Tests the following:
  - each type against its record, and the describers' build against this
    program's, as d_tests_of_layout does
*/
static
void
d_tests_desc_of_container_layout(
    struct dj_test_suite* _suite
)
{
    const struct dj_desc_of_layout* rows  = NULL;
    size_t                          count =
        d_desc_of_container_layout_here(&rows);
    size_t                          index = count;
    int                             agree = d_desc_of_container_agrees(&index);

    d_tests_of_layout(_suite,
                      "the containers'",
                      D_INTERNAL_DESC_OF_CONTAINER,
                      rows,
                      count,
                      agree,
                      index);

    return;
}

/*
d_tests_desc_of_container_registry
  A registry that its own functions made and changed.
  Tests the following:
  - empty, then with rows, its line counts them; its sentence adds its
    names, aliases among them, and its room
  - its facts are its counts and its flags
  - its names are a list, in the order it searches them, each with its
    row's index, an alias with its key's
  - where the sink allows one level, the names are left out, which is no
    stop
  - frozen, it says so first; its flags are remarks in detail
*/
static
void
d_tests_desc_of_container_registry(
    struct dj_test_suite* _suite
)
{
    static const struct dj_tests_container_row rows[3] =
    {
        { "zebra", 1 }, { "apple", 2 }, { "mango", 3 }
    };
    struct dj_registry*     registry = NULL;
    struct dj_tests_of_keep keep     = { 0 };

    (void)d_test_suite_test(_suite,
                            "a registry");
    D_TEST_CHECK(_suite,
                 d_container_code(d_registry_new_with_capacity(
                     sizeof(struct dj_tests_container_row),
                     64u,
                     &registry)) == D_CONTAINER_STATUS_OK);

    // none was made: nothing to describe
    if (registry == NULL)
    {
        return;
    }

    d_internal_tests_container_says(_suite,
                                    "an empty registry",
                                    D_DESC_OF(dj_registry),
                                    registry,
                                    D_DESC_RING_SENTENCE,
                                    D_TESTS_OF_AN "empty registry with room "
                                    "for 64");

    // each row, then a second name for one
    for (size_t index = 0u; index < 3u; ++index)
    {
        D_TEST_CHECK(_suite,
                     d_container_code(d_registry_add(
                         registry,
                         &rows[index])) == D_CONTAINER_STATUS_OK);
    }

    D_TEST_CHECK(_suite,
                 d_container_code(d_registry_add_alias(
                     registry,
                     "mango",
                     "fruit")) == D_CONTAINER_STATUS_OK);
    d_internal_tests_container_says(_suite,
                                    "its line",
                                    D_DESC_OF(dj_registry),
                                    registry,
                                    D_DESC_RING_LINE,
                                    D_TESTS_OF_A "registry with 3 rows");
    d_internal_tests_container_says(_suite,
                                    "its sentence",
                                    D_DESC_OF(dj_registry),
                                    registry,
                                    D_DESC_RING_SENTENCE,
                                    D_TESTS_OF_A "registry with 3 rows, 4 "
                                    "names and room for 64");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_registry),
                                     registry,
                                     &keep) == 0)                        &&
                   (d_tests_of_is(&keep, "count", 0u, 3u))               &&
                   (d_tests_of_is(&keep, "capacity", 0u, 64u))           &&
                   (d_tests_of_is(&keep, "name_count", 0u, 4u))          &&
                   (registry->lookup_capacity > 4u)                      &&
                   (d_tests_of_is(&keep,
                                  "name_capacity",
                                  0u,
                                  (uint64_t)registry->lookup_capacity))  &&
                   (d_tests_of_is(&keep,
                                  "row_size",
                                  0u,
                                  sizeof(struct dj_tests_container_row)))
                                                                         &&
                   (d_tests_of_flag(&keep, "frozen", 0u))                &&
                   (d_tests_of_text(&keep, "batch", "default")) ));
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts_within(D_DESC_OF(dj_registry),
                                            registry,
                                            1u,
                                            &keep) == 0)         &&
                   (d_tests_of_is(&keep, "name_count", 0u, 4u))  &&
                   (keep.enters == 1u) ));
#if ( (D_TESTS_OF_FULL_BUILD) &&                                               \
      (D_TESTS_OF_JSON) )
    {
        char json[1024] = { 0 };

        (void)d_tests_of_json(D_DESC_OF(dj_registry),
                              registry,
                              json,
                              sizeof(json));
        D_TEST_CHECK_MSG(_suite,
                         "its names, in JSON",
                         strstr(json,
                                "\"names\":[{\"name\":\"apple\",\"row\":1},"
                                "{\"name\":\"fruit\",\"row\":2},"
                                "{\"name\":\"mango\",\"row\":2},"
                                "{\"name\":\"zebra\",\"row\":0}]") != NULL,
                         json);
    }
#endif

    // frozen, with every flag a remark speaks for
    d_registry_freeze(registry);
    registry->flags    |= (uint8_t)( (unsigned int)
                                         D_REGISTRY_FLAG_CASE_INSENSITIVE |
                                     (unsigned int)
                                         D_REGISTRY_FLAG_OWNS_ROWS        |
                                     (unsigned int)
                                         D_REGISTRY_FLAG_SORTED           |
                                     (unsigned int)
                                         D_REGISTRY_FLAG_BATCH_PARTIAL );
    registry->row_free  = d_internal_tests_container_row_free;
    registry->row_size  = 1u;
    d_internal_tests_container_says(_suite,
                                    "frozen, in detail",
                                    D_DESC_OF(dj_registry),
                                    registry,
                                    D_DESC_RING_DETAILED,
                                    D_TESTS_OF_A "frozen registry with 3 rows,"
                                    " 4 names and room for 64. A row takes 1 "
                                    "byte. Its names ignore case. Its rows are"
                                    " kept in key order. It frees what a row "
                                    "holds.");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_registry),
                                     registry,
                                     &keep) == 0)                &&
                   (d_tests_of_flag(&keep, "frozen", 1u))        &&
                   (d_tests_of_flag(&keep, "sorted", 1u))        &&
                   (d_tests_of_flag(&keep, "ignores_case", 1u))  &&
                   (d_tests_of_flag(&keep, "frees_rows", 1u))    &&
                   (d_tests_of_flag(&keep, "static_rows", 0u))   &&
                   (d_tests_of_text(&keep, "batch", "partial")) ));

    // both batch flags: the atomic one, as the batch calls read them; rows
    // that are its own, with nothing to free them by; and each other flag
    // alone
    registry->flags    = (uint8_t)( (unsigned int)
                                        D_REGISTRY_FLAG_OWNS_ROWS    |
                                    (unsigned int)
                                        D_REGISTRY_FLAG_BATCH_ATOMIC |
                                    (unsigned int)
                                        D_REGISTRY_FLAG_BATCH_PARTIAL );
    registry->row_free = NULL;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_registry),
                                     registry,
                                     &keep) == 0)               &&
                   (d_tests_of_flag(&keep, "frees_rows", 0u))   &&
                   (d_tests_of_flag(&keep, "sorted", 0u))       &&
                   (d_tests_of_flag(&keep, "static_rows", 0u))  &&
                   (d_tests_of_text(&keep, "batch", "atomic")) ));
    registry->flags    = (uint8_t)D_REGISTRY_FLAG_SORTED;
    registry->row_free = d_internal_tests_container_row_free;
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_registry),
                                     registry,
                                     &keep) == 0)                &&
                   (d_tests_of_flag(&keep, "frees_rows", 0u))    &&
                   (d_tests_of_flag(&keep, "ignores_case", 0u))  &&
                   (d_tests_of_flag(&keep, "sorted", 1u)) ));
    registry->flags    = (uint8_t)D_REGISTRY_FLAG_NONE;
    registry->row_free = NULL;
    registry->row_size = sizeof(struct dj_tests_container_row);
    d_registry_free(registry);

    return;
}

/*
d_tests_desc_of_container_static
  A static registry, before its lookup is built and after.
  Tests the following:
  - before, its sentence says that none of its rows has a name, and its
    names are an empty list
  - after, it has them, and is full, so says no room; in detail it says
    that its rows are static
*/
static
void
d_tests_desc_of_container_static(
    struct dj_test_suite* _suite
)
{
    D_REGISTRY_DEFINE(planets,
                      struct dj_tests_container_row,
                      { "venus", 2 },
                      { "earth", 3 });

    (void)d_test_suite_test(_suite,
                            "a static registry");
    d_internal_tests_container_says(_suite,
                                    "before its lookup is built",
                                    D_DESC_OF(dj_registry),
                                    &planets,
                                    D_DESC_RING_SENTENCE,
                                    D_TESTS_OF_A "registry with 2 rows. None "
                                    "of its rows has a name.");
#if ( (D_TESTS_OF_FULL_BUILD) &&                                               \
      (D_TESTS_OF_JSON) )
    {
        char json[1024] = { 0 };

        (void)d_tests_of_json(D_DESC_OF(dj_registry),
                              &planets,
                              json,
                              sizeof(json));
        D_TEST_CHECK_MSG(_suite,
                         "no names, in JSON",
                         strstr(json,
                                "\"names\":[]}") != NULL,
                         json);
    }
#endif
    (void)D_REGISTRY_INIT(&planets);
    d_internal_tests_container_says(_suite,
                                    "after",
                                    D_DESC_OF(dj_registry),
                                    &planets,
                                    D_DESC_RING_SENTENCE,
                                    D_TESTS_OF_A "registry with 2 rows and 2 "
                                    "names");
    planets.row_size = 24u;
    d_internal_tests_container_says(_suite,
                                    "after, in detail",
                                    D_DESC_OF(dj_registry),
                                    &planets,
                                    D_DESC_RING_DETAILED,
                                    D_TESTS_OF_A "registry with 2 rows and 2 "
                                    "names. A row takes 24 bytes. Its rows are"
                                    " static.");
#if (!D_TESTS_OF_FULL_BUILD)
    (void)d_test_suite_skip(_suite,
                            "its words are not all built");
#endif

    return;
}

/*
d_tests_desc_of_container_enum_map
  An enum map that its own functions made.
  Tests the following:
  - its line, empty, of one entry and of several, and its room
  - its keys are a list, a negative one among them, in the map's order
*/
static
void
d_tests_desc_of_container_enum_map(
    struct dj_test_suite* _suite
)
{
    struct dj_min_enum_map* map  = NULL;
    struct dj_tests_of_keep keep = { 0 };
    int                     held = 0;

    (void)d_test_suite_test(_suite,
                            "an enum map");
    D_TEST_CHECK(_suite,
                 d_container_code(d_min_enum_map_new(&map)) ==
                     D_CONTAINER_STATUS_OK);

    // none was made: nothing to describe
    if (map == NULL)
    {
        return;
    }

    d_internal_tests_container_says(_suite,
                                    "an empty map",
                                    D_DESC_OF(dj_min_enum_map),
                                    map,
                                    D_DESC_RING_LINE,
                                    D_TESTS_OF_AN "empty enum map");
    (void)d_min_enum_map_put(map,
                             7,
                             &held);
    d_internal_tests_container_says(_suite,
                                    "one entry",
                                    D_DESC_OF(dj_min_enum_map),
                                    map,
                                    D_DESC_RING_LINE,
                                    D_TESTS_OF_AN "enum map with 1 entry");
    (void)d_min_enum_map_put(map,
                             -2,
                             &held);
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_min_enum_map),
                                     map,
                                     &keep) == 0)           &&
                   (d_tests_of_is(&keep, "count", 0u, 2u))  &&
                   (d_tests_of_is(&keep,
                                  "capacity",
                                  0u,
                                  (uint64_t)map->capacity)) ));
#if ( (D_TESTS_OF_FULL_BUILD) &&                                               \
      (D_TESTS_OF_JSON) )
    {
        char json[512]     = { 0 };
        char expected[512] = { 0 };

        (void)d_tests_of_json(D_DESC_OF(dj_min_enum_map),
                              map,
                              json,
                              sizeof(json));
        (void)snprintf(expected,
                       sizeof(expected),
                       "\"keys\":[%ld,%ld]}",
                       (long)map->entries[0].key,
                       (long)map->entries[1].key);
        D_TEST_CHECK_MSG(_suite,
                         "its keys, in JSON",
                         strstr(json,
                                expected) != NULL,
                         json);
    }
#endif
    free(map->entries);
    free(map);

    return;
}

/*
d_tests_desc_of_container_ptr_vector
  A pointer vector.
  Tests the following:
  - its line and its sentence, empty, with room, and full
  - its facts, and no contents: an address says nothing
*/
static
void
d_tests_desc_of_container_ptr_vector(
    struct dj_test_suite* _suite
)
{
    void*                   elements[4] = { NULL, NULL, NULL, NULL };
    struct dj_ptr_vector    vector      = { 0 };
    struct dj_tests_of_keep keep        = { 0 };

    (void)d_test_suite_test(_suite,
                            "a pointer vector");
    d_internal_tests_container_says(_suite,
                                    "nothing at all",
                                    D_DESC_OF(dj_ptr_vector),
                                    &vector,
                                    D_DESC_RING_DETAILED,
                                    D_TESTS_OF_AN "empty pointer vector");
    vector.elements = elements;
    vector.capacity = 4u;
    vector.count    = 1u;
    d_internal_tests_container_says(_suite,
                                    "with room",
                                    D_DESC_OF(dj_ptr_vector),
                                    &vector,
                                    D_DESC_RING_SENTENCE,
                                    D_TESTS_OF_A "pointer vector with 1 "
                                    "pointer and room for 4");
    vector.count = 4u;
    d_internal_tests_container_says(_suite,
                                    "full",
                                    D_DESC_OF(dj_ptr_vector),
                                    &vector,
                                    D_DESC_RING_SENTENCE,
                                    D_TESTS_OF_A "pointer vector with 4 "
                                    "pointers");
    D_TESTS_FACT(_suite,
                 ( (d_tests_of_facts(D_DESC_OF(dj_ptr_vector),
                                     &vector,
                                     &keep) == 0)              &&
                   (d_tests_of_is(&keep, "count", 0u, 4u))     &&
                   (d_tests_of_is(&keep, "capacity", 0u, 4u))  &&
                   (keep.enters == 0u) ));

    return;
}

/*
d_tests_desc_of_container_declare
  The containers' types declared to desc.
  Tests the following:
  - each type's name is an identifier, so it declares to desc
*/
static
void
d_tests_desc_of_container_declare(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_test(_suite,
                            "each type declares by its name");
    D_TEST_CHECK(_suite,
                 ( (d_desc_declare(D_DESC_OF(dj_registry)) == 0)      &&
                   (d_desc_declare(D_DESC_OF(dj_min_enum_map)) == 0)  &&
                   (d_desc_declare(D_DESC_OF(dj_ptr_vector)) == 0) ));

    return;
}

#endif  // D_INTERNAL_DESC_OF_CONTAINER

/*
d_tests_desc_of_container
  The suite's section for the containers' describers, in the module
d_tests_desc opened.
*/
void
d_tests_desc_of_container(
    struct dj_test_suite* _suite
)
{
#if D_INTERNAL_DESC_OF_CONTAINER
    (void)d_test_suite_block(_suite,
                             "container_desc");

    d_tests_desc_of_container_layout(_suite);
    d_tests_desc_of_container_registry(_suite);
    d_tests_desc_of_container_static(_suite);
    d_tests_desc_of_container_enum_map(_suite);
    d_tests_desc_of_container_ptr_vector(_suite);
    d_tests_desc_of_container_declare(_suite);
#else
    (void)_suite;
#endif

    return;
}
