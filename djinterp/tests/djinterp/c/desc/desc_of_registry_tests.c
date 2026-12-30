/*******************************************************************************
* djinterp [desc]                                       desc_of_registry_tests.c
*
*   The suite of the fixed registry of every type desc describes in its
* library (dj_desc_of_registry, desc/of/desc_registry.h), in DTest's C face:
* its rows in order; every type a module's layout rows name, and no other,
* found by its name in C and by its own; filesys's two names for its default
* width; and an object described by its type's name as by its type.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_registry_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // strcmp
// djinterp
#include "../../../../inc/djinterp/c/desc/of/container_desc.h"    // rows
#include "../../../../inc/djinterp/c/desc/of/db_desc.h"           // rows
#include "../../../../inc/djinterp/c/desc/of/db_vendor_desc.h"    // rows
#include "../../../../inc/djinterp/c/desc/of/desc_registry.h"     // the subject
#include "../../../../inc/djinterp/c/desc/of/filesys_desc.h"      // rows
#include "../../../../inc/djinterp/c/desc/of/mem_desc.h"          // rows
#include "../../../../inc/djinterp/c/desc/of/net_desc.h"          // rows
#include "../../../../inc/djinterp/c/desc/of/net_options_desc.h"  // rows
#include "../../../../inc/djinterp/c/desc/of/test_desc.h"         // rows
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint32_t


//==============================================================================
// 1.  HELPERS
//==============================================================================

// dj_internal_tests_of_layouts
//   constant: each module's layout rows, which name each type it describes.
static const fn_desc_of_layout dj_internal_tests_of_layouts[] =
{
    d_desc_of_mem_layout,
    d_desc_of_filesys_layout,
    d_desc_of_test_layout,
    d_desc_of_db_layout,
    d_desc_of_db_vendor_layout,
    d_desc_of_net_layout,
    d_desc_of_net_options_layout,
    d_desc_of_container_layout
};

// D_TESTS_OF_LAYOUTS
//   constant: how many there are.
#define D_TESTS_OF_LAYOUTS                                                     \
    ( sizeof(dj_internal_tests_of_layouts) /                                   \
      sizeof(dj_internal_tests_of_layouts[0]) )

/**
 * @brief Whether a laid-out type is a part of a described one, which its
 *        describer reads there and does not describe alone: an arena's
 *        region, a memory source's calls, a registry's name and an enum
 *        map's entry.
 *
 * @param[in] _name  the type's name in C.
 * @return 1 when it is; else 0.
 */
