/*******************************************************************************
* djinterp [container]                                            min_enum_map.c
*
*   Implementation of the dj_min_enum_map container - a minimal associative
* array mapping integer enum keys to arbitrary pointer values.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/map/min_enum_map.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.16
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/map/min_enum_map.h"  // corresponding header
// std
#include <stdlib.h>  // realloc, malloc, free
#include <string.h>  // memmove
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
#include "../../../../../inc/djinterp/c/memory/dmemory.h"  // d_memcpy_s


//==============================================================================
// 1.  INTERNAL HELPER FUNCTIONS
//==============================================================================

/**
 * @brief Finds the index of an entry with the given key using binary search.
 *
 * @param[in] _map  pointer to the enum map
 * @param[in] _key  the key to search for
 * @return The index of the entry if found, or -1 if not found.
 */
D_STATIC
ssize_t
d_internal_min_enum_map_find_index(
    const struct dj_min_enum_map* _map,
    int                           _key
)
{
    if ( (!_map)           ||
         (!_map->entries)  ||
         (_map->count == 0) )
    {
        return -1;
    }

    ssize_t high = (ssize_t)_map->count - 1;

    ssize_t low = 0;

    while (low <= high)
    {
        ssize_t mid     = low + (high - low) / 2;
        int     mid_key = _map->entries[mid].key;

        if (mid_key == _key)
        {
            return mid;
        }
        else if (mid_key < _key)
        {
            low = mid + 1;
        }
        else
        {
            high = mid - 1;
        }
    }

    return -1;
}

/**
 * @brief Finds the insertion position for a key to maintain sorted order.
 *
 * @param[in] _map  pointer to the enum map
 * @param[in] _key  the key to insert
 * @return The index where the key should be inserted.
 */
D_STATIC
size_t
d_internal_min_enum_map_find_insert_pos(
    const struct dj_min_enum_map* _map,
    int                           _key
)
{
    if ( (!_map)           ||
         (!_map->entries)  ||
         (_map->count == 0) )
    {
        return 0;
    }

    size_t high = _map->count;

    size_t low = 0;

    while (low < high)
    {
        size_t mid = low + (high - low) / 2;

        if (_map->entries[mid].key < _key)
        {
            low = mid + 1;
        }
        else
        {
            high = mid;
        }
    }

    return low;
}

/**
 * @brief Doubles the capacity of the map's entries array.
 *
 * @param[in,out] _map  pointer to the enum map
 * @return true if successful, false if allocation failed.
 */
D_STATIC
bool
d_internal_min_enum_map_grow(
    struct dj_min_enum_map* _map
)
{

    if (!_map)
    {
        return false;
    }

    size_t new_capacity = D_MIN_ENUM_MAP_DEFAULT_CAPACITY;

    size_t bytes = 0;

    // a doubled capacity or a size that wraps would shrink the entries
    if ( ( (_map->capacity != 0) &&
           (d_ckd_mul(&new_capacity,
                      _map->capacity,
                      2)) ) ||
         (d_ckd_mul(&bytes,
                    new_capacity,
                    sizeof(struct dj_enum_map_entry))) )
    {
        return false;
    }

    struct dj_enum_map_entry* new_entries = realloc(_map->entries,
                                                    bytes);

    if (!new_entries)
    {
        return false;
    }

    _map->entries  = new_entries;
    _map->capacity = new_capacity;

    return true;
}


//==============================================================================
// 2.  PUBLIC FUNCTIONS
//==============================================================================

