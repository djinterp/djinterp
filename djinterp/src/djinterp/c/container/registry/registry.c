/*******************************************************************************
* djinterp [container]                                                registry.c
*
*   The dj_registry functions registry.h declares: rows of a user-defined
* struct kept in an array, with a sorted lookup array of every key and alias
* for binary search, rebuilt as rows and aliases change; iteration, capacity
* control, and freezing, after which the registry refuses changes.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/container/registry/registry.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.16
*                                                            revised: 2026.12.30
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/registry/registry.h"  // corresponding header
// std
#include <ctype.h>   // tolower
#include <stdlib.h>  // bsearch, realloc, malloc, qsort, free
#include <string.h>  // strcmp, memset, memcpy, memmove
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t


//==============================================================================
// 1.  INTERNAL HELPERS
//==============================================================================

/**
 * @brief Case-sensitive key comparison with NULL handling.
 *
 * @param[in] _a  first key string; may be NULL.
 * @param[in] _b  second key string; may be NULL.
 * @return Negative if _a < _b, 0 if equal, positive if _a > _b. NULL is ordered
 *         before any non-NULL string.
 */
D_STATIC
int
d_internal_registry_keycmp_case_sensitive(
    const char* _a,
    const char* _b
)
{
    if (_a == _b)
    {
        return 0;
    }

    if (!_a)
    {
        return -1;
    }

    if (!_b)
    {
        return 1;
    }

    return strcmp(_a,
                  _b);
}

/**
 * @brief Case-insensitive (ASCII) key comparison with NULL handling.
 *
 * @param[in] _a  first key string; may be NULL.
 * @param[in] _b  second key string; may be NULL.
 * @return Negative if _a < _b, 0 if equal, positive if _a > _b (ignoring case).
 *         NULL is ordered before any non-NULL string.
 */
D_STATIC
int
d_internal_registry_keycmp_nocase(
    const char* _a,
    const char* _b
)
{
    if (_a == _b)
    {
        return 0;
    }

    if (!_a)
    {
        return -1;
    }

    if (!_b)
    {
        return 1;
    }

    while ( (*(_a)) &&
            (*(_b)) )
    {
        unsigned char ca = (unsigned char)*_a++;
        unsigned char cb = (unsigned char)*_b++;

        ca = (unsigned char)tolower(ca);
        cb = (unsigned char)tolower(cb);

        if (ca != cb)
        {
            return (ca < cb) ? -1 : 1;
        }
    }

    if (*(_a) == *(_b))
    {
        return 0;
    }

    return (*_a)
        ? 1
        : -1;
}

/**
 * @brief Checks whether the registry has the FROZEN flag set.
 *
 * @param[in] _registry  the registry to check; may be NULL.
 * @return true if the registry is non-NULL and has the FROZEN flag set, false
 *         otherwise.
 */
D_STATIC_INLINE
bool
d_internal_registry_is_frozen(
    const struct dj_registry* _registry
)
{
    return ( (_registry) &&
             ((_registry->flags & D_REGISTRY_FLAG_FROZEN) != 0) );
}

/**
 * @brief Checks whether the registry has the STATIC_ROWS flag set.
 *
 * @param[in] _registry  the registry to check; may be NULL.
 * @return true if the registry is non-NULL and has the STATIC_ROWS flag set,
 *         false otherwise.
 */
D_STATIC_INLINE
bool
d_internal_registry_is_static(
    const struct dj_registry* _registry
)
{
    return ( (_registry) &&
             ((_registry->flags & D_REGISTRY_FLAG_STATIC_ROWS) != 0) );
}

/**
 * @brief Binary searches the sorted lookup array for an entry matching _key.
 *
 * @param[in] _registry  the registry to search; may be NULL.
 * @param[in] _key       the key to search for; may be NULL.
 * @return A pointer to the matching lookup entry, or NULL if the registry is
 *         invalid, the key is NULL, or no match is found.
 */
