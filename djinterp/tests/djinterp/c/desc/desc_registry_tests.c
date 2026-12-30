/*******************************************************************************
* djinterp [desc]                                          desc_registry_tests.c
*
*   The suite of desc's name registry (desc/of/desc_registry.h), in DTest's C
* face: the program's registry at the build's setting; registering, by the
* type and by the registry; the two names a type is found by; parents, fixed
* tables and the walk over every name; a run of random calls against a table
* searched the plain way; what a name nothing has may have meant; and
* describing by name, to a stream and to the standard error stream.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_registry_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/
#include "./desc_registry_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdio.h>   // FILE, fflush, fread, snprintf
#include <string.h>  // memset, strcmp, strlen
// djinterp
#include "../../../../inc/djinterp/c/desc/desc_machines.h"     // d_desc_write
#include "../../../../inc/djinterp/c/desc/of/desc_registry.h"  // the subject
#include "../../../../inc/djinterp/c/filesys/file_open.h"      // its streams
#include "../../../../inc/djinterp/c/util/ostream/ostream.h"   // a fixed stream
#if (D_INTERNAL_DESC_REGISTRY == 2)
    #include "../../../../inc/djinterp/c/desc/of/mem_desc.h"  // a library type
#endif
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  THE SUITE'S TYPES
//==============================================================================

// dj_tests_route
//   struct: a type of the suite's own: a route by its number of stops.
struct dj_tests_route
{
    uint32_t stops;
};

/**
 * @brief The route's one field: its stops.
 *
 * @param[in] _object  the route.
 * @param[in] _field   the field's index; there is one.
 * @return its value.
 */
static
struct dj_ostream_value
d_internal_tests_route_read(
    const void* _object,
    uint32_t    _field
)
{
    (void)_field;

    return d_ostream_value_ulong(
        ((const struct dj_tests_route*)_object)->stops);
}

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
static const struct dj_desc_op dj_internal_tests_route_noun[] =
{
    D_DESC_T("route"), D_DESC_END
};
static const struct dj_desc_op dj_internal_tests_route_with[] =
{
    D_DESC_F(0u), D_DESC_T(" stop"), D_DESC_PL, D_DESC_END
};
static const struct dj_desc_unit dj_internal_tests_route_units[] =
{
    D_DESC_UNIT(D_DESC_RING_NAME,
                D_DESC_LAYER_TYPE,
                D_DESC_SLOT_NOUN,
                0u,
                0u,
                dj_internal_tests_route_noun),
    D_DESC_UNIT(D_DESC_RING_LINE,
                D_DESC_LAYER_STATE,
                D_DESC_SLOT_WITH,
                0u,
                0u,
                dj_internal_tests_route_with)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_FACTS) )
static const struct dj_desc_field dj_internal_tests_route_fields[] =
{
    D_DESC_FIELD("stops",
                 "stops",
                 D_DESC_LAYER_STATE,
                 0u,
                 D_DESC_TRUTH_OBSERVED)
};
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_FACTS

// dj_desc_type_dj_tests_route
//   constant: the route's description.
static const struct dj_desc_type dj_desc_type_dj_tests_route =
{
    "tests_route",
    "route",
    D_DESC_UNITS_TABLE(dj_internal_tests_route_units),
    D_DESC_FIELDS_TABLE(dj_internal_tests_route_fields),
    NULL,
    d_internal_tests_route_read,
    NULL
};

// D_TESTS_REGISTRY_PLAIN
//   macro: a description with a name alone, for the tests that only find.
// A macro, so that it can stand in a static initialiser.
#define D_TESTS_REGISTRY_PLAIN(own_)                                           \
    { (own_), (own_), NULL, 0u, NULL, 0u, NULL, NULL, NULL }

// the names the tests find: a stop, two nodes whose own name is one, and a
// type without a name of its own
static const struct dj_desc_type dj_desc_type_dj_tests_stop =
    D_TESTS_REGISTRY_PLAIN("tests_stop");
static const struct dj_desc_type dj_desc_type_dj_tests_node =
    D_TESTS_REGISTRY_PLAIN("node");
static const struct dj_desc_type dj_desc_type_dj_tests_other_node =
    D_TESTS_REGISTRY_PLAIN("node");
static const struct dj_desc_type dj_desc_type_dj_tests_nameless =
    D_TESTS_REGISTRY_PLAIN(NULL);

// D_TESTS_REGISTRY_ROOM
//   constant: the rows a registry of the suite's own has room for.
#define D_TESTS_REGISTRY_ROOM  8u


//==============================================================================
// 2.  THE PROGRAM'S REGISTRY
//==============================================================================

