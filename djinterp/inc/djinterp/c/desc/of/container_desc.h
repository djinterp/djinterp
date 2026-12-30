/*******************************************************************************
* djinterp [desc]                                               container_desc.h
*
*   desc's describers of the containers' types: the registry (struct
* dj_registry), a table of a program's own rows found by name; the enum map
* (dj_min_enum_map); and the pointer vector (dj_ptr_vector). Each is a struct
* dj_desc_type, so d_desc_units_say writes it in prose and d_desc_facts as
* facts. They are desc's, in djinterp_c_desc_of: a container includes nothing
* of desc, and a program that describes none of these links none of this.
*   Each describer reads the container's fields and calls none of its
* functions, so the library needs the containers' headers and none of their
* units. What a container holds, as far as it can be told, is its contents: a
* registry's names, each with its row, and an enum map's keys. A row, a value
* and a pointer are the program's, of a type a container does not know, and
* are not described. None of these containers holds a lock, so describe one
* where nothing is changing it. The fields each describer reads are recorded
* beside it (section 2), and the layout rows check the records against the
* types and the library's build against the caller's (desc_of.h).
*
* HOW TO USE
* ----------
*   d_desc_units_say(D_DESC_OF(dj_registry), &registry, ring, layers, 0, put,
* context) writes a registry in prose: "a frozen registry with 3 rows";
* d_desc_facts(D_DESC_OF(dj_min_enum_map), &map, sink) gives a map's count,
* room and keys as facts.
*
* OPTIONS
* -------
*   desc's own: desc.ring, desc.layers and the rest; desc.registry.ring and its
* kin, once d_desc_declare has declared the type.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_CONTAINER (cfg_desc_of.h); desc's knobs.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/desc/of/container_desc.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.29
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DESCRIPTIONS
    ------------
    1.  By name or key
         1.  dj_desc_type_dj_registry
         2.  dj_desc_type_dj_min_enum_map
    2.  In a row
         1.  dj_desc_type_dj_ptr_vector
2.  RECORDS
    -------
3.  LAYOUT
    ------
*/

#ifndef DJINTERP_C_DESC_OF_CONTAINER_DESC_H
#define DJINTERP_C_DESC_OF_CONTAINER_DESC_H 1

// std
#include <stddef.h>  // NULL, size_t
// djinterp
#include "./desc_of.h"                          // the layout row, the knobs
#include "../../container/map/min_enum_map.h"   // the enum map
#include "../../container/registry/registry.h"  // the registry
#include "../../container/vector/ptr_vector.h"  // the pointer vector


D_EXTERN_C_BEGIN

#if D_INTERNAL_DESC_OF_CONTAINER


//==============================================================================
// 1.  DESCRIPTIONS
//==============================================================================

// 1.1    By name or key
//------------------------------------------------------------------------------
// 1.1.1
// dj_desc_type_dj_registry
//   constant: a table of rows found by name: "a registry with 3 rows", "a
// frozen, empty registry", and in the sentence its names and its room, "with 3
// rows, 5 names and room for 8 rows". Its facts: count, capacity, row_size,
// name_count, name_capacity, frozen, sorted, ignores_case, static_rows,
// frees_rows and batch ("atomic", "partial", or "default", which the build
// decides); and its names, a list, each with its row's index.
extern const struct dj_desc_type dj_desc_type_dj_registry;

// 1.1.2
// dj_desc_type_dj_min_enum_map
//   constant: a map of an enum's values to pointers: "an enum map with 3
// entries", "an empty enum map". Its facts: count and capacity; and its keys,
// a list, in the map's order.
extern const struct dj_desc_type dj_desc_type_dj_min_enum_map;

// 1.2    In a row
//------------------------------------------------------------------------------
// 1.2.1
// dj_desc_type_dj_ptr_vector
//   constant: a vector of pointers: "a pointer vector with 3 pointers", "an
// empty pointer vector". Its facts: count and capacity.
extern const struct dj_desc_type dj_desc_type_dj_ptr_vector;


//==============================================================================
// 2.  RECORDS
//==============================================================================
// each described type as its describer knows it, as db's are (db_desc.h):
// the type's fields, in its order. Of a registry's rows and a vector's
// elements nothing is read; of a registry's row_free, whether it is set.

// dj_container_desc_registry_record
//   struct: struct dj_registry as its describer knows it, the fields it
// reads, in its order.
struct dj_container_desc_registry_record
{
    void*                            rows;
    size_t                           row_size;
    size_t                           count;
    size_t                           capacity;
    struct dj_registry_lookup_entry* lookup;
    size_t                           lookup_count;
    size_t                           lookup_capacity;
    uint8_t                          flags;
    fn_registry_row_free             row_free;
};

// dj_container_desc_registry_name_record
//   struct: struct dj_registry_lookup_entry, a registry's name, as the
// registry's describer knows it, the fields it reads, in its order.
struct dj_container_desc_registry_name_record
{
    const char* key;
    size_t      row_index;
};

// dj_container_desc_enum_map_record
//   struct: struct dj_min_enum_map as its describer knows it, the fields it
// reads, in its order.
struct dj_container_desc_enum_map_record
{
    struct dj_enum_map_entry* entries;
    size_t                    count;
    size_t                    capacity;
};

