/*******************************************************************************
* djinterp [desc]                                       desc_of_registry_tests.c
*
*   The suite of the fixed registry of every type desc describes in its
* library (dj_desc_of_registry, desc/of/desc_registry.h), in DTest's C face:
* its rows in order; every type a module's layout rows name, and no other,
* found by its name in C and by its own; filesys's two names for its default
* width; an object described by its type's name as by its type; and an empty
* object of every type, described to its end.
*
*
* requires:  C17
* path:      /tests/djinterp/c/desc/desc_of_registry_tests.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "./desc_of_tests.h"  // corresponding header

// std
#include <stddef.h>  // NULL, size_t
#include <stdlib.h>  // calloc, free
#include <string.h>  // memcpy, memset, strcmp, strrchr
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
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // SIZE_MAX, uint32_t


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
 * @brief The size a module's layout rows give a type, as they do each type the
 *        module describes.
 *
 * @param[in] _name  the type's name in C.
 * @return its size in bytes; 0 when none does.
 */
static
size_t
d_internal_tests_of_size(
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
                return rows[row].actual;
            }
        }
    }

    return 0u;
}

/**
 * @brief Whether a text is one JSON object to its end: its first brace is
 *        closed by its last character, and each other, outside a string,
 *        between them.
 *
 * @param[in] _text  the text.
 * @return 1 when it is; else 0.
 */
static
int
d_internal_tests_of_closed(
    const char* _text
)
{
    size_t depth  = 0u;
    int    quoted = 0;

    if (_text[0] != '{')
    {
        return 0;
    }

    // each character, up to the one that closes the first
    for (size_t index = 0u; _text[index] != '\0'; ++index)
    {
        const char at = _text[index];

        // a string's own: only its escapes and its end matter
        if (quoted != 0)
        {
            if ( (at == '\\') &&
                 (_text[index + 1u] != '\0') )
            {
                ++index;
            }
            else if (at == '"')
            {
                quoted = 0;
            }

            continue;
        }

        if (at == '"')
        {
            quoted = 1;
        }
        else if ( (at == '{') ||
                  (at == '[') )
        {
            ++depth;
        }
        else if ( (at == '}') ||
                  (at == ']') )
        {
            --depth;

            // the first one's end is the text's
            if (depth == 0u)
            {
                return (_text[index + 1u] == '\0') ? 1 : 0;
            }
        }
    }

    return 0;
}

/**
 * @brief Whether an object is described to its end, in prose in each ring and
 *        as JSON, by what the build has of the two.
 *
 * @param[in] _type    the type's description.
 * @param[in] _object  the object.
 * @return 1 when it is; else 0.
 */
static
int
d_internal_tests_of_described(
    const struct dj_desc_type* _type,
    const void*                _object
)
{
    static char text[16384];

#if ( (D_CFG_DESC_ENABLED) &&                                                  \
      (D_CFG_DESC_UNITS) )
    // each ring
    for (uint32_t ring = 0u; ring <= (uint32_t)D_CFG_DESC_RING_MAX; ++ring)
    {
        memset(text,
               0,
               sizeof(text));

        if ( (d_tests_of_say(_type,
                             _object,
                             ring,
                             text,
                             sizeof(text)) != 0) ||
             (text[0] == '\0') )
        {
            return 0;
        }
    }
#endif  // D_CFG_DESC_ENABLED && D_CFG_DESC_UNITS
#if D_TESTS_OF_JSON
    memset(text,
           0,
           sizeof(text));

    if ( (d_tests_of_json(_type,
                          _object,
                          text,
                          sizeof(text)) != 0) ||
         (d_internal_tests_of_closed(text) == 0) )
    {
        return 0;
    }
#endif  // D_TESTS_OF_JSON

    (void)_type;
    (void)_object;
    (void)text;

    return 1;
}

/**
 * @brief Whether a layout row's field may be set to any number, as a pointer
 *        may not: one narrower than a pointer, four bytes wide; or a size_t
 *        whose name's last word is a size's, as the library names them.
 *
 * @param[in] _row  the row.
 * @return 1 when it may; else 0.
 */
static
int
d_internal_tests_of_number(
    const struct dj_desc_of_layout* _row
)
{
    static const char* const words[] =
    {
        "capacity", "count", "size"
    };
    const char* word = NULL;

    // a type's own row
    if (_row->field == NULL)
    {
        return 0;
    }

    if ( (_row->actual_width == sizeof(uint32_t)) &&
         (_row->actual_width < sizeof(void*)) )
    {
        return 1;
    }

    // no size
    if (_row->actual_width != sizeof(size_t))
    {
        return 0;
    }

    word = strrchr(_row->field,
                   '_');
    word = (word != NULL) ? (word + 1) : _row->field;

    // each last word a size's name has
    for (size_t index = 0u; index < (sizeof(words) / sizeof(words[0])); ++index)
    {
        if (strcmp(word,
                   words[index]) == 0)
        {
            return 1;
        }
    }

    return 0;
}