/*
d_tests_desc_registry_program
  The program's registry, before and after the suite's types go into it.
  Tests the following:
  - it is there before the program runs, empty, with the room the build says
  - a type registers by its name in C, once; a second time says it was held
  - a name another type has is refused, and by another name it registers
  - a build without the registry does nothing, and finds nothing
  - one that finds every type has the library's above it, with no call
*/
static
void
d_tests_desc_registry_program(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry* const own = d_desc_registry();

    (void)d_test_suite_test(_suite,
                            "the program's registry");
    D_TEST_CHECK(_suite,
                 own != NULL);
    D_TEST_CHECK(_suite,
                 d_desc_registry() == own);
    D_TEST_CHECK(_suite,
                 own->count == 0u);

#if D_INTERNAL_DESC_REGISTRY
    D_TEST_CHECK(_suite,
                 own->capacity == (uint32_t)D_CFG_DESC_REGISTRY_TYPES);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_tests_route") == NULL);
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER(dj_tests_route) ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER(dj_tests_route) ==
                 (int)D_DESC_REGISTRY_HELD);
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER_AS("dj_tests_route",
                                    dj_tests_stop) ==
                 (int)D_DESC_REGISTRY_TAKEN);
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER_AS("game.stop",
                                    dj_tests_stop) ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 own->count == 2u);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_tests_route") ==
                 D_DESC_OF(dj_tests_route));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "game.stop") ==
                 D_DESC_OF(dj_tests_stop));
#else
    D_TEST_CHECK(_suite,
                 own->capacity == 0u);
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER(dj_tests_route) ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER_AS("game.stop",
                                    dj_tests_stop) ==
                 (int)D_DESC_REGISTRY_DONE);
    // a type no unit of the program describes: nothing is named
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER(dj_tests_never_described) ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 d_desc_registry_add(own,
                                     "dj_tests_route",
                                     D_DESC_OF(dj_tests_route)) ==
                 (int)D_DESC_REGISTRY_FULL);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_tests_route") == NULL);
    D_TEST_CHECK(_suite,
                 d_desc_registry_next(own,
                                      NULL) == NULL);
#endif  // D_INTERNAL_DESC_REGISTRY

#if (D_INTERNAL_DESC_REGISTRY == 2)
    D_TEST_CHECK(_suite,
                 own->parent == &dj_desc_of_registry);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_arena") == D_DESC_OF(dj_arena));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "arena") == D_DESC_OF(dj_arena));
    // the program's own describer, in the library's place, and away again
    D_TEST_CHECK(_suite,
                 D_DESC_REGISTER_AS("dj_arena",
                                    dj_tests_stop) ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_arena") ==
                 D_DESC_OF(dj_tests_stop));
    D_TEST_CHECK(_suite,
                 d_desc_registry_remove(own,
                                        "dj_arena") ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_arena") == D_DESC_OF(dj_arena));
#else
    D_TEST_CHECK(_suite,
                 own->parent == NULL);
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(own,
                                      "dj_arena") == NULL);
#endif  // D_INTERNAL_DESC_REGISTRY == 2

    return;
}


//==============================================================================
// 3.  A REGISTRY OF THE CALLER'S
//==============================================================================

/*
d_tests_desc_registry_own
  A registry over the caller's array.
  Tests the following:
  - it is made over room, or over none, and refused a null one
  - names go in in any order, and are held in strcmp's
  - a null name takes the type's own; null arguments and empty names do not
  - a full registry refuses, and has room again once a name is taken out
  - a name taken out is no longer found, and the others still are
*/
static
void
d_tests_desc_registry_own(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry registry = { 0 };
    struct dj_desc_named    room[3];

    memset(room,
           0,
           sizeof(room));
    (void)d_test_suite_test(_suite,
                            "a registry of the caller's");
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init(NULL,
                                         room,
                                         3u) == (int)D_DESC_REGISTRY_INVALID) &&
                   (d_desc_registry_init(&registry,
                                         NULL,
                                         3u) == (int)D_DESC_REGISTRY_INVALID) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init(&registry,
                                         NULL,
                                         0u) == (int)D_DESC_REGISTRY_DONE) &&
                   (d_desc_registry_add(&registry,
                                        "a",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_FULL) ));
    D_TEST_CHECK(_suite,
                 d_desc_registry_init(&registry,
                                      room,
                                      3u) == (int)D_DESC_REGISTRY_DONE);

    // refused, and nothing held for it
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_add(NULL,
                                        "a",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_add(&registry,
                                        "a",
                                        NULL) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_add(&registry,
                                        "",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_add(&registry,
                                        NULL,
                                        D_DESC_OF(dj_tests_nameless)) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (registry.count == 0u) ));

    // out of order, one by its own name
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_add(&registry,
                                        "zebra",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_DONE)  &&
                   (d_desc_registry_add(&registry,
                                        NULL,
                                        D_DESC_OF(dj_tests_route)) ==
                    (int)D_DESC_REGISTRY_DONE)  &&
                   (d_desc_registry_add(&registry,
                                        "Zebra",
                                        D_DESC_OF(dj_tests_node)) ==
                    (int)D_DESC_REGISTRY_DONE) ));
    D_TEST_CHECK(_suite,
                 ( (registry.count == 3u)                               &&
                   (strcmp(registry.rows[0].name, "Zebra") == 0)        &&
                   (strcmp(registry.rows[1].name, "tests_route") == 0)  &&
                   (strcmp(registry.rows[2].name, "zebra") == 0) ));

    // full; a name held is said to be, before the room is asked about
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_add(&registry,
                                        "a",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_FULL)  &&
                   (d_desc_registry_add(&registry,
                                        "zebra",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_HELD)  &&
                   (d_desc_registry_add(&registry,
                                        "zebra",
                                        D_DESC_OF(dj_tests_node)) ==
                    (int)D_DESC_REGISTRY_TAKEN) ));

    // out, and room again
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_remove(&registry,
                                           "tests_route") ==
                    (int)D_DESC_REGISTRY_DONE)     &&
                   (d_desc_registry_remove(&registry,
                                           "tests_route") ==
                    (int)D_DESC_REGISTRY_ABSENT)   &&
                   (d_desc_registry_remove(&registry,
                                           NULL) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_remove(NULL,
                                           "zebra") ==
                    (int)D_DESC_REGISTRY_INVALID) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find(&registry,
                                         "tests_route") == NULL)  &&
                   (d_desc_registry_find(&registry,
                                         "zebra") ==
                    D_DESC_OF(dj_tests_stop))                     &&
                   (d_desc_registry_find(&registry,
                                         "Zebra") ==
                    D_DESC_OF(dj_tests_node)) ));
    D_TEST_CHECK(_suite,
                 d_desc_registry_add(&registry,
                                     "a",
                                     D_DESC_OF(dj_tests_stop)) ==
                 (int)D_DESC_REGISTRY_DONE);

    return;
}