D_STATIC
struct dj_registry_lookup_entry*
d_internal_registry_find_lookup_entry(
    const struct dj_registry* _registry,
    const char*               _key
)
{
    if ( (!_registry)          ||
         (!_key)               ||
         (!_registry->lookup)  ||
         (!_registry->lookup_count) )
    {
        return NULL;
    }

    struct dj_registry_lookup_entry probe = {0};

    probe.key       = _key;
    probe.row_index = 0;

    fn_comparator comparator = ((_registry->flags &
                                 D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                                   ? d_registry_lookup_compare
                                   : d_registry_lookup_compare_nocase;

    return (struct dj_registry_lookup_entry*)bsearch(
        &probe,
        _registry->lookup,
        _registry->lookup_count,
        sizeof(struct dj_registry_lookup_entry),
        comparator);
}

/**
 * @brief Grows the row array to hold at least _needed rows, using the
 *        registry's growth factor.
 *
 * @param[in,out] _registry  the registry to grow.
 * @param[in]     _needed    the minimum required capacity.
 * @return `true` if capacity was already sufficient or growth succeeded;
 *         `false` if _registry is NULL, overflow was detected, or realloc
 *         failed.
 */
D_STATIC
bool
d_internal_registry_ensure_row_capacity(
    struct dj_registry* _registry,
    size_t              _needed
)
{

    if (!_registry)
    {
        return false;
    }

    if (_registry->capacity >= _needed)
    {
        return true;
    }

    size_t new_cap = (_registry->capacity == 0)
               ? D_REGISTRY_DEFAULT_CAPACITY
               : _registry->capacity;

    while (new_cap < _needed)
    {
        // a capacity that wraps would shrink the rows it grows
        if (d_ckd_mul(&new_cap,
                      new_cap,
                      D_REGISTRY_GROWTH_FACTOR))
        {
            return false;
        }
    }

    size_t bytes = 0;

    // a size that wraps would shrink the rows it grows
    if (d_ckd_mul(&bytes,
                  new_cap,
                  _registry->row_size))
    {
        return false;
    }

    void* new_rows = realloc(_registry->rows,
                             bytes);

    if (!new_rows)
    {
        return false;
    }

    _registry->rows     = new_rows;
    _registry->capacity = new_cap;

    return true;
}

/**
 * @brief Grows the lookup array to hold at least _needed entries, using the
 *        registry's growth factor.
 *
 * @param[in,out] _registry  the registry whose lookup array to grow; may be
 *                           NULL.
 * @param[in]     _needed    the minimum required lookup capacity.
 * @return `true` if capacity was already sufficient or growth succeeded;
 *         `false` if _registry is NULL, overflow was detected, or realloc
 *         failed.
 */
D_STATIC
bool
d_internal_registry_ensure_lookup_capacity(
    struct dj_registry* _registry,
    size_t              _needed
)
{

    if (!_registry)
    {
        return false;
    }

    if (_registry->lookup_capacity >= _needed)
    {
        return true;
    }

    size_t new_cap = (_registry->lookup_capacity == 0)
               ? D_REGISTRY_DEFAULT_CAPACITY
               : _registry->lookup_capacity;

    while (new_cap < _needed)
    {
        // a capacity that wraps would shrink the lookup it grows
        if (d_ckd_mul(&new_cap,
                      new_cap,
                      D_REGISTRY_GROWTH_FACTOR))
        {
            return false;
        }
    }

    size_t bytes = 0;

    // a size that wraps would shrink the lookup it grows
    if (d_ckd_mul(&bytes,
                  new_cap,
                  sizeof(struct dj_registry_lookup_entry)))
    {
        return false;
    }

    struct dj_registry_lookup_entry* new_lookup = realloc(_registry->lookup,
                                                          bytes);

    if (!new_lookup)
    {
        return false;
    }

    _registry->lookup          = new_lookup;
    _registry->lookup_capacity = new_cap;

    return true;
}

/**
 * @brief Returns a pointer to the row at the given index in the row array.
 *
 * @param[in] _registry  the registry containing the row array; may be NULL.
 * @param[in] _index     the zero-based row index.
 * @return A void pointer to the row, or NULL if the registry or its rows
 *         pointer is NULL.
 */
D_STATIC_INLINE
void*
d_internal_registry_row_ptr(
    const struct dj_registry* _registry,
    size_t                    _index
)
{
    return ( (_registry) &&
             (_registry->rows) )
        ? (void*)((char*)_registry->rows + (_index * _registry->row_size))
        : NULL;
}

/**
 * @brief Determines whether a lookup entry is a canonical key (i.e. its key
 *        string matches the key stored in the actual row) as opposed to an
 *        alias.
 *
 * @param[in] _registry  the registry whose rows and comparison mode apply.
 * @param[in] _e         the lookup entry to check; may be NULL.
 * @return true if the entry's key matches the row's key (under the registry's
 *         comparison mode), false otherwise.
 */
D_STATIC
bool
d_internal_registry_lookup_entry_is_canonical(
    const struct dj_registry*              _registry,
    const struct dj_registry_lookup_entry* _e
)
{

    if ( (!_registry)  ||
         (!_e)         ||
         (_e->row_index >= _registry->count) )
    {
        return false;
    }

    const char* row_key =
        D_REGISTRY_ROW_KEY(d_internal_registry_row_ptr(_registry,
                                                       _e->row_index));

    int eq = ( (_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                ? (d_internal_registry_keycmp_case_sensitive(_e->key,
                                                             row_key) == 0)
                : (d_internal_registry_keycmp_nocase(_e->key,
                                                     row_key) == 0);

    return eq;
}


//==============================================================================
// 2.  CONSTRUCTORS
//==============================================================================

/*
d_registry_new
  Allocates a new registry with the default initial capacity.
*/
dj_container_status_t
d_registry_new(
    size_t               _row_size,
    struct dj_registry** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    return d_registry_new_with_capacity(_row_size,
                                        D_REGISTRY_DEFAULT_CAPACITY,
                                        _out);
}

/*
d_registry_new_with_capacity
  Allocates a new registry with the specified initial capacity for both the row
array and the lookup array.
*/
dj_container_status_t
d_registry_new_with_capacity(
    size_t               _row_size,
    size_t               _capacity,
    struct dj_registry** _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_row_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    struct dj_registry* new_registry = malloc(sizeof(struct dj_registry));

    if (!new_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // zero-initialize all fields before setting known values; this
    // ensures rows/lookup are NULL (safe for realloc and free) and
    // count/capacity fields are 0 on all paths including early errors.
    memset(new_registry,
           0,
           sizeof(struct dj_registry));

    new_registry->row_size = _row_size;
    new_registry->flags    = (uint8_t)D_REGISTRY_FLAG_DEFAULT;

    if (_capacity > 0)
    {
        // pre-allocate row and lookup storage; a new registry is not
        // frozen, so the capacity helpers are called directly
        if ( (!d_internal_registry_ensure_row_capacity(new_registry,
                                                       _capacity)) ||
             (!d_internal_registry_ensure_lookup_capacity(new_registry,
                                                          _capacity)) )
        {
            d_registry_free(new_registry);

            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }
    }

    *_out = new_registry;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_new_copy
  Creates a deep copy of an existing registry. The STATIC_ROWS flag is cleared
on the copy; all other flags are preserved. Row data and lookup entries are
duplicated.
*/
dj_container_status_t
d_registry_new_copy(
    const struct dj_registry* _other,
    struct dj_registry**      _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_registry* new_registry = NULL;

    dj_container_status_t status =
        d_registry_new_with_capacity(_other->row_size,
                                     _other->count,
                                     &new_registry);
    if (d_container_failed(status))
    {
        return status;
    }

    new_registry->flags    = (uint8_t)(_other->flags
                                       & ~D_REGISTRY_FLAG_STATIC_ROWS);
    new_registry->row_free = _other->row_free;

    // copy row data
    if ( (_other->count > 0) &&
         (_other->rows) )
    {
        memcpy(new_registry->rows,
               _other->rows,
               (_other->count * _other->row_size) );

        new_registry->count = _other->count;
    }

    // copy lookup entries (includes aliases)
    if ( (_other->lookup_count > 0) &&
         (_other->lookup) )
    {
        // the copy is new, so not frozen: the helper is called directly
        if (!d_internal_registry_ensure_lookup_capacity(new_registry,
                                                        _other->lookup_count))
        {
            d_registry_free(new_registry);

            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        memcpy(new_registry->lookup,
               _other->lookup,
               _other->lookup_count
                   * sizeof(struct dj_registry_lookup_entry));

        new_registry->lookup_count = _other->lookup_count;
    }

    *_out = new_registry;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_new_from_array
  Creates a new registry pre-populated with rows copied from a raw array. The
lookup table is automatically rebuilt and sorted after population.
*/
dj_container_status_t
d_registry_new_from_array(
    const void*          _rows,
    size_t               _row_size,
    size_t               _count,
    struct dj_registry** _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    // the rows may be NULL only when there are none
    if ( (!_rows) &&
         (_count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_row_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    struct dj_registry* new_registry = NULL;

    dj_container_status_t status = d_registry_new_with_capacity(_row_size,
                                                                _count,
                                                                &new_registry);

    if (d_container_failed(status))
    {
        return status;
    }

    if (_count > 0)
    {
        memcpy(new_registry->rows,
               _rows,
               (_count * _row_size) );

        new_registry->count = _count;

        d_registry_rebuild_lookup(new_registry);
    }

    *_out = new_registry;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 3.  LOOKUP / COMPARATORS
//==============================================================================

/*
d_registry_lookup_compare
  qsort/bsearch comparator for lookup entries using case-sensitive key
comparison.
*/
int
d_registry_lookup_compare(
    const void* _a,
    const void* _b
)
{
    const struct dj_registry_lookup_entry* a =
        (const struct dj_registry_lookup_entry*)_a;
    const struct dj_registry_lookup_entry* b =
        (const struct dj_registry_lookup_entry*)_b;

    return d_internal_registry_keycmp_case_sensitive(a->key,
                                                     b->key);
}

/*
d_registry_lookup_compare_nocase
  qsort/bsearch comparator for lookup entries using case-insensitive (ASCII) key
comparison.
*/
int
d_registry_lookup_compare_nocase(
    const void* _a,
    const void* _b
)
{
    const struct dj_registry_lookup_entry* a =
        (const struct dj_registry_lookup_entry*)_a;
    const struct dj_registry_lookup_entry* b =
        (const struct dj_registry_lookup_entry*)_b;

    return d_internal_registry_keycmp_nocase(a->key,
                                             b->key);
}

/*
d_registry_sort_lookup
  Sorts the lookup array in ascending key order using qsort. The comparison
function is selected based on whether the CASE_INSENSITIVE flag is set.
*/
void
d_registry_sort_lookup(
    struct dj_registry* _registry
)
{
    if ( (!_registry)          ||
         (!_registry->lookup)  ||
         (_registry->lookup_count <= 1) )
    {
        return;
    }

    qsort(_registry->lookup,
          _registry->lookup_count,
          sizeof(struct dj_registry_lookup_entry),
          ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
              ? d_registry_lookup_compare
              : d_registry_lookup_compare_nocase);

    return;
}

/*
d_registry_rebuild_lookup
  Clears and rebuilds the lookup table from all row keys. Aliases are dropped;
only canonical keys are re-added. The lookup is sorted after rebuilding.
*/
void
d_registry_rebuild_lookup(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return;
    }

    // rebuilds from row keys only (aliases are dropped)
    _registry->lookup_count = 0;

    // ensure capacity for all row keys
    if ( (_registry->count == 0) ||
         (!d_internal_registry_ensure_lookup_capacity(_registry,
                                                      _registry->count)) )
    {
        return;
    }

    // populate lookup entries from row keys
    for (size_t i = 0; i < _registry->count; ++i)
    {
        void* row = d_internal_registry_row_ptr(_registry,
                                                i);

        _registry->lookup[i].key       = D_REGISTRY_ROW_KEY(row);
        _registry->lookup[i].row_index = i;
    }

    _registry->lookup_count = _registry->count;

    d_registry_sort_lookup(_registry);

    return;
}


//==============================================================================
// 4.  PRIMARY LOOKUP
//==============================================================================

/*
d_registry_get
  Binary searches the lookup array for the given key and returns a pointer to
the matching row. This is the primary access method.
*/
dj_container_status_t
d_registry_get(
    const struct dj_registry* _registry,
    const char*               _key,
    void**                    _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_registry) ||
         (!_key) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _key);

    if ( (!e) ||
         (e->row_index >= _registry->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = d_internal_registry_row_ptr(_registry,
                                        e->row_index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 5.  ROW MANIPULATION
//==============================================================================

/**
 * @brief Where a new row with _key goes: in a registry kept sorted
 *        (D_REGISTRY_FLAG_SORTED), before the first row whose key sorts after
 *        it, by the registry's case rule; otherwise, and after every row, at
 *        the end.
 *
 * @param[in,out] _registry  the registry; not NULL.
 * @param[in]     _key       the new row's key; not NULL.
 * @return The row index the new row takes.
 */
static
size_t
d_internal_registry_insert_at(
    struct dj_registry* _registry,
    const char*         _key
)
{
    if ( (_registry->flags & D_REGISTRY_FLAG_SORTED) == 0)
    {
        return _registry->count;
    }

    for (size_t i = 0; i < _registry->count; ++i)
    {
        const char* row_key =
            D_REGISTRY_ROW_KEY(d_internal_registry_row_ptr(_registry,
                                                           i));
        int cmp = ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                  ? d_internal_registry_keycmp_case_sensitive(_key,
                                                              row_key)
                  : d_internal_registry_keycmp_nocase(_key,
                                                      row_key);

        if (cmp < 0)
        {
            return i;
        }
    }

    return _registry->count;
}

/**
 * @brief Copies a row into the registry and appends its key's lookup entry,
 *        leaving the lookup unsorted. The caller has checked the row's key
 *        (there, and not in the registry) and made room for one more row and
 *        one more lookup entry, so nothing here can fail.
 *
 * @param[in,out] _registry  the registry; not NULL.
 * @param[in]     _row       the row to copy; not NULL, with a key.
 */
static
void
d_internal_registry_place_row(
    struct dj_registry* _registry,
    const void*         _row
)
{
    size_t insert_at = d_internal_registry_insert_at(_registry,
                                                     D_REGISTRY_ROW_KEY(_row));

    // make space in rows if inserting in the middle
    if (insert_at < _registry->count)
    {
        memmove((char*)_registry->rows +
                ((insert_at + 1) * _registry->row_size),
                (char*)_registry->rows + (insert_at * _registry->row_size),
                (_registry->count - insert_at) * _registry->row_size);

        // shift lookup indices that point at or past the insertion
        for (size_t i = 0; i < _registry->lookup_count; ++i)
        {
            if (_registry->lookup[i].row_index >= insert_at)
            {
                _registry->lookup[i].row_index += 1;
            }
        }
    }

    // copy the row into the array
    memcpy(d_internal_registry_row_ptr(_registry,
                                       insert_at),
           _row,
           _registry->row_size);

    _registry->count += 1;

    // add canonical lookup entry
    _registry->lookup[_registry->lookup_count].key =
        D_REGISTRY_ROW_KEY(d_internal_registry_row_ptr(_registry,
                                                       insert_at));
    _registry->lookup[_registry->lookup_count].row_index = insert_at;
    _registry->lookup_count += 1;

    return;
}

/*
d_registry_add
  Adds a new row to the registry. The row is copied into the internal array and
a canonical lookup entry is created for its key. Duplicate keys are rejected.
*/
dj_container_status_t
d_registry_add(
    struct dj_registry* _registry,
    const void*         _row
)
{

    if ( (!_registry) ||
         (!_row) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    const char* key = D_REGISTRY_ROW_KEY(_row);

    // a row without a key cannot be registered
    if (!key)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // reject duplicate keys
    if (d_container_yes(d_registry_contains(_registry,
                                            key)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_DUPLICATE);
    }

    // ensure row and lookup capacity
    if (!d_internal_registry_ensure_row_capacity(_registry,
                                                 _registry->count + 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    if (!d_internal_registry_ensure_lookup_capacity(
            _registry,
            _registry->lookup_count + 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    d_internal_registry_place_row(_registry,
                                  _row);
    d_registry_sort_lookup(_registry);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Resolves how a batch ends: the call's mode, then the registry's batch
 *        flags (BATCH_ATOMIC before BATCH_PARTIAL), then the knob
 *        D_CFG_CONTAINER_BATCH_ATOMIC.
 *
 * @param[in] _registry  the registry; not NULL.
 * @param[in] _mode      the call's mode; one of enum dj_container_batch.
 * @return `true` if the batch is all or nothing; `false` if it keeps what it
 *         added before a failure.
 */
static
bool
d_internal_registry_batch_is_atomic(
    const struct dj_registry* _registry,
    enum dj_container_batch   _mode
)
{
    if (_mode == D_CONTAINER_BATCH_ATOMIC)
    {
        return true;
    }

    if (_mode == D_CONTAINER_BATCH_PARTIAL)
    {
        return false;
    }

    if ((_registry->flags & D_REGISTRY_FLAG_BATCH_ATOMIC) != 0)
    {
        return true;
    }

    if ((_registry->flags & D_REGISTRY_FLAG_BATCH_PARTIAL) != 0)
    {
        return false;
    }

    return (D_CFG_CONTAINER_BATCH_ATOMIC != 0);
}

/**
 * @brief Checks a batch's keys before any of them is added: each must be there,
 *        not in the registry as a key or an alias, and not twice in the batch,
 *        by the registry's case rule. The code is the one the first key that
 *        would fail, in the batch's order, would get from a one-at-a-time add.
 *
 * @param[in]     _registry  the registry; not NULL.
 * @param[in,out] _entries   the batch's keys, each with its place in the batch
 *                           as its row_index; sorted by this function.
 * @param[in]     _count     the number of entries; at least 1.
 * @param[in]     _missing   the code for a missing key: INVALID_ARGUMENT for a
 *                           row, NULL_ARGUMENT for an alias.
 * @return D_CONTAINER_STATUS_OK if every key can be added; _missing if a key is
 *         NULL; DUPLICATE if a key is in the registry or twice in the batch.
 */
static
dj_container_status_t
d_internal_registry_check_batch(
    const struct dj_registry*        _registry,
    struct dj_registry_lookup_entry* _entries,
    size_t                           _count,
    enum dj_container_status         _missing
)
{
    size_t                   first = _count;
    enum dj_container_status code  = D_CONTAINER_STATUS_OK;

    // a key that is missing, or already in the registry
    for (size_t i = 0; i < _count; ++i)
    {
        if (!_entries[i].key)
        {
            first = i;
            code  = _missing;

            break;
        }

        if (d_container_yes(d_registry_contains(_registry,
                                                _entries[i].key)))
        {
            first = i;
            code  = D_CONTAINER_STATUS_DUPLICATE;

            break;
        }
    }

    // a key twice in the batch fails at its second place; only places
    // before the first failure found above can come earlier
    if (_count > 1)
    {
        int (*const keycmp)(const char*,
                            const char*) =
            ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                ? d_internal_registry_keycmp_case_sensitive
                : d_internal_registry_keycmp_nocase;

        qsort(_entries,
              _count,
              sizeof(struct dj_registry_lookup_entry),
              ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                  ? d_registry_lookup_compare
                  : d_registry_lookup_compare_nocase);

        for (size_t i = 0, j = 0; i < _count; i = j)
        {
            // the run of equal keys from i
            j = i + 1;

            while ( (j < _count)       &&
                    (_entries[i].key)  &&
                    (keycmp(_entries[i].key,
                            _entries[j].key) == 0) )
            {
                ++j;
            }

            if ( (!_entries[i].key) ||
                 (j - i < 2) )
            {
                continue;
            }

            // the run's two earliest places in the batch
            size_t low    = _count;
            size_t second = _count;

            for (size_t k = i; k < j; ++k)
            {
                if (_entries[k].row_index < low)
                {
                    second = low;
                    low    = _entries[k].row_index;
                }
                else if (_entries[k].row_index < second)
                {
                    second = _entries[k].row_index;
                }
            }

            if (second < first)
            {
                first = second;
                code  = D_CONTAINER_STATUS_DUPLICATE;
            }
        }
    }

    return d_container_status_of(code);
}

/*
d_registry_add_rows
  Adds multiple rows to the registry, as d_registry_add_rows_with does with
D_CONTAINER_BATCH_DEFAULT: all or nothing unless the registry's flags or the
knob D_CFG_CONTAINER_BATCH_ATOMIC say otherwise.
*/
dj_container_status_t
d_registry_add_rows(
    struct dj_registry* _registry,
    const void*         _rows,
    size_t              _count
)
{
    return d_registry_add_rows_with(_registry,
                                    _rows,
                                    _count,
                                    D_CONTAINER_BATCH_DEFAULT,
                                    NULL);
}

/**
 * @brief Adds _count rows one at a time with d_registry_add, stopping at the
 *        first that fails; the rows before it stay.
 *
 * @param[in,out] _registry  the registry; not NULL.
 * @param[in]     _rows      the rows, each _registry->row_size bytes.
 * @param[in]     _count     the number of rows.
 * @param[out]    _added     receives the number of rows added; may be NULL.
 * @return D_CONTAINER_STATUS_OK when every row is added, or the status of
 *         the first that fails.
 */
static
dj_container_status_t
d_internal_registry_add_rows_partial(
    struct dj_registry* _registry,
    const void*         _rows,
    size_t              _count,
    size_t*             _added
)
{
    for (size_t i = 0; i < _count; ++i)
    {
        const dj_container_status_t status =
            d_registry_add(_registry,
                           (const char*)_rows +
                           (i * _registry->row_size));

        if (d_container_failed(status))
        {
            return status;
        }

        if (_added)
        {
            *_added = i + 1;
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Checks the keys of _count rows before any of them is added, as
 *        d_internal_registry_check_batch does.
 *
 * @param[in] _registry  the registry; not NULL.
 * @param[in] _rows      the rows, each _registry->row_size bytes.
 * @param[in] _count     the number of rows; at least 1.
 * @return D_CONTAINER_STATUS_OK if every key can be added; OVERFLOW or
 *         NO_MEMORY if the check cannot be made; otherwise the status that
 *         d_internal_registry_check_batch gives.
 */
static
dj_container_status_t
d_internal_registry_check_row_keys(
    const struct dj_registry* _registry,
    const void*               _rows,
    size_t                    _count
)
{
    size_t bytes = 0;

    // a size that wraps would write past a short allocation
    if (d_ckd_mul(&bytes,
                  _count,
                  sizeof(struct dj_registry_lookup_entry)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    struct dj_registry_lookup_entry* entries = malloc(bytes);

    if (!entries)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (size_t i = 0; i < _count; ++i)
    {
        entries[i].key       = D_REGISTRY_ROW_KEY((const char*)_rows +
                                                  (i * _registry->row_size));
        entries[i].row_index = i;
    }

    const dj_container_status_t status =
        d_internal_registry_check_batch(_registry,
                                        entries,
                                        _count,
                                        D_CONTAINER_STATUS_INVALID_ARGUMENT);

    free(entries);

    return status;
}

/*
d_registry_add_rows_with
  Adds multiple rows to the registry, ending a failure partway as _mode says.
All or nothing (D_CONTAINER_BATCH_ATOMIC) checks every row's key, in the
registry and in the batch, and makes room for all of them before adding any, so
a failure changes nothing. One at a time (D_CONTAINER_BATCH_PARTIAL) adds each
row with d_registry_add and stops at the first that fails, keeping the rows
before it. D_CONTAINER_BATCH_DEFAULT takes the registry's batch flags, then the
knob D_CFG_CONTAINER_BATCH_ATOMIC.
*/
dj_container_status_t
d_registry_add_rows_with(
    struct dj_registry*     _registry,
    const void*             _rows,
    size_t                  _count,
    enum dj_container_batch _mode,
    size_t*                 _added
)
{
    if (_added)
    {
        *_added = 0;
    }

    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (_mode != D_CONTAINER_BATCH_DEFAULT)  &&
         (_mode != D_CONTAINER_BATCH_ATOMIC)   &&
         (_mode != D_CONTAINER_BATCH_PARTIAL) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // an empty batch adds nothing
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_rows)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // one at a time: the batch stops at its first failure; the rows before
    // it stay
    if (!d_internal_registry_batch_is_atomic(_registry,
                                             _mode))
    {
        return d_internal_registry_add_rows_partial(_registry,
                                                    _rows,
                                                    _count,
                                                    _added);
    }

    // all or nothing: check the whole batch first
    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    size_t needed_rows   = 0;
    size_t needed_lookup = 0;

    if ( (d_ckd_add(&needed_rows,
                    _registry->count,
                    _count)) ||
         (d_ckd_add(&needed_lookup,
                    _registry->lookup_count,
                    _count)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    dj_container_status_t status = d_internal_registry_check_row_keys(_registry,
                                                                      _rows,
                                                                      _count);

    if (d_container_failed(status))
    {
        return status;
    }

    // room for all of them, so that adding cannot fail
    if ( (!d_internal_registry_ensure_row_capacity(_registry,
                                                   needed_rows)) ||
         (!d_internal_registry_ensure_lookup_capacity(_registry,
                                                      needed_lookup)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (size_t i = 0; i < _count; ++i)
    {
        d_internal_registry_place_row(_registry,
                                      (const char*)_rows +
                                      (i * _registry->row_size));
    }

    d_registry_sort_lookup(_registry);

    if (_added)
    {
        *_added = _count;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_set
  Overwrites the data of an existing row identified by key. The canonical key
stored in the row is preserved; only non-key fields are updated.
*/
dj_container_status_t
d_registry_set(
    struct dj_registry* _registry,
    const char*         _key,
    const void*         _row
)
{

    if ( (!_registry)  ||
         (!_key)       ||
         (!_row) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _key);

    if ( (!e) ||
         (e->row_index >= _registry->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    void* dst = d_internal_registry_row_ptr(_registry,
                                            e->row_index);

    // preserve the canonical key (don't allow key changes via set)
    const char* existing_key = D_REGISTRY_ROW_KEY(dst);

    memcpy(dst,
           _row,
           _registry->row_size);
    *((const char**)dst) = existing_key;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_remove_at
  Removes the row at the specified index. Row destructor is called if the
OWNS_ROWS flag is set. Remaining rows are shifted down and lookup indices are
adjusted accordingly.
*/
dj_container_status_t
d_registry_remove_at(
    struct dj_registry* _registry,
    size_t              _index
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    if (_index >= _registry->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    // call row destructor if OWNS_ROWS is set
    if ( ((_registry->flags & D_REGISTRY_FLAG_OWNS_ROWS) != 0) &&
         (_registry->row_free) )
    {
        _registry->row_free(d_internal_registry_row_ptr(_registry,
                                                        _index));
    }

    // shift rows down
    if (_index + 1 < _registry->count)
    {
        memmove((char*)_registry->rows + (_index * _registry->row_size),
                (char*)_registry->rows + ((_index + 1) * _registry->row_size),
                (_registry->count - (_index + 1)) * _registry->row_size);
    }

    _registry->count -= 1;

    // remove lookup entries pointing to this row, shift indices above
    size_t w = 0;

    for (size_t i = 0; i < _registry->lookup_count; ++i)
    {
        struct dj_registry_lookup_entry e = _registry->lookup[i];

        // drop canonical + alias entries for the removed row
        if (e.row_index == _index)
        {
            continue;
        }

        // adjust indices for rows that shifted down
        if (e.row_index > _index)
        {
            e.row_index -= 1;
        }

        _registry->lookup[w++] = e;
    }

    _registry->lookup_count = w;

    d_registry_sort_lookup(_registry);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_remove
  Removes the row identified by key. Locates the row via lookup and delegates to
d_registry_remove_at.
*/
dj_container_status_t
d_registry_remove(
    struct dj_registry* _registry,
    const char*         _key
)
{

    if ( (!_registry) ||
         (!_key) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    return d_registry_remove_at(_registry,
                                e->row_index);
}

/*
d_internal_registry_drop_rows
  Empties a registry whose rows are its own, calling row_free for each if the
OWNS_ROWS flag is set. The arrays are kept.
*/
static void
d_internal_registry_drop_rows(
    struct dj_registry* _registry
)
{
    // call row destructors if OWNS_ROWS is set
    if ( ((_registry->flags & D_REGISTRY_FLAG_OWNS_ROWS) != 0) &&
         (_registry->row_free) )
    {
        for (size_t i = 0; i < _registry->count; ++i)
        {
            _registry->row_free(d_internal_registry_row_ptr(_registry,
                                                            i));
        }
    }

    _registry->count        = 0;
    _registry->lookup_count = 0;

    return;
}

/*
d_registry_clear
  Removes all rows and lookup entries from the registry without freeing the
underlying arrays. Capacity is preserved for reuse. If the OWNS_ROWS flag is
set, row_free is called for each row before clearing. A frozen registry is left
as it is.
*/
void
d_registry_clear(
    struct dj_registry* _registry
)
{
    if ( (!_registry) ||
         (d_internal_registry_is_frozen(_registry)) )
    {
        return;
    }

    // static registry tables are immutable; just drop the lookup view
    if (d_internal_registry_is_static(_registry))
    {
        _registry->lookup_count = 0;

        return;
    }

    d_internal_registry_drop_rows(_registry);

    return;
}


//==============================================================================
// 6.  ALIASES
//==============================================================================

/*
d_registry_add_alias
  Adds an alias for an existing row key. The alias is a new lookup entry
pointing to the same row index as the canonical key. The alias must not already
exist as a key or alias.
*/
dj_container_status_t
d_registry_add_alias(
    struct dj_registry* _registry,
    const char*         _key,
    const char*         _alias
)
{
    if ( (!_registry)  ||
         (!_key)       ||
         (!_alias) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // frozen registries reject all modifications
    if (d_internal_registry_is_frozen(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    // find the canonical key
    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    size_t row_index = e->row_index;

    // reject if alias string already in use
    if (d_container_yes(d_registry_contains(_registry,
                                            _alias)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_DUPLICATE);
    }

    // ensure lookup capacity for the new entry
    if (!d_internal_registry_ensure_lookup_capacity(
            _registry,
            _registry->lookup_count + 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // insert the alias entry
    _registry->lookup[_registry->lookup_count].key       = _alias;
    _registry->lookup[_registry->lookup_count].row_index = row_index;
    _registry->lookup_count += 1;

    d_registry_sort_lookup(_registry);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_add_aliases
  Adds multiple aliases for a single key, as d_registry_add_aliases_with does
with D_CONTAINER_BATCH_DEFAULT: all or nothing unless the registry's flags or
the knob D_CFG_CONTAINER_BATCH_ATOMIC say otherwise.
*/
dj_container_status_t
d_registry_add_aliases(
    struct dj_registry* _registry,
    const char*         _key,
    const char**        _aliases,
    size_t              _count
)
{
    return d_registry_add_aliases_with(_registry,
                                       _key,
                                       _aliases,
                                       _count,
                                       D_CONTAINER_BATCH_DEFAULT,
                                       NULL);
}

/**
 * @brief Adds _count aliases for _key one at a time with
 *        d_registry_add_alias, stopping at the first not added; the aliases
 *        before it stay.
 *
 * @param[in,out] _registry  the registry; not NULL.
 * @param[in]     _key       the key the aliases name; not NULL.
 * @param[in]     _aliases   the aliases.
 * @param[in]     _count     the number of aliases.
 * @param[out]    _added     receives the number of aliases added; may be NULL.
 * @return D_CONTAINER_STATUS_OK when every alias is added, or the status of
 *         the first not added.
 */
static
dj_container_status_t
d_internal_registry_add_aliases_partial(
    struct dj_registry* _registry,
    const char*         _key,
    const char**        _aliases,
    size_t              _count,
    size_t*             _added
)
{
    for (size_t i = 0; i < _count; ++i)
    {
        const dj_container_status_t status = d_registry_add_alias(_registry,
                                                                  _key,
                                                                  _aliases[i]);

        if (!d_container_yes(status))
        {
            return status;
        }

        if (_added)
        {
            *_added = i + 1;
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/**
 * @brief Checks _count aliases before any of them is added, as
 *        d_internal_registry_check_batch does.
 *
 * @param[in] _registry  the registry; not NULL.
 * @param[in] _aliases   the aliases.
 * @param[in] _count     the number of aliases; at least 1.
 * @return D_CONTAINER_STATUS_OK if every alias can be added; OVERFLOW or
 *         NO_MEMORY if the check cannot be made; otherwise the status that
 *         d_internal_registry_check_batch gives.
 */
static
dj_container_status_t
d_internal_registry_check_alias_keys(
    const struct dj_registry* _registry,
    const char**              _aliases,
    size_t                    _count
)
{
    size_t bytes = 0;

    // a size that wraps would write past a short allocation
    if (d_ckd_mul(&bytes,
                  _count,
                  sizeof(struct dj_registry_lookup_entry)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    struct dj_registry_lookup_entry* entries = malloc(bytes);

    if (!entries)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (size_t i = 0; i < _count; ++i)
    {
        entries[i].key       = _aliases[i];
        entries[i].row_index = i;
    }

    const dj_container_status_t status =
        d_internal_registry_check_batch(_registry,
                                        entries,
                                        _count,
                                        D_CONTAINER_STATUS_NULL_ARGUMENT);

    free(entries);

    return status;
}

/*
d_registry_add_aliases_with
  Adds multiple aliases for a single key, ending a failure partway as _mode
says. All or nothing (D_CONTAINER_BATCH_ATOMIC) checks the key and every alias,
in the registry and in the batch, and makes room for all of them before adding
any, so a failure changes nothing. One at a time (D_CONTAINER_BATCH_PARTIAL)
adds each alias with d_registry_add_alias and stops at the first not added,
keeping the aliases before it. D_CONTAINER_BATCH_DEFAULT takes the registry's
batch flags, then the knob D_CFG_CONTAINER_BATCH_ATOMIC.
*/
dj_container_status_t
d_registry_add_aliases_with(
    struct dj_registry*     _registry,
    const char*             _key,
    const char**            _aliases,
    size_t                  _count,
    enum dj_container_batch _mode,
    size_t*                 _added
)
{
    if (_added)
    {
        *_added = 0;
    }

    if ( (!_registry) ||
         (!_key) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (_mode != D_CONTAINER_BATCH_DEFAULT)  &&
         (_mode != D_CONTAINER_BATCH_ATOMIC)   &&
         (_mode != D_CONTAINER_BATCH_PARTIAL) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // an empty batch adds nothing
    if (_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    // a source may be NULL only when it has no elements
    if (!_aliases)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // one at a time: stops at the first alias not added, a failure, or NO
    // when _key is not in the registry; the aliases before it stay
    if (!d_internal_registry_batch_is_atomic(_registry,
                                             _mode))
    {
        return d_internal_registry_add_aliases_partial(_registry,
                                                       _key,
                                                       _aliases,
                                                       _count,
                                                       _added);
    }

    // all or nothing: check the whole batch first
    if (d_internal_registry_is_frozen(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    const size_t row_index = e->row_index;

    size_t needed_lookup = 0;

    if (d_ckd_add(&needed_lookup,
                  _registry->lookup_count,
                  _count))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    dj_container_status_t status =
        d_internal_registry_check_alias_keys(_registry,
                                             _aliases,
                                             _count);

    if (d_container_failed(status))
    {
        return status;
    }

    // room for all of them, so that adding cannot fail
    if (!d_internal_registry_ensure_lookup_capacity(_registry,
                                                    needed_lookup))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (size_t i = 0; i < _count; ++i)
    {
        _registry->lookup[_registry->lookup_count].key       = _aliases[i];
        _registry->lookup[_registry->lookup_count].row_index = row_index;
        _registry->lookup_count += 1;
    }

    d_registry_sort_lookup(_registry);

    if (_added)
    {
        *_added = _count;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_remove_alias
  Removes an alias entry from the lookup table. Canonical keys cannot be removed
via this function; use d_registry_remove instead.
*/
dj_container_status_t
d_registry_remove_alias(
    struct dj_registry* _registry,
    const char*         _alias
)
{
    if ( (!_registry) ||
         (!_alias) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_internal_registry_is_frozen(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _alias);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // don't remove canonical keys via remove_alias
    if (d_internal_registry_lookup_entry_is_canonical(_registry,
                                                      e))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // shift remaining entries down
    size_t idx = (size_t)(e - _registry->lookup);

    for (size_t i = idx + 1; i < _registry->lookup_count; ++i)
    {
        _registry->lookup[i - 1] = _registry->lookup[i];
    }

    _registry->lookup_count -= 1;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_clear_aliases
  Removes all alias entries from the lookup table, keeping only canonical key
entries. The lookup is re-sorted after pruning.
*/
void
d_registry_clear_aliases(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return;
    }

    if (d_internal_registry_is_frozen(_registry))
    {
        return;
    }

    // compact: keep only canonical entries
    size_t w = 0;

    for (size_t i = 0; i < _registry->lookup_count; ++i)
    {
        if (d_internal_registry_lookup_entry_is_canonical(
                _registry,
                &_registry->lookup[i]))
        {
            _registry->lookup[w++] = _registry->lookup[i];
        }
    }

    _registry->lookup_count = w;

    d_registry_sort_lookup(_registry);

    return;
}

/*
d_registry_alias_count
  Counts the number of alias (non-canonical) entries in the lookup table.
*/
size_t
d_registry_alias_count(
    const struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return 0;
    }

    size_t n = 0;

    for (size_t i = 0; i < _registry->lookup_count; ++i)
    {
        if (!d_internal_registry_lookup_entry_is_canonical(
                _registry,
                &_registry->lookup[i]))
        {
            n += 1;
        }
    }

    return n;
}


//==============================================================================
// 7.  QUERIES
//==============================================================================

/*
d_registry_contains
  Checks whether a key or alias exists in the registry.
*/
dj_container_status_t
d_registry_contains(
    const struct dj_registry* _registry,
    const char*               _key
)
{
    size_t found_index = 0;

    return d_registry_index_of(_registry,
                               _key,
                               &found_index);
}

/*
d_registry_index_of
  Returns the row index associated with a key or alias.
*/
dj_container_status_t
d_registry_index_of(
    const struct dj_registry* _registry,
    const char*               _key,
    size_t*                   _out
)
{

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = 0;

    if ( (!_registry) ||
         (!_key) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    struct dj_registry_lookup_entry* e =
        d_internal_registry_find_lookup_entry(_registry,
                                              _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = (size_t)(e->row_index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_at
  Returns a pointer to the row at the specified index.
*/
dj_container_status_t
d_registry_at(
    const struct dj_registry* _registry,
    size_t                    _index,
    void**                    _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (_index >= _registry->count)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INDEX_RANGE);
    }

    *_out = d_internal_registry_row_ptr(_registry,
                                        _index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_count
  Returns the number of rows currently stored in the registry.
*/
size_t
d_registry_count(
    const struct dj_registry* _registry
)
{
    return _registry ? _registry->count : 0;
}

/*
d_registry_capacity
  Returns the current allocated row capacity of the registry.
*/
size_t
d_registry_capacity(
    const struct dj_registry* _registry
)
{
    return _registry ? _registry->capacity : 0;
}

/*
d_registry_is_empty
  Checks whether the registry contains zero rows.
*/
dj_container_status_t
d_registry_is_empty(
    const struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    return d_container_status_of((_registry->count == 0)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
}


//==============================================================================
// 8.  ITERATORS
//==============================================================================

/*
d_registry_iterator_new
  Creates a new unfiltered iterator starting at row 0.
*/
struct dj_registry_iterator
d_registry_iterator_new(
    struct dj_registry* _registry
)
{
    struct dj_registry_iterator it = {0};

    it.registry   = _registry;
    it.current    = 0;
    it.filter     = NULL;
    it.filter_ctx = NULL;

    return it;
}

/*
d_registry_iterator_filtered
  Creates a new filtered iterator starting at row 0. Only rows that pass the
predicate function will be yielded by iterator_next.
*/
struct dj_registry_iterator
d_registry_iterator_filtered(
    struct dj_registry*       _registry,
    fn_registry_row_predicate _filter,
    const void*               _context
)
{
    struct dj_registry_iterator it = {0};

    it.registry   = _registry;
    it.current    = 0;
    it.filter     = _filter;
    it.filter_ctx = _context;

    return it;
}

/*
d_registry_iterator_has_next
  Checks whether the iterator has any remaining rows to yield. For filtered
iterators, this scans ahead to find the next matching row.
*/
dj_container_status_t
d_registry_iterator_has_next(
    const struct dj_registry_iterator* _iter
)
{
    if ( (!_iter) ||
         (!_iter->registry) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // unfiltered: simple index check
    if (!_iter->filter)
    {
        return d_container_status_of((_iter->current < _iter->registry->count)
                                     ? D_CONTAINER_STATUS_OK
                                     : D_CONTAINER_STATUS_NO);
    }

    // filtered: scan ahead for a matching row
    for (size_t i = _iter->current; i < _iter->registry->count; ++i)
    {
        void* row = d_internal_registry_row_ptr(_iter->registry,
                                                i);

        if (_iter->filter(row,
                          _iter->filter_ctx))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_NO);
}

/*
d_registry_iterator_next
  Advances the iterator and returns the next row. For filtered iterators,
non-matching rows are skipped automatically.
*/
dj_container_status_t
d_registry_iterator_next(
    struct dj_registry_iterator* _iter,
    void**                       _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if ( (!_iter) ||
         (!_iter->registry) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    while (_iter->current < _iter->registry->count)
    {
        void* row = d_internal_registry_row_ptr(_iter->registry,
                                                _iter->current);
        _iter->current += 1;

        if ( (!_iter->filter) ||
             (_iter->filter(row,
                            _iter->filter_ctx)) )
        {
            *_out = row;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
}

/*
d_registry_iterator_reset
  Resets the iterator's current position back to 0, allowing re-iteration from
the beginning. The filter and context are preserved.
*/
void
d_registry_iterator_reset(
    struct dj_registry_iterator* _iter
)
{
    if (_iter)
    {
        _iter->current = 0;
    }

    return;
}

/*
d_registry_foreach
  Visits every row in the registry by calling the visitor function. The visitor
may return false to stop iteration early.
*/
void
d_registry_foreach(
    struct dj_registry*     _registry,
    fn_registry_row_visitor _visitor,
    void*                   _context
)
{
    if ( (!_registry) ||
         (!_visitor) )
    {
        return;
    }

    for (size_t i = 0; i < _registry->count; ++i)
    {
        void* row = d_internal_registry_row_ptr(_registry,
                                                i);

        if (!_visitor(row,
                      _context))
        {
            break;
        }
    }

    return;
}

/*
d_registry_foreach_if
  Visits rows that match a predicate by calling the visitor function. If the
predicate is NULL, all rows are visited. The visitor may return false to stop
iteration early.
*/
void
d_registry_foreach_if(
    struct dj_registry*       _registry,
    fn_registry_row_predicate _predicate,
    const void*               _pred_ctx,
    fn_registry_row_visitor   _visitor,
    void*                     _visit_ctx
)
{
    if ( (!_registry) ||
         (!_visitor) )
    {
        return;
    }

    for (size_t i = 0; i < _registry->count; ++i)
    {
        void* row = d_internal_registry_row_ptr(_registry,
                                                i);

        // skip rows that don't match the predicate
        if ( (_predicate) &&
             (!_predicate(row,
                          _pred_ctx)) )
        {
            continue;
        }

        // stop early if visitor returns false
        if (!_visitor(row,
                      _visit_ctx))
        {
            break;
        }
    }

    return;
}


//==============================================================================
// 9.  UTILITIES
//==============================================================================

/*
d_registry_reserve
  Ensures the row array has at least _capacity slots. Does not shrink.
*/
dj_container_status_t
d_registry_reserve(
    struct dj_registry* _registry,
    size_t              _capacity
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    if (_capacity <= _registry->capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    const bool ready = d_internal_registry_ensure_row_capacity(_registry,
                                                               _capacity);

    return d_container_status_of((ready) ? D_CONTAINER_STATUS_OK
                                         : D_CONTAINER_STATUS_NO_MEMORY);
}

/*
d_registry_reserve_lookup
  Ensures the lookup array has at least _capacity slots. Does not shrink.
*/
dj_container_status_t
d_registry_reserve_lookup(
    struct dj_registry* _registry,
    size_t              _capacity
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    if (_capacity <= _registry->lookup_capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    const bool ready = d_internal_registry_ensure_lookup_capacity(_registry,
                                                                  _capacity);

    return d_container_status_of((ready) ? D_CONTAINER_STATUS_OK
                                         : D_CONTAINER_STATUS_NO_MEMORY);
}

/*
d_registry_shrink_to_fit
  Reduces the row and lookup array allocations to exactly match their current
counts.
*/
dj_container_status_t
d_registry_shrink_to_fit(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (d_internal_registry_is_frozen(_registry)) ||
         (d_internal_registry_is_static(_registry)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    // shrink row array
    if (_registry->capacity > _registry->count)
    {
        size_t bytes    = 0;
        void*  rows_new = NULL;

        // fewer rows than the capacity fit; a size that wraps means a
        // corrupt count
        if (d_ckd_mul(&bytes,
                      _registry->count,
                      _registry->row_size))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        // no rows, no storage; what realloc makes of a size of 0 is up to
        // each C library, and undefined in C23
        if (bytes == 0)
        {
            free(_registry->rows);
        }
        else
        {
            rows_new = realloc(_registry->rows,
                               bytes);

            if (!rows_new)
            {
                return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
            }
        }

        _registry->rows     = rows_new;
        _registry->capacity = _registry->count;
    }

    // shrink lookup array
    if (_registry->lookup_capacity > _registry->lookup_count)
    {
        size_t                           bytes      = 0;
        struct dj_registry_lookup_entry* lookup_new = NULL;

        // fewer entries than the capacity fit; a size that wraps means a
        // corrupt count
        if (d_ckd_mul(&bytes,
                      _registry->lookup_count,
                      sizeof(struct dj_registry_lookup_entry)))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        // no entries, no storage, as with the rows
        if (bytes == 0)
        {
            free(_registry->lookup);
        }
        else
        {
            lookup_new =
                (struct dj_registry_lookup_entry*)realloc(_registry->lookup,
                                                          bytes);

            if (!lookup_new)
            {
                return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
            }
        }

        _registry->lookup          = lookup_new;
        _registry->lookup_capacity = _registry->lookup_count;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_freeze
  Sets the FROZEN flag, preventing all modifications to the registry.
*/
dj_container_status_t
d_registry_freeze(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    _registry->flags |= (uint8_t)D_REGISTRY_FLAG_FROZEN;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_thaw
  Clears the FROZEN flag, re-enabling modifications to the registry.
*/
dj_container_status_t
d_registry_thaw(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    _registry->flags &= (uint8_t)~D_REGISTRY_FLAG_FROZEN;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_get_all_keys
  Allocates and returns an array of all key strings in the lookup table
(including aliases). The caller is responsible for freeing the returned array.
*/
dj_container_status_t
d_registry_get_all_keys(
    const struct dj_registry* _registry,
    size_t*                   _out_count,
    const char***             _out
)
{
    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_out_count)
    {
        *_out_count = 0;
    }

    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // the list of no keys is empty: NULL, with a count of 0
    if (_registry->lookup_count == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    size_t bytes = 0;

    // a size that wraps would write past a short allocation
    if (d_ckd_mul(&bytes,
                  _registry->lookup_count,
                  sizeof(const char*)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    const char** out = malloc(bytes);

    if (!out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (size_t i = 0; i < _registry->lookup_count; ++i)
    {
        out[i] = _registry->lookup[i].key;
    }

    if (_out_count)
    {
        *(_out_count) = _registry->lookup_count;
    }

    *_out = out;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


//==============================================================================
// 10. DESTRUCTOR
//==============================================================================

/*
d_registry_free
  Frees a registry and all associated memory. If the OWNS_ROWS flag is set,
row_free is called for each row, frozen or not. Static registries only free the
dj_registry struct itself, not the row or lookup arrays.
*/
void
d_registry_free(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return;
    }

    if (!d_internal_registry_is_static(_registry))
    {
        d_internal_registry_drop_rows(_registry);
        free(_registry->rows);
        free(_registry->lookup);
    }

    free(_registry);

    return;
}
