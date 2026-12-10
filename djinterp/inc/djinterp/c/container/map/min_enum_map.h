/*******************************************************************************
* djinterp [c][container]                                         min_enum_map.h
*
*   A min-enum-map (minimal enum map) is a lightweight associative container
* optimized to consume minimal space and code complexity.
*   This module only supports basic operations: put, get, remove, contains,
* and clear. The map is always maintained in sorted order by key, enabling
* O(log n) lookups via binary search.
*
* HOW TO USE
* ----------
*   Include min_enum_map.h for a small map keyed by an enum: d_min_enum_map_new
* makes one from its entries, d_min_enum_map_get and _contains look a key up,
* and d_min_enum_map_merge joins two by a conflict flag.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no D_CFG_ knob changes it.
*
*
* path:      /inc/djinterp/c/container/map/min_enum_map.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.16
*                                                            revised: 2026.12.06
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  MIN ENUM MAP
    ------------
    1.  Macros
         1.  D_MIN_ENUM_MAP_DEFAULT_CAPACITY
         2.  dj_min_enum_map
    2.  Creation and initialization
    3.  Creation and initialization
         1.  d_min_enum_map_new
         2.  d_min_enum_map_new_arr
         3.  d_min_enum_map_new_copy
    4.  Element access
         1.  d_min_enum_map_get
    5.  Insertion and removal
         1.  d_min_enum_map_put
         2.  d_min_enum_map_remove
    6.  Search
         1.  d_min_enum_map_contains
    7.  Capacity and state queries
         1.  d_min_enum_map_count
    8.  Mutation and reordering
         1.  d_min_enum_map_clear
         2.  d_min_enum_map_merge
    9.  Destruction
         1.  d_min_enum_map_free
*/

#ifndef DJINTERP_C_CONTAINER_MAP_MIN_ENUM_MAP_H
#define DJINTERP_C_CONTAINER_MAP_MIN_ENUM_MAP_H 1

// std
#include <stdlib.h>  // size_t
#include <string.h>  // memmove (the source's)
// djinterp
#include "../../djinterp.h"        // framework root
#include "../../memory/dmemory.h"  // d_memcpy_s (the source's)
#include "../container.h"          // dj_merge_conflict_flag, dj_container_batch
#include "./enum_map_entry.h"      // dj_enum_map_entry
#include "../container_codes.h"    // dj_container_status_t


//==============================================================================
// 1.  MIN ENUM MAP
//==============================================================================


// 1.1    Macros
//------------------------------------------------------------------------------
// 1.1.1
// D_MIN_ENUM_MAP_DEFAULT_CAPACITY
//   constant: default initial capacity for a new minimal enum map.
#ifndef D_MIN_ENUM_MAP_DEFAULT_CAPACITY
    #define D_MIN_ENUM_MAP_DEFAULT_CAPACITY 8
#endif  // D_MIN_ENUM_MAP_DEFAULT_CAPACITY

// 1.1.2
// dj_min_enum_map
//   struct: a bare-bones associative container mapping integer keys to pointer
// values, optimized to consume minimal space.
struct dj_min_enum_map
{
    struct dj_enum_map_entry* entries;
    size_t                    count;
    size_t                    capacity;
};

// creation function

// 1.2    Creation and initialization
//------------------------------------------------------------------------------

// 1.3    Creation and initialization
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Allocates and initializes a new (empty) dj_min_enum_map.
 *
 * @param[out] _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to a new, empty
 *         dj_min_enum_map; NULL_ARGUMENT if _out is NULL; NO_MEMORY if an
 *         allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_min_enum_map_new(
    struct dj_min_enum_map** _out
);

// 1.3.2
/**
 * @brief A newly allocated `dj_min_enum_map` holding the given entries, or the
 *        result of the default creation function when the arguments are
 *        invalid; NULL if allocation failed.
 *
 * @param[out] _enum_map_entries  array of entry pointers to seed the map with.
 * @param[in]  _count             the number of entries at `_enum_map_entries`.
 * @param[out] _out               receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new dj_min_enum_map
 *         holding the given entries; NULL_ARGUMENT if _out is NULL; NO_MEMORY
 *         if an allocation fails. On a failure, *_out is NULL.
 */
dj_container_status_t
d_min_enum_map_new_arr(
    struct dj_enum_map_entry** _enum_map_entries,
    size_t                     _count,
    struct dj_min_enum_map**   _out
);

// 1.3.3
/**
 * @brief A newly allocated `dj_min_enum_map` holding a copy of the source's
 *        entries, or NULL if `_source` was NULL, the bytes needed do not fit in
 *        a size_t, or allocation failed.
 *
 * @param[in]  _source  the map to copy; must not be NULL.
 * @param[out] _out     receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the new dj_min_enum_map
 *         holding a copy of the source's entries; NULL_ARGUMENT if _source or
 *         _out is NULL; NO_MEMORY if an allocation fails; OVERFLOW if a size
 *         computed from a count does not fit. On a failure, *_out is NULL.
 */