/*
d_tests_desc_registry_names
  The two names that find a type.
  Tests the following:
  - the name it is registered by, before any type's own
  - a type's own name, where one type of the registry has it, however many
    names that type has
  - neither of two types with one own name
  - a counted name, which is its bytes and no more
*/
static
void
d_tests_desc_registry_names(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry registry = { 0 };
    struct dj_desc_named    room[D_TESTS_REGISTRY_ROOM];

    memset(room,
           0,
           sizeof(room));
    (void)d_test_suite_test(_suite,
                            "the names a type is found by");
    (void)d_desc_registry_init(&registry,
                               room,
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_add(&registry,
                              "dj_tests_node",
                              D_DESC_OF(dj_tests_node));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find(&registry,
                                         "dj_tests_node") ==
                    D_DESC_OF(dj_tests_node)) &&
                   (d_desc_registry_find(&registry,
                                         "node") ==
                    D_DESC_OF(dj_tests_node)) ));

    // the type once more, by a second name: still one type
    (void)d_desc_registry_add(&registry,
                              "alias",
                              D_DESC_OF(dj_tests_node));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&registry,
                                      "node") == D_DESC_OF(dj_tests_node));

    // another of the same own name, and one with none: neither is meant
    (void)d_desc_registry_add(&registry,
                              "dj_tests_nameless",
                              D_DESC_OF(dj_tests_nameless));
    (void)d_desc_registry_add(&registry,
                              "dj_tests_other_node",
                              D_DESC_OF(dj_tests_other_node));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find(&registry,
                                         "node") == NULL) &&
                   (d_desc_registry_find(&registry,
                                         "dj_tests_other_node") ==
                    D_DESC_OF(dj_tests_other_node)) ));

    // a third registered by the name itself: that one
    (void)d_desc_registry_add(&registry,
                              "node",
                              D_DESC_OF(dj_tests_stop));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&registry,
                                      "node") == D_DESC_OF(dj_tests_stop));

    // counted: the bytes given, whatever follows them
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find_text(&registry,
                                              "node(3)",
                                              4u) ==
                    D_DESC_OF(dj_tests_stop))               &&
                   (d_desc_registry_find_text(&registry,
                                              "node(3)",
                                              5u) == NULL)  &&
                   (d_desc_registry_find_text(&registry,
                                              "node",
                                              3u) == NULL)  &&
                   (d_desc_registry_find_text(&registry,
                                              "node\0x",
                                              6u) == NULL)  &&
                   (d_desc_registry_find_text(&registry,
                                              "node",
                                              0u) == NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find(&registry,
                                         "") == NULL)      &&
                   (d_desc_registry_find(&registry,
                                         NULL) == NULL)    &&
                   (d_desc_registry_find(NULL,
                                         "node") == NULL)  &&
                   (d_desc_registry_find_text(&registry,
                                              NULL,
                                              4u) == NULL) ));

    return;
}