// dj_container_desc_enum_map_entry_record
//   struct: struct dj_enum_map_entry, an enum map's entry, as the map's
// describer knows it, in its order. Its value is not read.
struct dj_container_desc_enum_map_entry_record
{
    int32_t key;
    void*   value;
};

// dj_container_desc_ptr_vector_record
//   struct: struct dj_ptr_vector as its describer knows it, the fields it
// reads, in its order.
struct dj_container_desc_ptr_vector_record
{
    size_t count;
    void** elements;
    size_t capacity;
};

#endif  // D_INTERNAL_DESC_OF_CONTAINER


//==============================================================================
// 3.  LAYOUT
//==============================================================================

// D_CONTAINER_DESC_ROW
//   macro: the layout row of one field of a described type, by the type's
// tag and its record's.
// A macro, so that it can stand in a static table's initialiser.
#define D_CONTAINER_DESC_ROW(type_, record_, field_)                           \
    D_DESC_OF_LAYOUT_FIELD(type_,                                              \
                           dj_container_desc_ ## record_ ## _record,           \
                           field_)

/**
 * @brief The containers' layout rows as the caller is built: each described
 *        type's size, and the offset and width of each field its describer
 *        reads, as recorded and as the type has them.
 *
 * @param[out] _rows  set to the rows, static; null when the containers'
 *                    describers are not built. May be null.
 * @return the rows' count; 0 when the containers' describers are not built.
 */
D_INLINE
size_t
d_desc_of_container_layout_here(
    const struct dj_desc_of_layout** _rows
)
{
#if D_INTERNAL_DESC_OF_CONTAINER
    static const struct dj_desc_of_layout rows[] =
    {
        D_DESC_OF_LAYOUT_SIZE(dj_registry,
                              dj_container_desc_registry_record),
        D_CONTAINER_DESC_ROW(dj_registry, registry, row_size),
        D_CONTAINER_DESC_ROW(dj_registry, registry, count),
        D_CONTAINER_DESC_ROW(dj_registry, registry, capacity),
        D_CONTAINER_DESC_ROW(dj_registry, registry, lookup),
        D_CONTAINER_DESC_ROW(dj_registry, registry, lookup_count),
        D_CONTAINER_DESC_ROW(dj_registry, registry, lookup_capacity),
        D_CONTAINER_DESC_ROW(dj_registry, registry, flags),
        D_CONTAINER_DESC_ROW(dj_registry, registry, row_free),
        D_DESC_OF_LAYOUT_SIZE(dj_registry_lookup_entry,
                              dj_container_desc_registry_name_record),
        D_CONTAINER_DESC_ROW(dj_registry_lookup_entry, registry_name, key),
        D_CONTAINER_DESC_ROW(dj_registry_lookup_entry,
                             registry_name,
                             row_index),
        D_DESC_OF_LAYOUT_SIZE(dj_min_enum_map,
                              dj_container_desc_enum_map_record),
        D_CONTAINER_DESC_ROW(dj_min_enum_map, enum_map, entries),
        D_CONTAINER_DESC_ROW(dj_min_enum_map, enum_map, count),
        D_CONTAINER_DESC_ROW(dj_min_enum_map, enum_map, capacity),
        D_DESC_OF_LAYOUT_SIZE(dj_enum_map_entry,
                              dj_container_desc_enum_map_entry_record),
        D_CONTAINER_DESC_ROW(dj_enum_map_entry, enum_map_entry, key),
        D_DESC_OF_LAYOUT_SIZE(dj_ptr_vector,
                              dj_container_desc_ptr_vector_record),
        D_CONTAINER_DESC_ROW(dj_ptr_vector, ptr_vector, count),
        D_CONTAINER_DESC_ROW(dj_ptr_vector, ptr_vector, capacity)
    };

    // the rows, where asked
    if (_rows != NULL)
    {
        *_rows = rows;
    }

    return sizeof(rows) / sizeof(rows[0]);
#else
    // no rows in this build
    if (_rows != NULL)
    {
        *_rows = NULL;
    }

    return 0u;
#endif
}

#undef D_CONTAINER_DESC_ROW

/**
 * @brief The containers' layout rows as the library was built.
 *
 * @param[out] _rows  as d_desc_of_container_layout_here.
 * @return as d_desc_of_container_layout_here.
 */
size_t
d_desc_of_container_layout(
    const struct dj_desc_of_layout** _rows
);

/**
 * @brief Whether the library lays the containers' described types out as the
 *        caller does, as far as their describers read.
 *
 * @param[out] _index  set to the first row the two differ in; may be null.
 * @return 1 when they agree, or neither has the containers' describers; else
 *         0.
 */
D_INLINE
int
d_desc_of_container_agrees(
    size_t* _index
)
{
    const struct dj_desc_of_layout* built = NULL;
    const struct dj_desc_of_layout* here  = NULL;
    size_t built_count = d_desc_of_container_layout(&built);
    size_t here_count  = d_desc_of_container_layout_here(&here);

    return d_desc_of_agree(built,
                           built_count,
                           here,
                           here_count,
                           _index);
}

D_EXTERN_C_END


#endif  // DJINTERP_C_DESC_OF_CONTAINER_DESC_H