/*
d_min_enum_map_new
  Allocates and initializes a new (empty) dj_min_enum_map.
*/
dj_container_status_t
d_min_enum_map_new(
    struct dj_min_enum_map** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out            = NULL;
    struct dj_min_enum_map* new_min_enum_map =
        malloc(sizeof(struct dj_min_enum_map));

    // ensure that memory allocation was successful
    if (!new_min_enum_map)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    new_min_enum_map->entries  = NULL;
    new_min_enum_map->count    = 0;
    new_min_enum_map->capacity = 0;

    *_out = new_min_enum_map;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_new_arr
  A newly allocated `dj_min_enum_map` holding the given entries, or the result
of the default creation function when the arguments are invalid; NULL if
allocation failed.
*/
dj_container_status_t
d_min_enum_map_new_arr(
    struct dj_enum_map_entry** _enum_map_entries,
    size_t                     _count,
    struct dj_min_enum_map**   _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // ensure that parameters are valid; if not use default creation function
    if ( (!_enum_map_entries) ||
         (_count == 0) )
    {
        return d_min_enum_map_new(_out);
    }

    struct dj_min_enum_map* new_min_enum_map = NULL;

    dj_container_status_t status = d_min_enum_map_new(&new_min_enum_map);

    // ensure that memory allocation of `struct dj_min_enum_map` was successful
    if (d_container_failed(status))
    {
        return status;
    }

    // seed through put, which keeps the entries sorted by key, grows them
    // with checked sizes and lets a later duplicate key replace an earlier one
    for (size_t i = 0; i < _count; ++i)
    {
        // a NULL slot in the source contributes nothing
        if (!_enum_map_entries[i])
        {
            continue;
        }

        status = d_min_enum_map_put(new_min_enum_map,
                                    _enum_map_entries[i]->key,
                                    _enum_map_entries[i]->value);

        if (d_container_failed(status))
        {
            d_min_enum_map_free(new_min_enum_map);

            return status;
        }
    }

    *_out = new_min_enum_map;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_new_copy
  A newly allocated `dj_min_enum_map` holding a copy of the source's entries, or
NULL if `_source` was NULL, the bytes needed do not fit in a size_t, or
allocation failed.
*/
dj_container_status_t
d_min_enum_map_new_copy(
    const struct dj_min_enum_map* _source,
    struct dj_min_enum_map**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // cannot copy a `dj_min_enum_map` that points to NULL
    if (!_source)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // an empty source copies to an empty map, with nothing to allocate
    if (_source->count == 0)
    {
        return d_min_enum_map_new(_out);
    }

    size_t entries_size = 0;

    // a size that wraps means a corrupt count: the source's entries could not
    // exist
    if (d_ckd_mul(&entries_size,
                  sizeof(struct dj_enum_map_entry),
                  _source->count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    struct dj_min_enum_map* new_min_enum_map =
        malloc(sizeof(struct dj_min_enum_map));

    // ensure that memory allocation of `dj_min_enum_map` was successful
    if (!new_min_enum_map)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    new_min_enum_map->entries = malloc(entries_size);

    //   ensure that memory allocation for `dj_enum_map_entry` array was
    // successful; d_memcpy_s returns 0 when it copies.
    if ( (!new_min_enum_map->entries) ||
         (d_memcpy_s(new_min_enum_map->entries,
                     entries_size,
                     _source->entries,
                     entries_size) != 0) )
    {
        free(new_min_enum_map->entries);
        free(new_min_enum_map);

        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    //   the capacity is what was allocated here, the source's count, not the
    // source's capacity: a put into spare room the copy does not have would
    // write past its entries
    new_min_enum_map->count    = _source->count;
    new_min_enum_map->capacity = _source->count;

    *_out = new_min_enum_map;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_clear
  Removes all entries from the map. After this operation, the map will be empty
but still valid for use.
*/
void
d_min_enum_map_clear(
    struct dj_min_enum_map* _map
)
{
    if (_map)
    {
        _map->count = 0;
    }

    return;
}

/**
 * @brief Merges two key-sorted entry arrays into _out, in key order.
 *
 * @note An entry whose key is in both takes its value from _source when
 *       _overwrite is true, and from _destination when it is false.
 *
 * @param[out] _out          receives the entries; room for both counts.
 * @param[in]  _destination  the first array, sorted by key.
 * @param[in]  _dst_count    its number of entries.
 * @param[in]  _source       the second array, sorted by key.
 * @param[in]  _src_count    its number of entries.
 * @param[in]  _overwrite    whether _source wins a shared key.
 * @return the number of entries written.
 */
static
size_t
d_internal_min_enum_map_merge_into(
    struct dj_enum_map_entry*       _out,
    const struct dj_enum_map_entry* _destination,
    size_t                          _dst_count,
    const struct dj_enum_map_entry* _source,
    size_t                          _src_count,
    bool                            _overwrite
)
{
    size_t dst_i = 0;
    size_t src_i = 0;
    size_t out_i = 0;

    while ( (dst_i < _dst_count) &&
            (src_i < _src_count) )
    {
        const int dst_key = _destination[dst_i].key;
        const int src_key = _source[src_i].key;

        if (dst_key < src_key)
        {
            _out[out_i++] = _destination[dst_i++];
        }
        else if (src_key < dst_key)
        {
            _out[out_i++] = _source[src_i++];
        }
        else
        {
            // same key: pick winner based on overwrite policy
            _out[out_i].key   = dst_key;
            _out[out_i].value = _overwrite
                ? _source[src_i].value
                : _destination[dst_i].value;

            out_i++;
            dst_i++;
            src_i++;
        }
    }

    // append remaining tails
    while (dst_i < _dst_count)
    {
        _out[out_i++] = _destination[dst_i++];
    }

    // gives static analysis false positive in MVC
    while (src_i < _src_count)
    {
        _out[out_i++] = _source[src_i++];
    }

    return out_i;
}

/*
d_min_enum_map_merge
  Merges all entries from _source into _destination.

  Both maps are assumed to be sorted by key (an invariant of this module).
Duplicate keys are resolved by _overwrite: when it is true, _source wins; when
it is false, _destination wins.

  Note: this function only moves pointer values; it does NOT free any replaced
values. If you need that, add a callback-based variant.
*/
dj_container_status_t
d_min_enum_map_merge(
    struct dj_min_enum_map*       _destination,
    const struct dj_min_enum_map* _source,
    bool                          _overwrite
)
{
    // if either of the following conditions is true: nothing to merge = done:
    // 1. both `_destination` and `_source` must point to different
    //    `dj_min_enum_map` addresses in memory,
    // 2. `_source` cannot NULL,
    // 3. `_source` cannot be non-NULL and empty.
    if ( (_destination == _source)  ||
         (!_source)                 ||
         (_source->count == 0) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // in order to merge, all of the following must be true:
    // 1. `_destination` must be non-NULL,
    // 2. `_source` must have non-NULL `entries` if it has a non-zero count,
    // 3. `_destination` must have non-NULL `entries` if it has a non-zero
    //    count.
    else if (!_destination)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // entries missing under a count: a broken map
    if ( ( (_source->count > 0) &&
           (!_source->entries) ) ||
         ( (_destination->count > 0) &&
           (!_destination->entries) ) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    size_t bytes     = 0;
    size_t max_count = 0;

    // a count or a size that wraps would write past a short allocation
    if ( (d_ckd_add(&max_count,
                    _destination->count,
                    _source->count)) ||
         (d_ckd_mul(&bytes,
                    max_count,
                    sizeof(struct dj_enum_map_entry))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    struct dj_enum_map_entry* new_entries = malloc(bytes);

    if (!new_entries)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    const size_t out_count =
        d_internal_min_enum_map_merge_into(new_entries,
                                           _destination->entries,
                                           _destination->count,
                                           _source->entries,
                                           _source->count,
                                           _overwrite);

    // commit (swap arrays)
    free(_destination->entries);

    _destination->entries  = new_entries;
    _destination->count    = out_count;
    _destination->capacity = max_count;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_put
  Inserts or updates a key-value pair in the map. If the key already exists, the
value is updated. New entries are inserted in sorted order by key.
*/
dj_container_status_t
d_min_enum_map_put(
    struct dj_min_enum_map* _map,
    int                     _key,
    void*                   _value
)
{

    if (!_map)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // check if key already exists
    ssize_t index = d_internal_min_enum_map_find_index(_map,
                                                       _key);

    if (index >= 0)
    {
        // update existing entry
        _map->entries[index].value = _value;

        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // ensure capacity for new entry
    if (_map->count >= _map->capacity)
    {
        if (!d_internal_min_enum_map_grow(_map))
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }
    }

    // find insertion position to maintain sorted order
    size_t insert_pos = d_internal_min_enum_map_find_insert_pos(_map,
                                                                _key);

    // shift entries to make room
    if (insert_pos < _map->count)
    {
        memmove(&_map->entries[insert_pos + 1],
                &_map->entries[insert_pos],
                (_map->count - insert_pos) * sizeof(struct dj_enum_map_entry));
    }

    _map->entries[insert_pos].key   = _key;
    _map->entries[insert_pos].value = _value;
    _map->count++;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_get
  Retrieves the value associated with a key.
*/
dj_container_status_t
d_min_enum_map_get(
    const struct dj_min_enum_map* _map,
    int                           _key,
    void**                        _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_map)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    ssize_t index = d_internal_min_enum_map_find_index(_map,
                                                       _key);

    if (index < 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = _map->entries[index].value;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_remove
  Removes an entry with the given key from the map.
*/
dj_container_status_t
d_min_enum_map_remove(
    struct dj_min_enum_map* _map,
    int                     _key
)
{

    if (!_map)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    ssize_t index = d_internal_min_enum_map_find_index(_map,
                                                       _key);

    if (index < 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // shift remaining entries to maintain sorted order
    if ((size_t)index < _map->count - 1)
    {
        memmove(&_map->entries[index],
                &_map->entries[index + 1],
                (_map->count - (size_t)index - 1) *
                sizeof(struct dj_enum_map_entry));
    }

    _map->count--;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_min_enum_map_contains
  Checks if the map contains an entry with the given key.
*/
dj_container_status_t
d_min_enum_map_contains(
    const struct dj_min_enum_map* _map,
    int                           _key
)
{
    if (!_map)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((d_internal_min_enum_map_find_index(_map,
                                                                     _key) >= 0)
                                 ? D_CONTAINER_STATUS_OK
                                 : D_CONTAINER_STATUS_NO);
}

/*
d_min_enum_map_count
  Returns the number of entries in the map.
*/
size_t
d_min_enum_map_count(
    const struct dj_min_enum_map* _map
)
{
    return (_map) ? _map->count : 0;
}

/*
d_min_enum_map_free
  Frees the space allocated to the dj_min_enum_map and its entries array.
*/
void
d_min_enum_map_free(
    struct dj_min_enum_map* _map
)
{
    if (_map)
    {
        free(_map->entries);
        free(_map);
    }

    return;
}