/*
d_tests_desc_registry_parents
  Registries above one another.
  Tests the following:
  - a name is found in the nearest that holds it, all the way up
  - a registered name above comes before a type's own name here
  - a type's own name is the nearest registry's that has one, or nobody's
    where that registry has two
  - a registry is never above itself, at any distance, and none is refused
*/
static
void
d_tests_desc_registry_parents(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry low  = { 0 };
    struct dj_desc_registry mid  = { 0 };
    struct dj_desc_registry high = { 0 };
    struct dj_desc_named    rooms[3][D_TESTS_REGISTRY_ROOM];

    memset(rooms,
           0,
           sizeof(rooms));
    (void)d_test_suite_test(_suite,
                            "a registry's parents");
    (void)d_desc_registry_init(&low,
                               rooms[0],
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_init(&mid,
                               rooms[1],
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_init(&high,
                               rooms[2],
                               D_TESTS_REGISTRY_ROOM);
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_set_parent(&low,
                                               &mid) ==
                    (int)D_DESC_REGISTRY_DONE) &&
                   (d_desc_registry_set_parent(&mid,
                                               &high) ==
                    (int)D_DESC_REGISTRY_DONE) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_set_parent(&high,
                                               &low) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_set_parent(&high,
                                               &high) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_set_parent(NULL,
                                               &low) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (high.parent == NULL) ));

    // one name, held above and then nearer
    (void)d_desc_registry_add(&high,
                              "dj_x",
                              D_DESC_OF(dj_tests_stop));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&low,
                                      "dj_x") == D_DESC_OF(dj_tests_stop));
    (void)d_desc_registry_add(&mid,
                              "dj_x",
                              D_DESC_OF(dj_tests_route));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find(&low,
                                         "dj_x") ==
                    D_DESC_OF(dj_tests_route)) &&
                   (d_desc_registry_find(&high,
                                         "dj_x") ==
                    D_DESC_OF(dj_tests_stop)) ));

    // a type's own name: the nearest registry with one decides
    (void)d_desc_registry_add(&high,
                              "dj_tests_node",
                              D_DESC_OF(dj_tests_node));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&low,
                                      "node") == D_DESC_OF(dj_tests_node));
    (void)d_desc_registry_add(&low,
                              "dj_tests_other_node",
                              D_DESC_OF(dj_tests_other_node));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&low,
                                      "node") ==
                 D_DESC_OF(dj_tests_other_node));
    (void)d_desc_registry_add(&low,
                              "dj_tests_node",
                              D_DESC_OF(dj_tests_node));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&low,
                                      "node") == NULL);

    // registered by that name above: that is what it means
    (void)d_desc_registry_add(&high,
                              "node",
                              D_DESC_OF(dj_tests_route));
    D_TEST_CHECK(_suite,
                 d_desc_registry_find(&low,
                                      "node") == D_DESC_OF(dj_tests_route));

    // no parent any more, whether taken away or made anew
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_set_parent(&low,
                                               NULL) ==
                    (int)D_DESC_REGISTRY_DONE) &&
                   (d_desc_registry_find(&low,
                                         "dj_x") == NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init(&mid,
                                         rooms[1],
                                         D_TESTS_REGISTRY_ROOM) ==
                    (int)D_DESC_REGISTRY_DONE)  &&
                   (mid.parent == NULL)         &&
                   (mid.count == 0u) ));

    return;
}

/*
d_tests_desc_registry_table
  A fixed registry over a constant table.
  Tests the following:
  - a table in order is taken, an empty one too, and its names are found
  - one out of order, with a name twice, or with an empty row is refused, and
    leaves the registry empty
  - nothing goes into a fixed registry or out of it
*/
static
void
d_tests_desc_registry_table(
    struct dj_test_suite* _suite
)
{
    static const struct dj_desc_named in_order[] =
    {
        { "dj_a",  D_DESC_OF(dj_tests_stop)  },
        { "dj_a2", D_DESC_OF(dj_tests_node)  },
        { "dj_b",  D_DESC_OF(dj_tests_route) }
    };
    static const struct dj_desc_named out_of_order[] =
    {
        { "dj_b", D_DESC_OF(dj_tests_route) },
        { "dj_a", D_DESC_OF(dj_tests_stop)  }
    };
    static const struct dj_desc_named twice[] =
    {
        { "dj_a", D_DESC_OF(dj_tests_stop) },
        { "dj_a", D_DESC_OF(dj_tests_node) }
    };
    static const struct dj_desc_named empty_row[] =
    {
        { "dj_a", D_DESC_OF(dj_tests_stop) },
        { "dj_b", NULL                     }
    };
    struct dj_desc_registry registry = { 0 };

    (void)d_test_suite_test(_suite,
                            "a fixed registry");
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init_table(&registry,
                                               in_order,
                                               3u) ==
                    (int)D_DESC_REGISTRY_DONE)  &&
                   (d_desc_registry_find(&registry,
                                         "dj_a") ==
                    D_DESC_OF(dj_tests_stop))   &&
                   (d_desc_registry_find(&registry,
                                         "dj_a2") ==
                    D_DESC_OF(dj_tests_node))   &&
                   (d_desc_registry_find(&registry,
                                         "dj_b") ==
                    D_DESC_OF(dj_tests_route)) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_add(&registry,
                                        "dj_c",
                                        D_DESC_OF(dj_tests_stop)) ==
                    (int)D_DESC_REGISTRY_FULL)     &&
                   (d_desc_registry_remove(&registry,
                                           "dj_a") ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (registry.count == 3u) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init_table(&registry,
                                               out_of_order,
                                               2u) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (registry.count == 0u)          &&
                   (d_desc_registry_find(&registry,
                                         "dj_a") == NULL) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init_table(&registry,
                                               twice,
                                               2u) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_init_table(&registry,
                                               empty_row,
                                               2u) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_init_table(&registry,
                                               NULL,
                                               1u) ==
                    (int)D_DESC_REGISTRY_INVALID)  &&
                   (d_desc_registry_init_table(NULL,
                                               in_order,
                                               3u) ==
                    (int)D_DESC_REGISTRY_INVALID) ));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_init_table(&registry,
                                               NULL,
                                               0u) ==
                    (int)D_DESC_REGISTRY_DONE) &&
                   (d_desc_registry_next(&registry,
                                         NULL) == NULL) ));

    return;
}