/**
 * @brief Whether a type's object is described to its end with one of its
 *        numbers set and every other byte 0: a count with nothing behind it,
 *        or an enumerator of any number, named or not.
 *
 * @param[in]     _named   the type and its name in C.
 * @param[in,out] _object  the object, of _size bytes.
 * @param[in]     _size    the type's size.
 * @return the first field it is not for; null when there is none.
 */
static
const char*
d_internal_tests_of_half_empty(
    const struct dj_desc_named* _named,
    unsigned char*              _object,
    size_t                      _size
)
{
    static const size_t values[] =
    {
        1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 0x7FFFFFFFu,
        SIZE_MAX
    };

    // each module
    for (size_t module = 0u; module < D_TESTS_OF_LAYOUTS; ++module)
    {
        const struct dj_desc_of_layout* rows  = NULL;
        const size_t                    count =
            dj_internal_tests_of_layouts[module](&rows);

        // each of the type's numbers, at each value
        for (size_t row = 0u; row < count; ++row)
        {
            if ( (strcmp(rows[row].type,
                         _named->name) != 0) ||
                 (d_internal_tests_of_number(&rows[row]) == 0) )
            {
                continue;
            }

            for (size_t value = 0u;
                 value < (sizeof(values) / sizeof(values[0]));
                 ++value)
            {
                const uint32_t narrow = (uint32_t)values[value];

                memset(_object,
                       0,
                       _size);
                memcpy(_object + rows[row].actual,
                       (rows[row].actual_width == sizeof(narrow))
                           ? (const void*)&narrow
                           : (const void*)&values[value],
                       rows[row].actual_width);

                if (d_internal_tests_of_described(_named->type,
                                                  _object) == 0)
                {
                    return rows[row].field;
                }
            }
        }
    }

    return NULL;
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
             (d_internal_tests_of_size(each->name) == 0u) )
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
#elif (!D_INTERNAL_DESC_OF_FILESYS)
    (void)d_test_suite_skip(_suite,
                            "neither memory's nor filesys's are built");
#endif  // D_INTERNAL_DESC_OF_MEMORY

    return;
}

/*
d_tests_desc_of_registry_empty
  An empty object of every type the library describes: what a program has
before it fills one in, and what a debugger is shown then.
  Tests the following:
  - an object whose every byte is 0 is described to its end, in each ring and
    as one JSON object
  - so is one with a count set and nothing behind it, and one whose
    enumerator has no name
  - no describer reads past its object, which a build with a sanitizer sees:
    each object is an allocation of its own, of its type's size
*/
static
void
d_tests_desc_of_registry_empty(
    struct dj_test_suite* _suite
)
{
    const char* unmade = "";
    const char* empty  = "";
    const char* half   = "";
    const char* field  = "";

    (void)d_test_suite_test(_suite,
                            "an empty object of each type is described");

    // each type; filesys's two names for its default width have its rows
    for (uint32_t row = 0u; row < dj_desc_of_registry.count; ++row)
    {
        const struct dj_desc_named* const each = &dj_desc_of_registry.rows[row];
        const size_t   size   = d_internal_tests_of_size(each->name);
        unsigned char* object = NULL;
        const char*    wrong  = NULL;

        if (size == 0u)
        {
            continue;
        }

        object = (unsigned char*)calloc(1u,
                                        size);

        if (object == NULL)
        {
            unmade = each->name;

            continue;
        }

        if (d_internal_tests_of_described(each->type,
                                          object) == 0)
        {
            empty = each->name;
        }

        wrong = d_internal_tests_of_half_empty(each,
                                               object,
                                               size);

        if (wrong != NULL)
        {
            half  = each->name;
            field = wrong;
        }

        free(object);
    }

    D_TEST_CHECK_MSG(_suite,
                     "a type no object could be made of",
                     unmade[0] == '\0',
                     unmade);
    D_TEST_CHECK_MSG(_suite,
                     "a type whose empty object is not described",
                     empty[0] == '\0',
                     empty);
    D_TEST_CHECK_MSG(_suite,
                     "a type not described with one number set",
                     half[0] == '\0',
                     half);
    D_TEST_CHECK_MSG(_suite,
                     "the field",
                     field[0] == '\0',
                     field);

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
    d_tests_desc_of_registry_empty(_suite);

    return;
}
