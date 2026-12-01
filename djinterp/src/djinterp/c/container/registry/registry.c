/*******************************************************************************
* djinterp [c][container]                                             registry.c
*
*   The dj_registry functions registry.h declares: rows of a user-defined
* struct kept in an array, with a sorted lookup array of every key and alias
* for binary search, rebuilt as rows and aliases change; iteration, capacity
* control, and freezing, after which the registry refuses changes.
*
*
* path:      /src/djinterp/c/container/registry/registry.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2025.12.16
*                                                            revised: 2026.11.09
*******************************************************************************/
#include "../../../../../inc/djinterp/c/container/registry/registry.h"
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul


/******************************************************************************
 * INTERNAL HELPERS
 *****************************************************************************/

/*
d_registry_keycmp_case_sensitive
  Case-sensitive key comparison with NULL handling.

Parameter(s):
  _a: first key string; may be NULL.
  _b: second key string; may be NULL.
Return:
  Negative if _a < _b, 0 if equal, positive if _a > _b. NULL is ordered
  before any non-NULL string.
*/
D_STATIC
int d_registry_keycmp_case_sensitive(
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

    return strcmp(_a, _b);
}

/*
d_registry_keycmp_nocase
  Case-insensitive (ASCII) key comparison with NULL handling.

Parameter(s):
  _a: first key string; may be NULL.
  _b: second key string; may be NULL.
Return:
  Negative if _a < _b, 0 if equal, positive if _a > _b (ignoring case).
  NULL is ordered before any non-NULL string.
*/
D_STATIC
int d_registry_keycmp_nocase(
    const char* _a,
    const char* _b
)
{
    unsigned char ca;
    unsigned char cb;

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

    while (*(_a) &&
           *(_b) )
    {
        ca = (unsigned char)*_a++;
        cb = (unsigned char)*_b++;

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

/*
d_registry_is_frozen
  Checks whether the registry has the FROZEN flag set.

Parameter(s):
  registry: the registry to check; may be NULL.
Return:
  true if the registry is non-NULL and has the FROZEN flag set, false
  otherwise.
*/
D_STATIC_INLINE
bool d_registry_is_frozen(
    const struct dj_registry* registry
)
{
    return registry && ((registry->flags & D_REGISTRY_FLAG_FROZEN) != 0);
}

/*
d_registry_is_static
  Checks whether the registry has the STATIC_ROWS flag set.

Parameter(s):
  registry: the registry to check; may be NULL.
Return:
  true if the registry is non-NULL and has the STATIC_ROWS flag set, false
  otherwise.
*/
D_STATIC_INLINE
bool d_registry_is_static(
    const struct dj_registry* registry
)
{
    return registry && ((registry->flags & D_REGISTRY_FLAG_STATIC_ROWS) != 0);
}

/*
d_registry_find_lookup_entry
  Binary searches the sorted lookup array for an entry matching _key.

Parameter(s):
  _registry: the registry to search; may be NULL.
  _key:      the key to search for; may be NULL.
Return:
  A pointer to the matching lookup entry, or NULL if the registry is
  invalid, the key is NULL, or no match is found.
*/
D_STATIC
struct dj_registry_lookup_entry* d_registry_find_lookup_entry(
    const struct dj_registry* _registry,
    const char*               _key
)
{
    struct dj_registry_lookup_entry probe;
    fn_comparator comparator = NULL;

    if ( (!_registry)         ||
         (!_key)              ||
         (!_registry->lookup) ||
         (!_registry->lookup_count) )
    {
        return NULL;
    }

    probe.key       = _key;
    probe.row_index = 0;

    comparator = ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                     ? d_registry_lookup_compare
                     : d_registry_lookup_compare_nocase;

    return (struct dj_registry_lookup_entry*)bsearch(
        &probe,
        _registry->lookup,
        _registry->lookup_count,
        sizeof(struct dj_registry_lookup_entry),
        comparator);
}

/*
d_registry_ensure_row_capacity
  Grows the row array to hold at least _needed rows, using the registry's
  growth factor.

Parameter(s):
  _needed: the minimum required capacity.
Return:
  A boolean value corresponding to either:
  - true, if capacity was already sufficient or growth succeeded, or
  - false, if registry is NULL, overflow was detected, or realloc failed.
*/
D_STATIC
bool d_registry_ensure_row_capacity(
    struct dj_registry* registry,
    size_t              _needed
)
{
    void*  new_rows;
    size_t new_cap;

    if (!registry)
    {
        return false;
    }

    if (registry->capacity >= _needed)
    {
        return true;
    }

    new_cap = (registry->capacity == 0)
        ? D_REGISTRY_DEFAULT_CAPACITY
        : registry->capacity;

    while (new_cap < _needed)
    {
        // a capacity that wraps would shrink the rows it grows
        if (d_ckd_mul(&new_cap, new_cap, D_REGISTRY_GROWTH_FACTOR))
        {
            return false;
        }
    }

    size_t bytes = 0;

    // a size that wraps would shrink the rows it grows
    if (d_ckd_mul(&bytes, new_cap, registry->row_size))
    {
        return false;
    }

    new_rows = realloc(registry->rows, bytes);

    if (!new_rows)
    {
        return false;
    }

    registry->rows     = new_rows;
    registry->capacity = new_cap;

    return true;
}

/*
d_registry_ensure_lookup_capacity
  Grows the lookup array to hold at least _needed entries, using the
  registry's growth factor.

Parameter(s):
  _registry: the registry whose lookup array to grow; may be NULL.
  _needed:   the minimum required lookup capacity.
Return:
  A boolean value corresponding to either:
  - true, if capacity was already sufficient or growth succeeded, or
  - false, if _registry is NULL, overflow was detected, or realloc failed.
*/
D_STATIC
bool d_registry_ensure_lookup_capacity(
    struct dj_registry* _registry,
    size_t              _needed
)
{
    struct dj_registry_lookup_entry* new_lookup;
    size_t new_cap;

    if (!_registry)
    {
        return false;
    }

    if (_registry->lookup_capacity >= _needed)
    {
        return true;
    }

    new_cap = (_registry->lookup_capacity == 0)
        ? D_REGISTRY_DEFAULT_CAPACITY
        : _registry->lookup_capacity;

    while (new_cap < _needed)
    {
        // a capacity that wraps would shrink the lookup it grows
        if (d_ckd_mul(&new_cap, new_cap, D_REGISTRY_GROWTH_FACTOR))
        {
            return false;
        }
    }

    size_t bytes = 0;

    // a size that wraps would shrink the lookup it grows
    if (d_ckd_mul(&bytes, new_cap, sizeof(struct dj_registry_lookup_entry)))
    {
        return false;
    }

    new_lookup = realloc(_registry->lookup, bytes);

    if (!new_lookup)
    {
        return false;
    }

    _registry->lookup          = new_lookup;
    _registry->lookup_capacity = new_cap;

    return true;
}

/*
d_registry_row_ptr
  Returns a pointer to the row at the given index in the row array.

Parameter(s):
  _registry: the registry containing the row array; may be NULL.
  _index:    the zero-based row index.
Return:
  A void pointer to the row, or NULL if the registry or its rows pointer
  is NULL.
*/
D_STATIC_INLINE
void* d_registry_row_ptr(
    const struct dj_registry* _registry,
    size_t                    _index
)
{
    return ( (_registry) &&
             (_registry->rows) )
        ? (void*)((char*)_registry->rows + (_index * _registry->row_size))
        : NULL;
}

/*
d_registry_lookup_entry_is_canonical
  Determines whether a lookup entry is a canonical key (i.e. its key
  string matches the key stored in the actual row) as opposed to an alias.

Parameter(s):
  _e: the lookup entry to check; may be NULL.
Return:
  true if the entry's key matches the row's key (under the registry's
  comparison mode), false otherwise.
*/
D_STATIC
bool d_registry_lookup_entry_is_canonical(
    const struct dj_registry*              registry,
    const struct dj_registry_lookup_entry* _e
)
{
    const char* row_key;
    int         eq;

    if ( (!registry) ||
         (!_e)       ||
         (_e->row_index >= registry->count) )
    {
        return false;
    }

    row_key = D_REGISTRY_ROW_KEY(
        d_registry_row_ptr(registry, _e->row_index));

    eq = ( (registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
            ? (d_registry_keycmp_case_sensitive(_e->key, row_key) == 0)
            : (d_registry_keycmp_nocase(_e->key, row_key) == 0);

    return eq;
}


/******************************************************************************
 * CONSTRUCTORS
 *****************************************************************************/

/*
d_registry_new
  Allocates a new registry with the default initial capacity.

Parameter(s):
  _row_size: the size in bytes of the user-defined row structure. Must be
             greater than zero.
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated registry;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if an argument is outside
  its domain; NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_registry_new(
    size_t _row_size,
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
  Allocates a new registry with the specified initial capacity for both
  the row array and the lookup array.

Parameter(s):
  _row_size: the size in bytes of the user-defined row structure. Must be
             greater than zero.
  _capacity: the initial number of rows to pre-allocate. Zero is valid and
             results in an empty registry with no pre-allocated storage.
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated registry;
  NULL_ARGUMENT if _out is NULL; INVALID_ARGUMENT if _row_size is 0;
  NO_MEMORY if an allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_registry_new_with_capacity(
    size_t _row_size,
    size_t _capacity,
    struct dj_registry** _out
)
{
    struct dj_registry* new_registry;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (_row_size == 0)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    new_registry = malloc(sizeof(struct dj_registry));

    if (!new_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    // zero-initialize all fields before setting known values; this
    // ensures rows/lookup are NULL (safe for realloc and free) and
    // count/capacity fields are 0 on all paths including early errors.
    memset(new_registry, 0, sizeof(struct dj_registry));

    new_registry->row_size = _row_size;
    new_registry->flags    = (uint8_t)D_REGISTRY_FLAG_DEFAULT;

    if (_capacity > 0)
    {
        // pre-allocate row and lookup storage; a new registry is not
        // frozen, so the capacity helpers are called directly
        if ( (!d_registry_ensure_row_capacity(new_registry, _capacity)) ||
             (!d_registry_ensure_lookup_capacity(new_registry, _capacity)) )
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
  Creates a deep copy of an existing registry. The STATIC_ROWS flag is
  cleared on the copy; all other flags are preserved. Row data and lookup
  entries are duplicated.

Parameter(s):
  _other: the source registry to copy; may be NULL.
  _out:   receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated copy;
  NULL_ARGUMENT if _other or _out is NULL; INVALID_ARGUMENT if an argument is
  outside its domain; NO_MEMORY if an allocation fails. On a failure, *_out
  is NULL.
*/
dj_container_status_t d_registry_new_copy(
    const struct dj_registry* _other,
    struct dj_registry**      _out
)
{
    dj_container_status_t status;
    struct dj_registry*   new_registry;

    if (!_out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    *_out = NULL;

    if (!_other)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    status = d_registry_new_with_capacity(_other->row_size,
                                                _other->count, &new_registry);
    if (d_container_failed(status))
    {
        return status;
    }

    new_registry->flags    = (uint8_t)(_other->flags
                                       & ~D_REGISTRY_FLAG_STATIC_ROWS);
    new_registry->row_free = _other->row_free;

    // copy row data
    if (_other->count > 0 && _other->rows)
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
        if (!d_registry_ensure_lookup_capacity(new_registry,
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
  Creates a new registry pre-populated with rows copied from a raw array.
  The lookup table is automatically rebuilt and sorted after population.

Parameter(s):
  _rows:     pointer to the first element of a contiguous array of user- defined
             row structures. May be NULL only when _count is 0.
  _row_size: the size in bytes of each row structure.
  _count:    the number of rows in the array.
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the newly allocated and
  populated registry; NULL_ARGUMENT if _out is NULL, or _rows is NULL with a
  nonzero _count; INVALID_ARGUMENT if _row_size is 0; NO_MEMORY if an
  allocation fails. On a failure, *_out is NULL.
*/
dj_container_status_t d_registry_new_from_array(
    const void* _rows,
    size_t      _row_size,
    size_t      _count,
    struct dj_registry** _out
)
{
    dj_container_status_t status;
    struct dj_registry*   new_registry;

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

    status = d_registry_new_with_capacity(_row_size, _count, &new_registry);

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


/******************************************************************************
 * LOOKUP / COMPARATORS
 *****************************************************************************/

/*
d_registry_lookup_compare
  qsort/bsearch comparator for lookup entries using case-sensitive key
  comparison.

Parameter(s):
  _a: pointer to the first dj_registry_lookup_entry.
  _b: pointer to the second dj_registry_lookup_entry.
Return:
  Negative if _a < _b, 0 if equal, positive if _a > _b.
*/
int d_registry_lookup_compare(
    const void* _a,
    const void* _b
)
{
    const struct dj_registry_lookup_entry* a =
        (const struct dj_registry_lookup_entry*)_a;
    const struct dj_registry_lookup_entry* b =
        (const struct dj_registry_lookup_entry*)_b;

    return d_registry_keycmp_case_sensitive(a->key, b->key);
}

/*
d_registry_lookup_compare_nocase
  qsort/bsearch comparator for lookup entries using case-insensitive
  (ASCII) key comparison.

Parameter(s):
  _a: pointer to the first dj_registry_lookup_entry.
  _b: pointer to the second dj_registry_lookup_entry.
Return:
  Negative if _a < _b, 0 if equal, positive if _a > _b (ignoring case).
*/
int d_registry_lookup_compare_nocase(
    const void* _a,
    const void* _b
)
{
    const struct dj_registry_lookup_entry* a =
        (const struct dj_registry_lookup_entry*)_a;
    const struct dj_registry_lookup_entry* b =
        (const struct dj_registry_lookup_entry*)_b;

    return d_registry_keycmp_nocase(a->key, b->key);
}

/*
d_registry_sort_lookup
  Sorts the lookup array in ascending key order using qsort. The
  comparison function is selected based on whether the CASE_INSENSITIVE
  flag is set.

Parameter(s):
  _registry: the registry whose lookup array to sort; may be NULL.
Return:
  none.
*/
void d_registry_sort_lookup(
    struct dj_registry* _registry
)
{
    if ( (!_registry)         ||
         (!_registry->lookup) ||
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
  Clears and rebuilds the lookup table from all row keys. Aliases are
  dropped; only canonical keys are re-added. The lookup is sorted after
  rebuilding.

Parameter(s):
  _registry: the registry whose lookup to rebuild; may be NULL.
Return:
  none.
*/
void d_registry_rebuild_lookup(
    struct dj_registry* _registry
)
{
    size_t i;

    if (!_registry)
    {
        return;
    }

    // rebuilds from row keys only (aliases are dropped)
    _registry->lookup_count = 0;

    // ensure capacity for all row keys
    if ( (_registry->count == 0) ||
         (!d_registry_ensure_lookup_capacity(_registry,
                                             _registry->count)) )
    {
        return;
    }

    // populate lookup entries from row keys
    for (i = 0; i < _registry->count; ++i)
    {
        void* row = d_registry_row_ptr(_registry, i);

        _registry->lookup[i].key       = D_REGISTRY_ROW_KEY(row);
        _registry->lookup[i].row_index = i;
    }

    _registry->lookup_count = _registry->count;

    d_registry_sort_lookup(_registry);

    return;
}


/******************************************************************************
 * PRIMARY LOOKUP
 *****************************************************************************/

/*
d_registry_get
  Binary searches the lookup array for the given key and returns a pointer
  to the matching row. This is the primary access method.

Parameter(s):
  _registry: the registry to search; may be NULL.
  _key:      the key (or alias) to look up; may be NULL.
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the matching row; NO if not
  found; NULL_ARGUMENT if _registry, _key or _out is NULL. On a failure or
  NO, *_out is NULL.
*/
dj_container_status_t d_registry_get(
    const struct dj_registry* _registry,
    const char*               _key,
    void**                    _out
)
{
    struct dj_registry_lookup_entry* e;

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

    e = d_registry_find_lookup_entry(_registry, _key);

    if ( (!e) ||
         (e->row_index >= _registry->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    *_out = d_registry_row_ptr(_registry, e->row_index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}


/******************************************************************************
 * ROW MANIPULATION
 *****************************************************************************/

/*
d_internal_registry_insert_at
  Where a new row with _key goes: in a registry kept sorted
(D_REGISTRY_FLAG_SORTED), before the first row whose key sorts after it,
by the registry's case rule; otherwise, and after every row, at the end.

Parameter(s):
  _registry: the registry; not NULL.
  _key:      the new row's key; not NULL.
Return:
  The row index the new row takes.
*/
static size_t
d_internal_registry_insert_at(
    struct dj_registry* _registry,
    const char*         _key
)
{
    const char* row_key;
    size_t      i;
    int         cmp;

    if ( (_registry->flags & D_REGISTRY_FLAG_SORTED) == 0)
    {
        return _registry->count;
    }

    for (i = 0; i < _registry->count; ++i)
    {
        row_key = D_REGISTRY_ROW_KEY(d_registry_row_ptr(_registry, i));
        cmp     = ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                  ? d_registry_keycmp_case_sensitive(_key, row_key)
                  : d_registry_keycmp_nocase(_key, row_key);

        if (cmp < 0)
        {
            return i;
        }
    }

    return _registry->count;
}

/*
d_internal_registry_place_row
  Copies a row into the registry and appends its key's lookup entry, leaving
the lookup unsorted. The caller has checked the row's key (there, and not in
the registry) and made room for one more row and one more lookup entry, so
nothing here can fail.

Parameter(s):
  _registry: the registry; not NULL.
  _row:      the row to copy; not NULL, with a key.
Return:
  none.
*/
static void
d_internal_registry_place_row(
    struct dj_registry* _registry,
    const void*         _row
)
{
    size_t insert_at;
    size_t i;

    insert_at = d_internal_registry_insert_at(_registry,
                                              D_REGISTRY_ROW_KEY(_row));

    // make space in rows if inserting in the middle
    if (insert_at < _registry->count)
    {
        memmove(
            (char*)_registry->rows
                + ((insert_at + 1) * _registry->row_size),
            (char*)_registry->rows
                + (insert_at * _registry->row_size),
            (_registry->count - insert_at) * _registry->row_size
        );

        // shift lookup indices that point at or past the insertion
        for (i = 0; i < _registry->lookup_count; ++i)
        {
            if (_registry->lookup[i].row_index >= insert_at)
            {
                _registry->lookup[i].row_index += 1;
            }
        }
    }

    // copy the row into the array
    memcpy(d_registry_row_ptr(_registry, insert_at),
           _row,
           _registry->row_size);

    _registry->count += 1;

    // add canonical lookup entry
    _registry->lookup[_registry->lookup_count].key =
        D_REGISTRY_ROW_KEY(
            d_registry_row_ptr(_registry, insert_at));
    _registry->lookup[_registry->lookup_count].row_index = insert_at;
    _registry->lookup_count += 1;

    return;
}

/*
d_registry_add
  Adds a new row to the registry. The row is copied into the internal
  array and a canonical lookup entry is created for its key. Duplicate
  keys are rejected.

Parameter(s):
  _registry: the registry to add the row to; may be NULL.
  _row:      pointer to the user-defined row to copy; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the row was added; NULL_ARGUMENT if _registry or
  _row is NULL; INVALID_ARGUMENT if the row has no key; NO_MEMORY if an
  allocation fails; DUPLICATE if the key or alias is already there; FROZEN if
  the registry is frozen.
*/
dj_container_status_t d_registry_add(
    struct dj_registry* _registry,
    const void*         _row
)
{
    const char* key;

    if ( (!_registry) ||
         (!_row) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    key = D_REGISTRY_ROW_KEY(_row);

    // a row without a key cannot be registered
    if (!key)
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // reject duplicate keys
    if (d_container_yes(d_registry_contains(_registry, key)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_DUPLICATE);
    }

    // ensure row and lookup capacity
    if (!d_registry_ensure_row_capacity(_registry,
                                        _registry->count + 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    if (!d_registry_ensure_lookup_capacity(_registry,
                                           _registry->lookup_count + 1))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    d_internal_registry_place_row(_registry, _row);
    d_registry_sort_lookup(_registry);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_internal_registry_batch_is_atomic
  Resolves how a batch ends: the call's mode, then the registry's batch
flags (BATCH_ATOMIC before BATCH_PARTIAL), then the knob
D_CFG_CONTAINER_BATCH_ATOMIC.

Parameter(s):
  _registry: the registry; not NULL.
  _mode:     the call's mode; one of enum dj_container_batch.
Return:
  A boolean value corresponding to either:
  - true, if the batch is all or nothing, or
  - false, if it keeps what it added before a failure.
*/
static bool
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

/*
d_internal_registry_check_batch
  Checks a batch's keys before any of them is added: each must be there, not
in the registry as a key or an alias, and not twice in the batch, by the
registry's case rule. The code is the one the first key that would fail, in
the batch's order, would get from a one-at-a-time add.

Parameter(s):
  _registry: the registry; not NULL.
  _entries:  the batch's keys, each with its place in the batch as its
             row_index; sorted by this function.
  _count:    the number of entries; at least 1.
  _missing:  the code for a missing key: INVALID_ARGUMENT for a row,
             NULL_ARGUMENT for an alias.
Return:
  D_CONTAINER_STATUS_OK if every key can be added; _missing if a key is
  NULL; DUPLICATE if a key is in the registry or twice in the batch.
*/
static dj_container_status_t
d_internal_registry_check_batch(
    const struct dj_registry*        _registry,
    struct dj_registry_lookup_entry* _entries,
    size_t                           _count,
    enum dj_container_status         _missing
)
{
    enum dj_container_status code;
    size_t                   first;
    size_t                   i;
    size_t                   j;
    size_t                   k;
    size_t                   low;
    size_t                   second;
    int                    (*keycmp)(const char*, const char*);

    first  = _count;
    code   = D_CONTAINER_STATUS_OK;
    keycmp = ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
             ? d_registry_keycmp_case_sensitive
             : d_registry_keycmp_nocase;

    // a key that is missing, or already in the registry
    for (i = 0; i < _count; ++i)
    {
        if (!_entries[i].key)
        {
            first = i;
            code  = _missing;

            break;
        }

        if (d_container_yes(d_registry_contains(_registry, _entries[i].key)))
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
        qsort(_entries,
              _count,
              sizeof(struct dj_registry_lookup_entry),
              ((_registry->flags & D_REGISTRY_FLAG_CASE_INSENSITIVE) == 0)
                  ? d_registry_lookup_compare
                  : d_registry_lookup_compare_nocase);

        for (i = 0; i < _count; i = j)
        {
            // the run of equal keys from i
            j = i + 1;

            while ( (j < _count) &&
                    (_entries[i].key) &&
                    (keycmp(_entries[i].key, _entries[j].key) == 0) )
            {
                ++j;
            }

            if ( (!_entries[i].key) ||
                 (j - i < 2) )
            {
                continue;
            }

            // the run's two earliest places in the batch
            low    = _count;
            second = _count;

            for (k = i; k < j; ++k)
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
D_CONTAINER_BATCH_DEFAULT: all or nothing unless the registry's flags or
the knob D_CFG_CONTAINER_BATCH_ATOMIC say otherwise.

Parameter(s):
  _registry: the registry to add rows to; may be NULL.
  _rows:     pointer to a contiguous array of row structures; may be NULL.
  _count:    the number of rows to add.
Return:
  D_CONTAINER_STATUS_OK if all rows were added; NULL_ARGUMENT if _registry is
  NULL, or _rows is NULL with a nonzero _count; INVALID_ARGUMENT if a row has
  no key; NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a
  count does not fit; DUPLICATE if a key is already there, or twice in the
  batch; FROZEN if the registry is frozen. A failure changes nothing, unless
  the batch keeps what it added (D_REGISTRY_FLAG_BATCH_PARTIAL, or the knob at
  0).
*/
dj_container_status_t d_registry_add_rows(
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

/*
d_registry_add_rows_with
  Adds multiple rows to the registry, ending a failure partway as _mode
says. All or nothing (D_CONTAINER_BATCH_ATOMIC) checks every row's key, in
the registry and in the batch, and makes room for all of them before adding
any, so a failure changes nothing. One at a time
(D_CONTAINER_BATCH_PARTIAL) adds each row with d_registry_add and stops at
the first that fails, keeping the rows before it.
D_CONTAINER_BATCH_DEFAULT takes the registry's batch flags, then the knob
D_CFG_CONTAINER_BATCH_ATOMIC.

Parameter(s):
  _registry: the registry to add rows to; may be NULL.
  _rows:     pointer to a contiguous array of row structures; may be NULL.
  _count:    the number of rows to add.
  _mode:     how a failure partway ends; one of enum dj_container_batch.
  _added:    if not NULL, receives the number of rows added: all of them,
             or, on a failure, 0 all or nothing and the rows before the
             failure one at a time.
Return:
  D_CONTAINER_STATUS_OK if all rows were added; NULL_ARGUMENT if _registry is
  NULL, or _rows is NULL with a nonzero _count; INVALID_ARGUMENT if _mode is
  not a batch mode, or a row has no key; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit; DUPLICATE if a key is
  already there, or twice in the batch; FROZEN if the registry is frozen. All
  or nothing, a failure changes nothing.
*/
dj_container_status_t d_registry_add_rows_with(
    struct dj_registry*     _registry,
    const void*             _rows,
    size_t                  _count,
    enum dj_container_batch _mode,
    size_t*                 _added
)
{
    dj_container_status_t            status;
    struct dj_registry_lookup_entry* entries;
    size_t                           bytes;
    size_t                           needed_rows;
    size_t                           needed_lookup;
    size_t                           i;

    if (_added)
    {
        *_added = 0;
    }

    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (_mode != D_CONTAINER_BATCH_DEFAULT) &&
         (_mode != D_CONTAINER_BATCH_ATOMIC) &&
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
    if (!d_internal_registry_batch_is_atomic(_registry, _mode))
    {
        for (i = 0; i < _count; ++i)
        {
            status = d_registry_add(
                         _registry,
                         (const char*)_rows + (i * _registry->row_size));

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

    // all or nothing: check the whole batch first
    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    if ( (d_ckd_add(&needed_rows, _registry->count, _count)) ||
         (d_ckd_add(&needed_lookup, _registry->lookup_count, _count)) ||
         (d_ckd_mul(&bytes, _count, sizeof(struct dj_registry_lookup_entry))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    entries = malloc(bytes);

    if (!entries)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (i = 0; i < _count; ++i)
    {
        entries[i].key       = D_REGISTRY_ROW_KEY(
                                   (const char*)_rows
                                   + (i * _registry->row_size));
        entries[i].row_index = i;
    }

    status = d_internal_registry_check_batch(
                 _registry,
                 entries,
                 _count,
                 D_CONTAINER_STATUS_INVALID_ARGUMENT);
    free(entries);

    if (d_container_failed(status))
    {
        return status;
    }

    // room for all of them, so that adding cannot fail
    if ( (!d_registry_ensure_row_capacity(_registry, needed_rows)) ||
         (!d_registry_ensure_lookup_capacity(_registry, needed_lookup)) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (i = 0; i < _count; ++i)
    {
        d_internal_registry_place_row(
            _registry,
            (const char*)_rows + (i * _registry->row_size));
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
  Overwrites the data of an existing row identified by key. The canonical
  key stored in the row is preserved; only non-key fields are updated.

Parameter(s):
  _registry: the registry containing the row; may be NULL.
  _key:      the key identifying the row to update; may be NULL.
  _row:      pointer to the replacement row data; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the row was found and updated; NO if the key is
  not there; NULL_ARGUMENT if _registry, _key or _row is NULL; FROZEN if the
  registry is frozen.
*/
dj_container_status_t d_registry_set(
    struct dj_registry* _registry,
    const char*         _key,
    const void*         _row
)
{
    struct dj_registry_lookup_entry* e;
    void*                          dst;
    const char*                    existing_key;

    if ( (!_registry) ||
         (!_key)      ||
         (!_row) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    e = d_registry_find_lookup_entry(_registry, _key);

    if ( (!e) ||
         (e->row_index >= _registry->count) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    dst = d_registry_row_ptr(_registry, e->row_index);

    // preserve the canonical key (don't allow key changes via set)
    existing_key = D_REGISTRY_ROW_KEY(dst);

    memcpy(dst, _row, _registry->row_size);
    *((const char**)dst) = existing_key;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_remove_at
  Removes the row at the specified index. Row destructor is called if
  the OWNS_ROWS flag is set. Remaining rows are shifted down and lookup
  indices are adjusted accordingly.

Parameter(s):
  _registry: the registry to remove from; may be NULL.
  _index:    the zero-based index of the row to remove.
Return:
  D_CONTAINER_STATUS_OK if the row was removed; NULL_ARGUMENT if _registry is
  NULL; INDEX_RANGE if an index or a range is past the end; FROZEN if the
  registry is frozen.
*/
dj_container_status_t d_registry_remove_at(
    struct dj_registry* _registry,
    size_t              _index
)
{
    size_t i;
    size_t w;

    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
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
        _registry->row_free(d_registry_row_ptr(_registry, _index));
    }

    // shift rows down
    if (_index + 1 < _registry->count)
    {
        memmove(
            (char*)_registry->rows
                + (_index * _registry->row_size),
            (char*)_registry->rows
                + ((_index + 1) * _registry->row_size),
            (_registry->count - (_index + 1)) * _registry->row_size
        );
    }

    _registry->count -= 1;

    // remove lookup entries pointing to this row, shift indices above
    w = 0;

    for (i = 0; i < _registry->lookup_count; ++i)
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
  Removes the row identified by key. Locates the row via lookup and
  delegates to d_registry_remove_at.

Parameter(s):
  _registry: the registry to remove from; may be NULL.
  _key:      the key (or alias) identifying the row; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the row was found and removed; NO if the key is
  not there; NULL_ARGUMENT if _registry or _key is NULL; INDEX_RANGE if an
  index or a range is past the end; FROZEN if the registry is frozen.
*/
dj_container_status_t d_registry_remove(
    struct dj_registry* _registry,
    const char*         _key
)
{
    struct dj_registry_lookup_entry* e;

    if ( (!_registry) ||
         (!_key) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    e = d_registry_find_lookup_entry(_registry, _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    return d_registry_remove_at(_registry, e->row_index);
}

/*
d_registry_clear
  Removes all rows and lookup entries from the registry without freeing
  the underlying arrays. Capacity is preserved for reuse. If the
  OWNS_ROWS flag is set, row_free is called for each row before clearing.

Parameter(s):
  _registry: the registry to clear; may be NULL.
Return:
  none.
*/
void d_registry_clear(
    struct dj_registry* _registry
)
{
    size_t i;

    if (!_registry)
    {
        return;
    }

    // static registry tables are immutable; just drop the lookup view
    if (d_registry_is_static(_registry))
    {
        _registry->lookup_count = 0;

        return;
    }

    // call row destructors if OWNS_ROWS is set
    if ( ((_registry->flags & D_REGISTRY_FLAG_OWNS_ROWS) != 0) &&
         (_registry->row_free) )
    {
        for (i = 0; i < _registry->count; ++i)
        {
            _registry->row_free(d_registry_row_ptr(_registry, i));
        }
    }

    _registry->count        = 0;
    _registry->lookup_count = 0;

    return;
}


/******************************************************************************
 * ALIASES
 *****************************************************************************/

/*
d_registry_add_alias
  Adds an alias for an existing row key. The alias is a new lookup entry
  pointing to the same row index as the canonical key. The alias must not
  already exist as a key or alias.

Parameter(s):
  _registry: the registry to modify; may be NULL.
  _key:      the existing canonical key to alias; may be NULL.
  _alias:    the alias string to add; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the alias was added; NO if the key is not there;
  NULL_ARGUMENT if _registry, _key or _alias is NULL; NO_MEMORY if an
  allocation fails; DUPLICATE if the key or alias is already there; FROZEN if
  the registry is frozen.
*/
dj_container_status_t d_registry_add_alias(
    struct dj_registry* _registry,
    const char*         _key,
    const char*         _alias
)
{
    struct dj_registry_lookup_entry* e;
    size_t row_index;

    if ( (!_registry) ||
         (!_key)      ||
         (!_alias) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    // frozen registries reject all modifications
    if (d_registry_is_frozen(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    // find the canonical key
    e = d_registry_find_lookup_entry(_registry, _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    row_index = e->row_index;

    // reject if alias string already in use
    if (d_container_yes(d_registry_contains(_registry, _alias)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_DUPLICATE);
    }

    // ensure lookup capacity for the new entry
    if (!d_registry_ensure_lookup_capacity(_registry,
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
  Adds multiple aliases for a single key, as d_registry_add_aliases_with
does with D_CONTAINER_BATCH_DEFAULT: all or nothing unless the registry's
flags or the knob D_CFG_CONTAINER_BATCH_ATOMIC say otherwise.

Parameter(s):
  _registry: the registry to modify; may be NULL.
  _key:      the canonical key to alias; may be NULL.
  _aliases:  array of alias strings; may be NULL.
  _count:    the number of aliases in the array.
Return:
  D_CONTAINER_STATUS_OK if all aliases were added; NO if the key is not there;
  NULL_ARGUMENT if _registry, _key or an alias is NULL, or _aliases is NULL
  with a nonzero _count; NO_MEMORY if an allocation fails; OVERFLOW if a size
  computed from a count does not fit; DUPLICATE if an alias is already there,
  or twice in the batch; FROZEN if the registry is frozen. A failure or NO
  changes nothing, unless the batch keeps what it added
  (D_REGISTRY_FLAG_BATCH_PARTIAL, or the knob at 0).
*/
dj_container_status_t d_registry_add_aliases(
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

/*
d_registry_add_aliases_with
  Adds multiple aliases for a single key, ending a failure partway as _mode
says. All or nothing (D_CONTAINER_BATCH_ATOMIC) checks the key and every
alias, in the registry and in the batch, and makes room for all of them
before adding any, so a failure changes nothing. One at a time
(D_CONTAINER_BATCH_PARTIAL) adds each alias with d_registry_add_alias and
stops at the first not added, keeping the aliases before it.
D_CONTAINER_BATCH_DEFAULT takes the registry's batch flags, then the knob
D_CFG_CONTAINER_BATCH_ATOMIC.

Parameter(s):
  _registry: the registry to modify; may be NULL.
  _key:      the canonical key to alias; may be NULL.
  _aliases:  array of alias strings; may be NULL.
  _count:    the number of aliases in the array.
  _mode:     how a failure partway ends; one of enum dj_container_batch.
  _added:    if not NULL, receives the number of aliases added: all of them,
             or, on a failure or NO, 0 all or nothing and the aliases before
             the one not added one at a time.
Return:
  D_CONTAINER_STATUS_OK if all aliases were added; NO if the key is not there;
  NULL_ARGUMENT if _registry, _key or an alias is NULL, or _aliases is NULL
  with a nonzero _count; INVALID_ARGUMENT if _mode is not a batch mode;
  NO_MEMORY if an allocation fails; OVERFLOW if a size computed from a count
  does not fit; DUPLICATE if an alias is already there, or twice in the batch;
  FROZEN if the registry is frozen. All or nothing, a failure or NO changes
  nothing.
*/
dj_container_status_t d_registry_add_aliases_with(
    struct dj_registry*     _registry,
    const char*             _key,
    const char**            _aliases,
    size_t                  _count,
    enum dj_container_batch _mode,
    size_t*                 _added
)
{
    dj_container_status_t            status;
    struct dj_registry_lookup_entry* e;
    struct dj_registry_lookup_entry* entries;
    size_t                           bytes;
    size_t                           needed_lookup;
    size_t                           row_index;
    size_t                           i;

    if (_added)
    {
        *_added = 0;
    }

    if ( (!_registry) ||
         (!_key) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if ( (_mode != D_CONTAINER_BATCH_DEFAULT) &&
         (_mode != D_CONTAINER_BATCH_ATOMIC) &&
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
    if (!d_internal_registry_batch_is_atomic(_registry, _mode))
    {
        for (i = 0; i < _count; ++i)
        {
            status = d_registry_add_alias(_registry, _key, _aliases[i]);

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

    // all or nothing: check the whole batch first
    if (d_registry_is_frozen(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    e = d_registry_find_lookup_entry(_registry, _key);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    row_index = e->row_index;

    if ( (d_ckd_add(&needed_lookup, _registry->lookup_count, _count)) ||
         (d_ckd_mul(&bytes, _count, sizeof(struct dj_registry_lookup_entry))) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    entries = malloc(bytes);

    if (!entries)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (i = 0; i < _count; ++i)
    {
        entries[i].key       = _aliases[i];
        entries[i].row_index = i;
    }

    status = d_internal_registry_check_batch(
                 _registry,
                 entries,
                 _count,
                 D_CONTAINER_STATUS_NULL_ARGUMENT);
    free(entries);

    if (d_container_failed(status))
    {
        return status;
    }

    // room for all of them, so that adding cannot fail
    if (!d_registry_ensure_lookup_capacity(_registry, needed_lookup))
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (i = 0; i < _count; ++i)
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
  Removes an alias entry from the lookup table. Canonical keys cannot be
  removed via this function; use d_registry_remove instead.

Parameter(s):
  _registry: the registry to modify; may be NULL.
  _alias:    the alias string to remove; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the alias was found and removed; NO if the key is
  not there; NULL_ARGUMENT if _registry or _alias is NULL; INVALID_ARGUMENT
  if an argument is outside its domain; FROZEN if the registry is frozen.
*/
dj_container_status_t d_registry_remove_alias(
    struct dj_registry* _registry,
    const char*         _alias
)
{
    struct dj_registry_lookup_entry* e;
    size_t i;
    size_t idx;

    if ( (!_registry) ||
         (!_alias) )
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    e = d_registry_find_lookup_entry(_registry, _alias);

    if (!e)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO);
    }

    // don't remove canonical keys via remove_alias
    if (d_registry_lookup_entry_is_canonical(_registry, e))
    {
        return d_container_status_of(D_CONTAINER_STATUS_INVALID_ARGUMENT);
    }

    // shift remaining entries down
    idx = (size_t)(e - _registry->lookup);

    for (i = idx + 1; i < _registry->lookup_count; ++i)
    {
        _registry->lookup[i - 1] = _registry->lookup[i];
    }

    _registry->lookup_count -= 1;

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_clear_aliases
  Removes all alias entries from the lookup table, keeping only canonical
  key entries. The lookup is re-sorted after pruning.

Parameter(s):
  _registry: the registry to modify; may be NULL.
Return:
  none.
*/
void d_registry_clear_aliases(
    struct dj_registry* _registry
)
{
    size_t i;
    size_t w;

    if (!_registry)
    {
        return;
    }

    if (d_registry_is_frozen(_registry))
    {
        return;
    }

    // compact: keep only canonical entries
    w = 0;

    for (i = 0; i < _registry->lookup_count; ++i)
    {
        if (d_registry_lookup_entry_is_canonical(_registry,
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

Parameter(s):
  _registry: the registry to query; may be NULL.
Return:
  The number of alias entries, or 0 if _registry is NULL.
*/
size_t d_registry_alias_count(
    const struct dj_registry* _registry
)
{
    size_t i;
    size_t n;

    n = 0;

    if (!_registry)
    {
        return 0;
    }

    for (i = 0; i < _registry->lookup_count; ++i)
    {
        if (!d_registry_lookup_entry_is_canonical(_registry,
                                                   &_registry->lookup[i]))
        {
            n += 1;
        }
    }

    return n;
}


/******************************************************************************
 * QUERIES
 *****************************************************************************/

/*
d_registry_contains
  Checks whether a key or alias exists in the registry.

Parameter(s):
  _registry: the registry to search; must not be NULL.
  _key:      the key or alias to look up; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK if the key or alias is in the registry; NO if it
  is not; NULL_ARGUMENT if _registry or _key is NULL.
*/
dj_container_status_t d_registry_contains(
    const struct dj_registry* _registry,
    const char*               _key
)
{
    size_t found_index;

    return d_registry_index_of(_registry, _key, &found_index);
}

/*
d_registry_index_of
  Returns the row index associated with a key or alias.

Parameter(s):
  _registry: the registry to search; must not be NULL.
  _key:      the key or alias to look up; must not be NULL.
  _out:      receives the row's zero-based index.
Return:
  D_CONTAINER_STATUS_OK, with *_out the row's index, if the key or alias is
  in the registry; NO if it is not; NULL_ARGUMENT if _registry, _key or
  _out is NULL. *_out is 0 unless the status is OK.
*/
dj_container_status_t d_registry_index_of(
    const struct dj_registry* _registry,
    const char*               _key,
    size_t*                   _out
)
{
    struct dj_registry_lookup_entry* e;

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

    e = d_registry_find_lookup_entry(_registry, _key);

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

Parameter(s):
  _registry: the registry to access; may be NULL.
  _index:    the zero-based row index.
  _out:      receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the row; NULL_ARGUMENT if
  _registry or _out is NULL; INDEX_RANGE if an index or a range is past the
  end. On a failure, *_out is NULL.
*/
dj_container_status_t d_registry_at(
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

    *_out = d_registry_row_ptr(_registry, _index);

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_count
  Returns the number of rows currently stored in the registry.

Parameter(s):
  _registry: the registry to query; may be NULL.
Return:
  The row count, or 0 if _registry is NULL.
*/
size_t d_registry_count(
    const struct dj_registry* _registry
)
{
    return _registry ? _registry->count : 0;
}

/*
d_registry_capacity
  Returns the current allocated row capacity of the registry.

Parameter(s):
  _registry: the registry to query; may be NULL.
Return:
  The row capacity, or 0 if _registry is NULL.
*/
size_t d_registry_capacity(
    const struct dj_registry* _registry
)
{
    return _registry ? _registry->capacity : 0;
}

/*
d_registry_is_empty
  Checks whether the registry contains zero rows.

Parameter(s):
  _registry: the registry to query; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if _registry is NULL; NO if not; NULL_ARGUMENT if
  _registry is NULL.
*/
dj_container_status_t d_registry_is_empty(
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


/******************************************************************************
 * ITERATORS
 *****************************************************************************/

/*
d_registry_iterator_new
  Creates a new unfiltered iterator starting at row 0.

Parameter(s):
  _registry: the registry to iterate over; may be NULL.
Return:
  A dj_registry_iterator value with current set to 0 and no filter.
*/
struct dj_registry_iterator d_registry_iterator_new(
    struct dj_registry* _registry
)
{
    struct dj_registry_iterator it;

    it.registry   = _registry;
    it.current    = 0;
    it.filter     = NULL;
    it.filter_ctx = NULL;

    return it;
}

/*
d_registry_iterator_filtered
  Creates a new filtered iterator starting at row 0. Only rows that pass
  the predicate function will be yielded by iterator_next.

Parameter(s):
  _registry: the registry to iterate over; may be NULL.
  _filter:   predicate function that must return true for a row to be yielded;
             may be NULL (equivalent to no filter).
  _context:  opaque context pointer passed to _filter; may be NULL.
Return:
  A dj_registry_iterator value with the filter and context stored.
*/
struct dj_registry_iterator d_registry_iterator_filtered(
    struct dj_registry*       _registry,
    fn_registry_row_predicate _filter,
    const void*               _context
)
{
    struct dj_registry_iterator it;

    it.registry   = _registry;
    it.current    = 0;
    it.filter     = _filter;
    it.filter_ctx = _context;

    return it;
}

/*
d_registry_iterator_has_next
  Checks whether the iterator has any remaining rows to yield. For
  filtered iterators, this scans ahead to find the next matching row.

Parameter(s):
  _iter: the iterator to check; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if at least one more row can be yielded, false
  otherwise; NO if not; NULL_ARGUMENT if _iter is NULL.
*/
dj_container_status_t d_registry_iterator_has_next(
    const struct dj_registry_iterator* _iter
)
{
    size_t i;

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
    for (i = _iter->current; i < _iter->registry->count; ++i)
    {
        void* row = d_registry_row_ptr(_iter->registry, i);

        if (_iter->filter(row, _iter->filter_ctx))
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

Parameter(s):
  _iter: the iterator to advance; may be NULL.
  _out:  receives the next row, or NULL.
Return:
  D_CONTAINER_STATUS_OK, or the failure: NULL_ARGUMENT, or EMPTY when the
  iterator is at its end.
*/
dj_container_status_t d_registry_iterator_next(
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
        void* row = d_registry_row_ptr(_iter->registry,
                                        _iter->current);
        _iter->current += 1;

        if ( (!_iter->filter) ||
             (_iter->filter(row, _iter->filter_ctx)) )
        {
            *_out = row;

            return d_container_status_of(D_CONTAINER_STATUS_OK);
        }
    }

    return d_container_status_of(D_CONTAINER_STATUS_EMPTY);
}

/*
d_registry_iterator_reset
  Resets the iterator's current position back to 0, allowing re-iteration
  from the beginning. The filter and context are preserved.

Parameter(s):
  _iter: the iterator to reset; may be NULL.
Return:
  none.
*/
void d_registry_iterator_reset(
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
  Visits every row in the registry by calling the visitor function. The
  visitor may return false to stop iteration early.

Parameter(s):
  _registry: the registry to iterate; may be NULL.
  _visitor:  callback invoked for each row; may be NULL.
  _context:  opaque context pointer passed to _visitor; may be NULL.
Return:
  none.
*/
void d_registry_foreach(
    struct dj_registry*     _registry,
    fn_registry_row_visitor _visitor,
    void*                   _context
)
{
    size_t i;

    if ( (!_registry) ||
         (!_visitor) )
    {
        return;
    }

    for (i = 0; i < _registry->count; ++i)
    {
        void* row = d_registry_row_ptr(_registry, i);

        if (!_visitor(row, _context))
        {
            break;
        }
    }

    return;
}

/*
d_registry_foreach_if
  Visits rows that match a predicate by calling the visitor function. If
  the predicate is NULL, all rows are visited. The visitor may return
  false to stop iteration early.

Parameter(s):
  _registry:  the registry to iterate; may be NULL.
  _predicate: filter function; rows that return false are skipped. May be NULL
              to visit all rows.
  _pred_ctx:  opaque context for the predicate; may be NULL.
  _visitor:   callback invoked for each matching row; may be NULL.
  _visit_ctx: opaque context for the visitor; may be NULL.
Return:
  none.
*/
void d_registry_foreach_if(
    struct dj_registry*       _registry,
    fn_registry_row_predicate _predicate,
    const void*               _pred_ctx,
    fn_registry_row_visitor   _visitor,
    void*                     _visit_ctx
)
{
    size_t i;

    if ( (!_registry) ||
         (!_visitor) )
    {
        return;
    }

    for (i = 0; i < _registry->count; ++i)
    {
        void* row = d_registry_row_ptr(_registry, i);

        // skip rows that don't match the predicate
        if ( (_predicate) &&
             (!_predicate(row, _pred_ctx)) )
        {
            continue;
        }

        // stop early if visitor returns false
        if (!_visitor(row, _visit_ctx))
        {
            break;
        }
    }

    return;
}


/******************************************************************************
 * UTILITIES
 *****************************************************************************/

/*
d_registry_reserve
  Ensures the row array has at least _capacity slots. Does not shrink.

Parameter(s):
  _registry: the registry to reserve capacity for; may be NULL.
  _capacity: the minimum required row capacity.
Return:
  D_CONTAINER_STATUS_OK if capacity was already sufficient; NULL_ARGUMENT if
  _registry is NULL; NO_MEMORY if an allocation fails; FROZEN if the registry
  is frozen.
*/
dj_container_status_t d_registry_reserve(
    struct dj_registry* _registry,
    size_t              _capacity
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    if (_capacity <= _registry->capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_container_status_of(
               d_registry_ensure_row_capacity(_registry, _capacity)
                   ? D_CONTAINER_STATUS_OK
                   : D_CONTAINER_STATUS_NO_MEMORY);
}

/*
d_registry_reserve_lookup
  Ensures the lookup array has at least _capacity slots. Does not shrink.

Parameter(s):
  _registry: the registry to reserve lookup capacity for; may be NULL.
  _capacity: the minimum required lookup capacity.
Return:
  D_CONTAINER_STATUS_OK if capacity was already sufficient; NULL_ARGUMENT if
  _registry is NULL; NO_MEMORY if an allocation fails; FROZEN if the registry
  is frozen.
*/
dj_container_status_t d_registry_reserve_lookup(
    struct dj_registry* _registry,
    size_t              _capacity
)
{
    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    if (_capacity <= _registry->lookup_capacity)
    {
        return d_container_status_of(D_CONTAINER_STATUS_OK);
    }

    return d_container_status_of(
               d_registry_ensure_lookup_capacity(_registry, _capacity)
                   ? D_CONTAINER_STATUS_OK
                   : D_CONTAINER_STATUS_NO_MEMORY);
}

/*
d_registry_shrink_to_fit
  Reduces the row and lookup array allocations to exactly match their
  current counts.

Parameter(s):
  _registry: the registry to shrink; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if shrink succeeded (or no shrinking was needed);
  NULL_ARGUMENT if _registry is NULL; NO_MEMORY if an allocation fails;
  OVERFLOW if a size computed from a count does not fit; FROZEN if the
  registry is frozen.
*/
dj_container_status_t d_registry_shrink_to_fit(
    struct dj_registry* _registry
)
{
    void*                           rows_new;
    struct dj_registry_lookup_entry* lookup_new;

    if (!_registry)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NULL_ARGUMENT);
    }

    if (d_registry_is_frozen(_registry) ||
        d_registry_is_static(_registry))
    {
        return d_container_status_of(D_CONTAINER_STATUS_FROZEN);
    }

    // shrink row array
    if (_registry->capacity > _registry->count)
    {
        size_t bytes = 0;

        // fewer rows than the capacity fit; a size that wraps means a
        // corrupt count
        if (d_ckd_mul(&bytes, _registry->count, _registry->row_size))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        rows_new = realloc(_registry->rows, bytes);

        if (_registry->count != 0 && !rows_new)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        _registry->rows     = rows_new;
        _registry->capacity = _registry->count;
    }

    // shrink lookup array
    if (_registry->lookup_capacity > _registry->lookup_count)
    {
        size_t bytes = 0;

        // fewer entries than the capacity fit; a size that wraps means a
        // corrupt count
        if (d_ckd_mul(&bytes,
                      _registry->lookup_count,
                      sizeof(struct dj_registry_lookup_entry)))
        {
            return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
        }

        lookup_new = (struct dj_registry_lookup_entry*)realloc(
            _registry->lookup,
            bytes
        );

        if (_registry->lookup_count != 0 && !lookup_new)
        {
            return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
        }

        _registry->lookup          = lookup_new;
        _registry->lookup_capacity = _registry->lookup_count;
    }

    return d_container_status_of(D_CONTAINER_STATUS_OK);
}

/*
d_registry_freeze
  Sets the FROZEN flag, preventing all modifications to the registry.

Parameter(s):
  _registry: the registry to freeze; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the flag was set (or was already set);
  NULL_ARGUMENT if _registry is NULL.
*/
dj_container_status_t d_registry_freeze(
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

Parameter(s):
  _registry: the registry to thaw; may be NULL.
Return:
  D_CONTAINER_STATUS_OK if the flag was cleared (or was already clear);
  NULL_ARGUMENT if _registry is NULL.
*/
dj_container_status_t d_registry_thaw(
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
  (including aliases). The caller is responsible for freeing the returned
  array.

Parameter(s):
  _registry:  the registry to query; may be NULL.
  _out_count: pointer to receive the number of keys; may be NULL.
  _out:       receives the result; must not be NULL.
Return:
  D_CONTAINER_STATUS_OK, with *_out pointing to the new array of key string
  pointers, or NULL with a count of 0 for an empty registry; NULL_ARGUMENT
  if _registry or _out is NULL; NO_MEMORY if an allocation fails; OVERFLOW
  if a size computed from a count does not fit. On a failure, *_out is NULL.
*/
dj_container_status_t d_registry_get_all_keys(
    const struct dj_registry* _registry,
    size_t*                   _out_count,
    const char***             _out
)
{
    const char** out;
    size_t       i;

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
    if (d_ckd_mul(&bytes, _registry->lookup_count, sizeof(const char*)))
    {
        return d_container_status_of(D_CONTAINER_STATUS_OVERFLOW);
    }

    out = malloc(bytes);

    if (!out)
    {
        return d_container_status_of(D_CONTAINER_STATUS_NO_MEMORY);
    }

    for (i = 0; i < _registry->lookup_count; ++i)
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


/******************************************************************************
 * DESTRUCTOR
 *****************************************************************************/

/*
d_registry_free
  Frees a registry and all associated memory. If the OWNS_ROWS flag is
  set, row_free is called for each row via d_registry_clear. Static
  registries only free the dj_registry struct itself, not the row or
  lookup arrays.

Parameter(s):
  _registry: the registry to free; may be NULL.
Return:
  none.
*/
void d_registry_free(
    struct dj_registry* _registry
)
{
    if (!_registry)
    {
        return;
    }

    if (!d_registry_is_static(_registry))
    {
        d_registry_clear(_registry);
        free(_registry->rows);
        free(_registry->lookup);
    }

    free(_registry);

    return;
}