dj_container_status_t
d_min_enum_map_new_copy(
    const struct dj_min_enum_map* _source,
    struct dj_min_enum_map**      _out
);

// 1.4    Element access
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief Retrieves the value associated with a key.
 *
 * @param[in]  _map  pointer to the enum map.
 * @param[in]  _key  the key to look up.
 * @param[out] _out  receives the result; must not be NULL.
 * @return D_CONTAINER_STATUS_OK, with *_out pointing to the key's value; NO if
 *         not found; NULL_ARGUMENT if _map or _out is NULL. On a failure or NO,
 *         *_out is NULL.
 */
dj_container_status_t
d_min_enum_map_get(
    const struct dj_min_enum_map* _map,
    int                           _key,
    void**                        _out
);

// 1.5    Insertion and removal
//------------------------------------------------------------------------------
// 1.5.1
/**
 * @brief Inserts or updates a key-value pair in the map. If the key already
 *        exists, the value is updated. New entries are inserted in sorted order
 *        by key.
 *
 * @param[in,out] _map    pointer to the enum map.
 * @param[in]     _key    the key to insert/update.
 * @param[in,out] _value  the value to associate with the key.
 * @return D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT, or NO_MEMORY
 *         when the map cannot grow.
 */
dj_container_status_t
d_min_enum_map_put(
    struct dj_min_enum_map* _map,
    int                     _key,
    void*                   _value
);

// 1.5.2
/**
 * @brief Removes an entry with the given key from the map.
 *
 * @param[in,out] _map  pointer to the enum map.
 * @param[in]     _key  the key to remove.
 * @return D_CONTAINER_STATUS_OK if the entry was removed, false if not found;
 *         NULL_ARGUMENT if _map is NULL; INDEX_RANGE if an index or a range is
 *         past the end.
 */
dj_container_status_t
d_min_enum_map_remove(
    struct dj_min_enum_map* _map,
    int                     _key
);

// 1.6    Search
//------------------------------------------------------------------------------
// 1.6.1
/**
 * @brief Checks if the map contains an entry with the given key.
 *
 * @param[in] _map  pointer to the enum map.
 * @param[in] _key  the key to search for.
 * @return D_CONTAINER_STATUS_OK if the key exists in the map, false otherwise;
 *         NO if not; NULL_ARGUMENT if _map is NULL.
 */
dj_container_status_t
d_min_enum_map_contains(
    const struct dj_min_enum_map* _map,
    int                           _key
);

// 1.7    Capacity and state queries
//------------------------------------------------------------------------------
// 1.7.1
/**
 * @brief Returns the number of entries in the map.
 *
 * @param[in] _map  pointer to the enum map.
 * @return The number of entries, or 0 if map is NULL.
 */
size_t
d_min_enum_map_count(
    const struct dj_min_enum_map* _map
);

// 1.8    Mutation and reordering
//------------------------------------------------------------------------------
// 1.8.1
/**
 * @brief Removes all entries from the map. After this operation, the map will
 *        be empty but still valid for use.
 *
 * @param[in,out] _map  the map to be cleared.
 */
void
d_min_enum_map_clear(
    struct dj_min_enum_map* _map
);

// 1.8.2
/**
 * @brief Merges all entries from _source into _destination.
 *
 * @note Both maps are assumed to be sorted by key (an invariant of this
 *       module). Duplicate keys are resolved by _overwrite: - if _overwrite ==
 *       true => _source wins - if _overwrite == false => _destination wins
 *
 * @note Note: this function only moves pointer values; it does NOT free any
 *       replaced values. If you need that, add a callback-based variant.
 *
 * @param[in,out] _destination  destination map to be modified.
 * @param[in]     _source       source map (not modified).
 * @param[in]     _overwrite    conflict policy when keys exist in both maps.
 * @return D_CONTAINER_STATUS_OK; NULL_ARGUMENT if _destination is NULL;
 *         INVALID_ARGUMENT if a map's entries are missing under its count;
 *         NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
 *         count does not fit.
 */
dj_container_status_t
d_min_enum_map_merge(
    struct dj_min_enum_map*       _destination,
    const struct dj_min_enum_map* _source,
    bool                          _overwrite
);

// 1.9    Destruction
//------------------------------------------------------------------------------
// 1.9.1
/**
 * @brief Frees the space allocated to the dj_min_enum_map and its entries
 *        array.
 *
 * @param[in,out] _map  the dj_min_enum_map being freed.
 */
void
d_min_enum_map_free(
    struct dj_min_enum_map* _map
);

#endif  // DJINTERP_C_CONTAINER_MAP_MIN_ENUM_MAP_H