/*
d_tests_desc_registry_walk
  Every name of a registry and its parents.
  Tests the following:
  - each name once, in strcmp's order, whichever registry holds it
  - the nearest registry's row where two hold a name
  - the names a prefix begins come after the prefix
  - a walk goes on past a name taken out behind it
*/
static
void
d_tests_desc_registry_walk(
    struct dj_test_suite* _suite
)
{
    static const char* const expected[] = { "a", "db_a", "db_b", "dc", "e" };
    struct dj_desc_registry     low   = { 0 };
    struct dj_desc_registry     high  = { 0 };
    struct dj_desc_named        rooms[2][D_TESTS_REGISTRY_ROOM];
    const struct dj_desc_named* each  = NULL;
    size_t                      seen  = 0u;
    int                         right = 1;

    memset(rooms,
           0,
           sizeof(rooms));
    (void)d_test_suite_test(_suite,
                            "the walk over every name");
    (void)d_desc_registry_init(&low,
                               rooms[0],
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_init(&high,
                               rooms[1],
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_set_parent(&low,
                                     &high);
    (void)d_desc_registry_add(&low, "db_b", D_DESC_OF(dj_tests_route));
    (void)d_desc_registry_add(&low, "a", D_DESC_OF(dj_tests_stop));
    (void)d_desc_registry_add(&high, "e", D_DESC_OF(dj_tests_stop));
    (void)d_desc_registry_add(&high, "db_b", D_DESC_OF(dj_tests_stop));
    (void)d_desc_registry_add(&high, "db_a", D_DESC_OF(dj_tests_stop));
    (void)d_desc_registry_add(&high, "dc", D_DESC_OF(dj_tests_stop));

    // every name, against the list
    for (each = d_desc_registry_next(&low,
                                     NULL);
         ( (each != NULL) &&
           (seen < 5u) );
         each = d_desc_registry_next(&low,
                                     each->name))
    {
        right = ( (right != 0) &&
                  (strcmp(each->name,
                          expected[seen]) == 0) ) ? 1 : 0;
        ++seen;
    }

    D_TEST_CHECK(_suite,
                 ( (right != 0)  &&
                   (seen == 5u)  &&
                   (each == NULL) ));

    // the prefix's names, and the nearer row of the one held twice
    each = d_desc_registry_next(&low,
                                "db_");
    D_TEST_CHECK(_suite,
                 ( (each != NULL) &&
                   (strcmp(each->name,
                           "db_a") == 0) ));
    each = d_desc_registry_next(&low,
                                "db_a");
    D_TEST_CHECK(_suite,
                 ( (each != NULL) &&
                   (each->type == D_DESC_OF(dj_tests_route)) ));

    // the one it stands on, taken out: the walk goes on from its name
    (void)d_desc_registry_remove(&high,
                                 "db_a");
    each = d_desc_registry_next(&low,
                                "db_a");
    D_TEST_CHECK(_suite,
                 ( (each != NULL) &&
                   (strcmp(each->name,
                           "db_b") == 0) ));
    D_TEST_CHECK(_suite,
                 d_desc_registry_next(NULL,
                                      "a") == NULL);

    return;
}

// D_TESTS_REGISTRY_NAMES
//   constant: the names the random calls are made of.
#define D_TESTS_REGISTRY_NAMES  40u

/**
 * @brief The next of a run of numbers, the same in every run.
 *
 * @param[in,out] _state  the run's state.
 * @return a number below 65536.
 */
static
uint32_t
d_internal_tests_registry_random(
    uint32_t* _state
)
{
    *_state = (*_state * 1664525u) + 1013904223u;

    return *_state >> 16;
}

/**
 * @brief Whether a registry holds what a plain table of names says: each name
 *        found or not, and the walk over them in order.
 *
 * @param[in] _registry  the registry.
 * @param[in] _names     the names, in order.
 * @param[in] _held      what each finds; null for none.
 * @return 1 when it does; else 0.
 */
static
int
d_internal_tests_registry_agrees(
    const struct dj_desc_registry* _registry,
    char                           (*_names)[8],
    const struct dj_desc_type**    _held
)
{
    const struct dj_desc_named* each = d_desc_registry_next(_registry,
                                                            NULL);

    // each name: found where it is held, and next in the walk
    for (uint32_t index = 0u; index < D_TESTS_REGISTRY_NAMES; ++index)
    {
        if (d_desc_registry_find(_registry,
                                 _names[index]) != _held[index])
        {
            return 0;
        }

        // held: the walk stands on it
        if (_held[index] != NULL)
        {
            if ( (each == NULL) ||
                 (strcmp(each->name,
                         _names[index]) != 0) )
            {
                return 0;
            }

            each = d_desc_registry_next(_registry,
                                        each->name);
        }
    }

    return (each == NULL) ? 1 : 0;
}

/*
d_tests_desc_registry_random
  Four thousand calls, against a table searched the plain way.
  Tests the following:
  - each call says what the table says it should
  - after each fiftieth, every name is found or not, and walked, as the table
    has it
*/
static
void
d_tests_desc_registry_random(
    struct dj_test_suite* _suite
)
{
    static const struct dj_desc_type* const types[2] =
    {
        D_DESC_OF(dj_tests_stop), D_DESC_OF(dj_tests_route)
    };
    char                       names[D_TESTS_REGISTRY_NAMES][8];
    const struct dj_desc_type* held[D_TESTS_REGISTRY_NAMES] = { NULL };
    struct dj_desc_named       room[D_TESTS_REGISTRY_NAMES - 8u];
    struct dj_desc_registry    registry = { 0 };
    uint32_t                   count    = 0u;
    uint32_t                   state    = 20261228u;
    int                        right    = 1;

    memset(room,
           0,
           sizeof(room));

    // names in order that begin one another: "n", "n0", "n00", ...
    for (uint32_t index = 0u; index < D_TESTS_REGISTRY_NAMES; ++index)
    {
        (void)snprintf(names[index],
                       sizeof(names[index]),
                       ((index % 4u) == 0u)   ? "n%u"
                       : ((index % 4u) == 1u) ? "n%u0"
                       : ((index % 4u) == 2u) ? "n%u00"
                       : "n%u_",
                       (unsigned)(index / 4u));
    }

    (void)d_test_suite_test(_suite,
                            "random calls, against a plain table");
    (void)d_desc_registry_init(&registry,
                               room,
                               D_TESTS_REGISTRY_NAMES - 8u);

    // each call: a name goes in, as one type or the other, or comes out
    for (uint32_t call = 0u; ( (call < 4000u) &&
                               (right != 0) ); ++call)
    {
        const uint32_t at   = d_internal_tests_registry_random(&state) %
                              D_TESTS_REGISTRY_NAMES;
        const uint32_t kind = d_internal_tests_registry_random(&state) % 3u;

        // out
        if (kind == 2u)
        {
            right = (d_desc_registry_remove(&registry,
                                            names[at]) ==
                     ((held[at] != NULL)
                          ? (int)D_DESC_REGISTRY_DONE
                          : (int)D_DESC_REGISTRY_ABSENT)) ? 1 : 0;
            count    -= (held[at] != NULL) ? 1u : 0u;
            held[at]  = NULL;
        }
        else
        {
            const int expected =
                (held[at] == types[kind])  ? (int)D_DESC_REGISTRY_HELD
                : (held[at] != NULL)       ? (int)D_DESC_REGISTRY_TAKEN
                : (count ==
                   (D_TESTS_REGISTRY_NAMES - 8u))
                                           ? (int)D_DESC_REGISTRY_FULL
                : (int)D_DESC_REGISTRY_DONE;

            right = (d_desc_registry_add(&registry,
                                         names[at],
                                         types[kind]) == expected) ? 1 : 0;

            // in
            if (expected == (int)D_DESC_REGISTRY_DONE)
            {
                held[at] = types[kind];
                ++count;
            }
        }

        // all of it, now and then
        if ((call % 50u) == 49u)
        {
            right = ( (right != 0)               &&
                      (registry.count == count)  &&
                      (d_internal_tests_registry_agrees(&registry,
                                                        names,
                                                        held) != 0) ) ? 1 : 0;
        }
    }

    D_TEST_CHECK(_suite,
                 right != 0);

    return;
}


//==============================================================================
// 4.  DID YOU MEAN
//==============================================================================

/*
d_tests_desc_registry_suggest
  The name nearest one that finds nothing.
  Tests the following:
  - a letter wrong, missing, doubled or swapped, and the case
  - a type's own name, as well as the one it is registered by
  - nothing for a name far from every one, or a short one two letters off
  - the nearest of several, a parent's among them; of two as near, the
    nearer registry's
*/
static
void
d_tests_desc_registry_suggest(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry low  = { 0 };
    struct dj_desc_registry high = { 0 };
    struct dj_desc_named    rooms[2][D_TESTS_REGISTRY_ROOM];

    memset(rooms,
           0,
           sizeof(rooms));
    (void)d_test_suite_test(_suite,
                            "did you mean");
    (void)d_desc_registry_init(&low,
                               rooms[0],
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_init(&high,
                               rooms[1],
                               D_TESTS_REGISTRY_ROOM);
    (void)d_desc_registry_set_parent(&low,
                                     &high);
    D_TEST_CHECK(_suite,
                 d_desc_registry_suggest(&low,
                                         "dj_x",
                                         4u) == NULL);
    (void)d_desc_registry_add(&low,
                              "dj_tests_route",
                              D_DESC_OF(dj_tests_route));
    (void)d_desc_registry_add(&high,
                              "dj_tests_nameless",
                              D_DESC_OF(dj_tests_nameless));
    (void)d_desc_registry_add(&high,
                              "dj_tests_routes",
                              D_DESC_OF(dj_tests_stop));

    // each near "dj_tests_route"
    {
        static const char* const near_ones[] =
        {
            "dj_tests_rout", "dj_test_route", "dj_tests_roote",
            "dj_tests_rotue", "DJ_TESTS_ROUTE", "dj_tests_rroute"
        };
        int right = 1;

        for (size_t index = 0u; index < 6u; ++index)
        {
            const char* const meant =
                d_desc_registry_suggest(&low,
                                        near_ones[index],
                                        strlen(near_ones[index]));

            right = ( (right != 0)     &&
                      (meant != NULL)  &&
                      (strcmp(meant,
                              "dj_tests_route") == 0) ) ? 1 : 0;
        }

        D_TEST_CHECK(_suite,
                     right != 0);
    }

    // nearer the parent's, one of its rows' own names, and none at all
    {
        const char* const parents = d_desc_registry_suggest(&low,
                                                            "dj_tests_routes_",
                                                            16u);
        const char* const own     = d_desc_registry_suggest(&low,
                                                            "test_stop",
                                                            9u);

        D_TEST_CHECK(_suite,
                     ( (parents != NULL) &&
                       (strcmp(parents,
                               "dj_tests_routes") == 0) ));
        D_TEST_CHECK(_suite,
                     ( (own != NULL) &&
                       (strcmp(own,
                               "tests_stop") == 0) ));
    }

    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_suggest(&low,
                                            "dj_arena",
                                            8u) == NULL)  &&
                   (d_desc_registry_suggest(&low,
                                            NULL,
                                            4u) == NULL)  &&
                   (d_desc_registry_suggest(&low,
                                            "dj_tests_route",
                                            0u) == NULL)  &&
                   (d_desc_registry_suggest(NULL,
                                            "dj_tests_route",
                                            14u) == NULL) ));

    // two as near: the nearer registry's
    (void)d_desc_registry_add(&high,
                              "gate_a",
                              D_DESC_OF(dj_tests_nameless));
    (void)d_desc_registry_add(&low,
                              "gate_b",
                              D_DESC_OF(dj_tests_nameless));
    {
        const char* const nearer = d_desc_registry_suggest(&low,
                                                           "gate_c",
                                                           6u);

        D_TEST_CHECK(_suite,
                     ( (nearer != NULL) &&
                       (strcmp(nearer,
                               "gate_b") == 0) ));
    }

    // three letters: one wrong at most
    (void)d_desc_registry_add(&low,
                              "map",
                              D_DESC_OF(dj_tests_nameless));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_suggest(&low,
                                            "mop",
                                            3u) != NULL) &&
                   (d_desc_registry_suggest(&low,
                                            "mob",
                                            3u) == NULL) ));

    return;
}