static
int
d_internal_tests_of_part(
    const char* _name
)
{
    static const char* const parts[] =
    {
        "dj_arena_region", "dj_enum_map_entry", "dj_mem_source_vtable",
        "dj_registry_lookup_entry"
    };

    // each part
    for (size_t index = 0u; index < (sizeof(parts) / sizeof(parts[0])); ++index)
    {
        if (strcmp(_name,
                   parts[index]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a module's layout rows give a type its size, as they do each
 *        type the module describes.
 *
 * @param[in] _name  the type's name in C.
 * @return 1 when one does; else 0.
 */
static
int
d_internal_tests_of_laid_out(
    const char* _name
)
{
    // each module
    for (size_t module = 0u; module < D_TESTS_OF_LAYOUTS; ++module)
    {
        const struct dj_desc_of_layout* rows  = NULL;
        const size_t                    count =
            dj_internal_tests_of_layouts[module](&rows);

        // each row that gives a size
        for (size_t row = 0u; row < count; ++row)
        {
            if ( (rows[row].field == NULL) &&
                 (strcmp(rows[row].type,
                         _name) == 0) )
            {
                return 1;
            }
        }
    }

    return 0;
}


//==============================================================================
// 2.  TESTS
//==============================================================================

/*
d_tests_desc_of_registry_rows
  The table itself.
  Tests the following:
  - its rows are in the order strcmp gives their names, each with a type, as
    a table a caller gives must be
  - it is fixed: no room, and no parent
*/
static
void
d_tests_desc_of_registry_rows(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry copy = { 0 };

    (void)d_test_suite_test(_suite,
                            "the library's rows are in order");
    D_TEST_CHECK(_suite,
                 d_desc_registry_init_table(&copy,
                                            dj_desc_of_registry.rows,
                                            dj_desc_of_registry.count) ==
                 (int)D_DESC_REGISTRY_DONE);
    D_TEST_CHECK(_suite,
                 ( (dj_desc_of_registry.room == NULL)    &&
                   (dj_desc_of_registry.capacity == 0u)  &&
                   (dj_desc_of_registry.parent == NULL) ));

    return;
}

/*
d_tests_desc_of_registry_every
  The table against the describers' layout rows.
  Tests the following:
  - every type a module lays out is found, by its name in C, but one that is
    a part of another
  - every row's type is one a module lays out, but filesys's two names for
    the default width
  - every type is found by its own name too, so no two have the same
*/
static
void
d_tests_desc_of_registry_every(
    struct dj_test_suite* _suite
)
{
    const char* missing = "";
    const char* extra   = "";
    const char* shared  = "";

    (void)d_test_suite_test(_suite,
                            "the library's rows are its described types");

    // each type each module lays out: has it a row?
    for (size_t module = 0u; module < D_TESTS_OF_LAYOUTS; ++module)
    {
        const struct dj_desc_of_layout* rows  = NULL;
        const size_t                    count =
            dj_internal_tests_of_layouts[module](&rows);

        for (size_t row = 0u; row < count; ++row)
        {
            if ( (rows[row].field == NULL)                        &&
                 (d_internal_tests_of_part(rows[row].type) == 0)  &&
                 (d_desc_registry_find(&dj_desc_of_registry,
                                       rows[row].type) == NULL) )
            {
                missing = rows[row].type;
            }
        }
    }

    // each row: is its type laid out, and its own name its alone?
    for (uint32_t row = 0u; row < dj_desc_of_registry.count; ++row)
    {
        const struct dj_desc_named* const each = &dj_desc_of_registry.rows[row];

        if ( (strcmp(each->name, "dj_stat_t") != 0)    &&
             (strcmp(each->name, "dj_dirent_t") != 0)  &&
             (d_internal_tests_of_laid_out(each->name) == 0) )
        {
            extra = each->name;
        }

        if (d_desc_registry_find(&dj_desc_of_registry,
                                 each->type->name) != each->type)
        {
            shared = each->name;
        }
    }

    D_TEST_CHECK_MSG(_suite,
                     "a described type without a row",
                     missing[0] == '\0',
                     missing);
    D_TEST_CHECK_MSG(_suite,
                     "a row no module describes",
                     extra[0] == '\0',
                     extra);
    D_TEST_CHECK_MSG(_suite,
                     "a type whose own name another has",
                     shared[0] == '\0',
                     shared);

    return;
}

/*
d_tests_desc_of_registry_named
  Names that find the library's types.
  Tests the following:
  - filesys's names for its default width find that width's descriptions
  - a program's registry finds them all once this one is its parent, or from
    the start where the build finds every type
  - an arena described by name is described as by its type
*/
static
void
d_tests_desc_of_registry_named(
    struct dj_test_suite* _suite
)
{
    struct dj_desc_registry* const own = d_desc_registry();

    (void)d_test_suite_test(_suite,
                            "the library's types are found by name");
#if D_INTERNAL_DESC_OF_FILESYS
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_find(&dj_desc_of_registry,
                                         "dj_stat_t") ==
                    D_DESC_OF(dj_stat_t)) &&
                   (d_desc_registry_find(&dj_desc_of_registry,
                                         "dj_dirent_t") ==
                    D_DESC_OF(dj_dirent_t)) ));
#endif  // D_INTERNAL_DESC_OF_FILESYS
#if ( (D_INTERNAL_DESC_REGISTRY) &&                                            \
      (D_INTERNAL_DESC_OF_MEMORY) )
    const struct dj_desc_registry* const above = own->parent;

    D_TEST_CHECK(_suite,
                 (d_desc_registry_find(own,
                                       "dj_arena") != NULL) ==
                 (D_INTERNAL_DESC_REGISTRY == 2));
    D_TEST_CHECK(_suite,
                 ( (d_desc_registry_set_parent(own,
                                               &dj_desc_of_registry) ==
                    (int)D_DESC_REGISTRY_DONE)  &&
                   (d_desc_registry_find(own,
                                         "dj_arena") ==
                    D_DESC_OF(dj_arena))        &&
                   (d_desc_registry_find(own,
                                         "arena") ==
                    D_DESC_OF(dj_arena)) ));
    (void)d_desc_registry_set_parent(own,
                                     above);
#else
    (void)own;
#endif  // D_INTERNAL_DESC_REGISTRY && D_INTERNAL_DESC_OF_MEMORY
#if D_INTERNAL_DESC_OF_MEMORY
    {
        struct dj_mem_block block     = { 0 };
        char                named[64] = { 0 };
        char                typed[64] = { 0 };

        block.size = 64u;
        (void)d_tests_of_say(d_desc_registry_find(&dj_desc_of_registry,
                                                  "dj_mem_block"),
                             &block,
                             D_DESC_RING_LINE,
                             named,
                             sizeof(named));
        (void)d_tests_of_say(D_DESC_OF(dj_mem_block),
                             &block,
                             D_DESC_RING_LINE,
                             typed,
                             sizeof(typed));
        D_TESTS_OF_SAYS(_suite,
                        "a block, by its type's name",
                        named,
                        typed);
    }
#endif  // D_INTERNAL_DESC_OF_MEMORY

    return;
}

/*
d_tests_desc_of_registry
  The suite's section for the library's fixed registry, in the module
d_tests_desc opened.
*/
void
d_tests_desc_of_registry(
    struct dj_test_suite* _suite
)
{
    (void)d_test_suite_block(_suite,
                             "desc_of_registry");

    d_tests_desc_of_registry_rows(_suite);
    d_tests_desc_of_registry_every(_suite);
    d_tests_desc_of_registry_named(_suite);

    return;
}