//==============================================================================
// 5.  DESCRIBING BY NAME
//==============================================================================

/*
d_tests_desc_registry_write
  An object described by its type's name.
  Tests the following:
  - what is written is what d_desc_write writes, for each style
  - a name that finds none, and null arguments, write nothing
*/
static
void
d_tests_desc_registry_write(
    struct dj_test_suite* _suite
)
{
    static const uint32_t styles[] =
    {
        D_DESC_STYLE_UNITS, D_DESC_STYLE_FACTS, D_DESC_CHOICE_OPTION
    };
    const struct dj_tests_route route    = { 3u };
    struct dj_ostream           by_name  = { 0 };
    struct dj_ostream           by_type  = { 0 };
    struct dj_ostream_fixed     fixed[2];
    char                        named[256];
    char                        typed[256];
    int                         right    = 1;

    (void)d_test_suite_test(_suite,
                            "an object described by its type's name");

    // each style, both ways
    for (size_t index = 0u; index < 3u; ++index)
    {
        int a = 0;
        int b = 0;

        memset(named,
               0,
               sizeof(named));
        memset(typed,
               0,
               sizeof(typed));
        (void)d_ostream_init_fixed(&by_name,
                                   &fixed[0],
                                   named,
                                   sizeof(named),
                                   1);
        (void)d_ostream_init_fixed(&by_type,
                                   &fixed[1],
                                   typed,
                                   sizeof(typed),
                                   1);
        a = d_desc_write_named(&by_name,
                               "dj_tests_route",
                               &route,
                               styles[index]);
        b = d_desc_write(&by_type,
                         D_DESC_OF(dj_tests_route),
                         &route,
                         styles[index]);
        (void)d_ostream_close(&by_name);
        (void)d_ostream_close(&by_type);
#if D_INTERNAL_DESC_REGISTRY
        right = ( (right != 0)  &&
                  (a == b)      &&
                  (strcmp(named,
                          typed) == 0) ) ? 1 : 0;
#else
        (void)b;
        right = ( (right != 0)  &&
                  (a == -1)     &&
                  (named[0] == '\0') ) ? 1 : 0;
#endif  // D_INTERNAL_DESC_REGISTRY
    }

    D_TEST_CHECK_MSG(_suite,
                     "as d_desc_write writes it",
                     right != 0,
                     named);

    memset(named,
           0,
           sizeof(named));
    (void)d_ostream_init_fixed(&by_name,
                               &fixed[0],
                               named,
                               sizeof(named),
                               1);
    D_TEST_CHECK(_suite,
                 ( (d_desc_write_named(&by_name,
                                       "dj_tests_rout",
                                       &route,
                                       D_DESC_CHOICE_OPTION) == -1)  &&
                   (d_desc_write_named(&by_name,
                                       NULL,
                                       &route,
                                       D_DESC_CHOICE_OPTION) == -1)  &&
                   (d_desc_write_named(&by_name,
                                       "dj_tests_route",
                                       NULL,
                                       D_DESC_CHOICE_OPTION) == -1)  &&
                   (d_desc_write_named(NULL,
                                       "dj_tests_route",
                                       &route,
                                       D_DESC_CHOICE_OPTION) == -1) ));
    (void)d_ostream_close(&by_name);
    D_TEST_CHECK(_suite,
                 named[0] == '\0');

    return;
}

/*
d_tests_desc_registry_show
  What a debugger calls. The standard error stream is a file's from here to
the program's end, so this is the last test.
  Tests the following:
  - an object is described there, a line
  - a name that finds none says so, with the nearest; a null object too
  - a build without it writes nothing, and says -1
*/
static
void
d_tests_desc_registry_show(
    struct dj_test_suite* _suite
)
{
    static const char path[] = D_TEST_OUTPUT_DIR
                               "/desc_registry_tests_stderr.txt";
    const struct dj_tests_route route    = { 3u };
    struct dj_ostream           os       = { 0 };
    struct dj_ostream_fixed     fixed;
    char                        shown[1024];
    char                        expected[1024];
    size_t                      size     = 0u;
    FILE*                       file     = NULL;
    int                         results[4];

    memset(shown,
           0,
           sizeof(shown));
    memset(expected,
           0,
           sizeof(expected));
    (void)d_test_suite_test(_suite,
                            "an object shown to a debugger");
    D_TEST_CHECK(_suite,
                 d_file_reopen_stream(path,
                                      "wb",
                                      stderr) != NULL);
    results[0] = d_desc_show("dj_tests_route",
                             &route);
    results[1] = d_desc_show("dj_tests_rout",
                             &route);
    results[2] = d_desc_show("dj_tests_route",
                             NULL);
    results[3] = d_desc_show(NULL,
                             &route);
    (void)fflush(stderr);
    file = d_file_open_stream(path,
                              "rb");

    // the file, read back
    if (file != NULL)
    {
        size = fread(shown,
                     1u,
                     sizeof(shown) - 1u,
                     file);
        (void)d_file_close_stream(file);
    }

    shown[size] = '\0';

    // what it should hold: the description, then why each other had none
    (void)d_ostream_init_fixed(&os,
                               &fixed,
                               expected,
                               sizeof(expected),
                               1);
#if ( (D_INTERNAL_DESC_REGISTRY) &&                                            \
      (D_CFG_DESC_REGISTRY_SHOW) )
    D_TEST_CHECK(_suite,
                 ( (results[0] == d_desc_write(&os,
                                               D_DESC_OF(dj_tests_route),
                                               &route,
                                               D_DESC_CHOICE_OPTION))  &&
                   (results[1] == -1)                                  &&
                   (results[2] == -1)                                  &&
                   (results[3] == -1) ));
    (void)d_ostream_write_cstr(&os,
                               "nothing is registered by the name "
                               "\"dj_tests_rout\"; did you mean "
                               "\"dj_tests_route\"?\n"
                               "a null dj_tests_route\n"
                               "nothing is registered by the name \"\"\n");
#else
    D_TEST_CHECK(_suite,
                 ( (results[0] == -1)  &&
                   (results[1] == -1)  &&
                   (results[2] == -1)  &&
                   (results[3] == -1) ));
#endif  // D_INTERNAL_DESC_REGISTRY && D_CFG_DESC_REGISTRY_SHOW
    (void)d_ostream_close(&os);
    D_TEST_CHECK_MSG(_suite,
                     "what the stream was given",
                     strcmp(shown,
                            expected) == 0,
                     shown);

    return;
}

/*
d_tests_desc_registry
  The section: desc's module, the registry's block.
*/
void
d_tests_desc_registry(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_module(_suite,
                              "desc");
    (void)d_test_suite_block(_suite,
                             "desc_registry");

    d_tests_desc_registry_program(_suite);
    d_tests_desc_registry_own(_suite);
    d_tests_desc_registry_names(_suite);
    d_tests_desc_registry_parents(_suite);
    d_tests_desc_registry_table(_suite);
    d_tests_desc_registry_walk(_suite);
    d_tests_desc_registry_random(_suite);
    d_tests_desc_registry_suggest(_suite);
    d_tests_desc_registry_write(_suite);
    d_tests_desc_registry_show(_suite);

    return;
}
