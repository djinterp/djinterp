/*******************************************************************************
* djinterp [parse]                                                        pool.c
*
*   Definitions for the non-inline declarations in pool.h.
*
*
* path:      /src/djinterp/modules/parse/c/pool.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.12
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/parse/c/pool.h"  // corresponding header
// std
#include <string.h>  // memset, memcpy, memcmp, strlen
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"                // d_ckd_mul
#include "../../../../../inc/djinterp/modules/parse/c/storage.h"  // d_parse_grow
#if (D_INTERNAL_PARSE_POOL_HEAP == 1)
#include <stdlib.h>  // malloc, free
#endif  // D_INTERNAL_PARSE_POOL_HEAP


// D_INTERNAL_POOL_FNV_BASIS
//   constant: FNV-1a's 64-bit offset basis, where every digest starts.
#define D_INTERNAL_POOL_FNV_BASIS  1469598103934665603ULL

// D_INTERNAL_POOL_FNV_PRIME
//   constant: FNV-1a's 64-bit prime, by which each folded value is multiplied.
#define D_INTERNAL_POOL_FNV_PRIME  1099511628211ULL

/*
d_parse_pool_init
  Both arrays are optional and independent. A pool with neither is valid: it
interns nothing and every intern reports D_PARSE_POOL_NONE, which is the right
answer for a family whose instructions carry no variable operands.
*/
void
d_parse_pool_init(
    struct dj_parse_pool*       _pool,
    char*                       _bytes,
    uint32_t                    _byte_capacity,
    struct dj_parse_pool_entry* _entries,
    uint32_t                    _entry_capacity
)
{
    if (!_pool)
    {
        return;
    }

    memset(_pool,
           0,
           sizeof(*_pool));

    _pool->bytes          = _bytes;
    _pool->capacity       = (_bytes != NULL) ? _byte_capacity : 0u;
    _pool->entries        = _entries;
    _pool->entry_capacity = (_entries != NULL) ? _entry_capacity : 0u;

    return;
}

#if (D_INTERNAL_PARSE_POOL_HEAP == 1)

/*
d_parse_pool_init_heap
  Starts from d_parse_pool_init with no storage. Zero capacities take
D_PARSE_POOL_DEFAULT_BYTES and D_PARSE_POOL_DEFAULT_ENTRIES; the table's size is
checked for overflow, and a failed second allocation frees the first, so failure
leaves the pool empty.
*/
int
d_parse_pool_init_heap(
    struct dj_parse_pool* _pool,
    uint32_t              _byte_capacity,
    uint32_t              _entry_capacity
)
{
    if (!_pool)
    {
        return -1;
    }

    d_parse_pool_init(_pool,
                      NULL,
                      0u,
                      NULL,
                      0u);

    const uint32_t bytes = (_byte_capacity > 0u)
                           ? _byte_capacity
                           : (uint32_t)D_PARSE_POOL_DEFAULT_BYTES;
    const uint32_t slots = (_entry_capacity > 0u)
                           ? _entry_capacity
                           : (uint32_t)D_PARSE_POOL_DEFAULT_ENTRIES;

    size_t table_bytes = 0u;

    // refuse a size that does not fit in a size_t
    if (d_ckd_mul(&table_bytes,
                  (size_t)slots,
                  sizeof(struct dj_parse_pool_entry)))
    {
        return -1;
    }

    char* store = (char*)malloc((size_t)bytes);

    // check if the blob allocation was successful
    if (!store)
    {
        return -1;
    }

    struct dj_parse_pool_entry* table =
        (struct dj_parse_pool_entry*)malloc(table_bytes);

    // check if the table allocation was successful
    if (!table)
    {
        free(store);

        return -1;
    }

    _pool->bytes          = store;
    _pool->capacity       = bytes;
    _pool->entries        = table;
    _pool->entry_capacity = slots;
    _pool->flags          = (uint8_t)(D_PARSE_POOL_OWNS_BYTES |
                                      D_PARSE_POOL_OWNS_ENTRIES);

    return 0;
}

/**
 * @brief Grows an owned pool so one more blob of a given length fits.
 *
 * @param[in,out] _pool    the pool to grow.
 * @param[in]     _length  the length of the blob about to be stored.
 * @return 0 on success; -1 when the pool does not own the storage that must
 *         grow, or a reallocation was refused.
 *
 * Two arrays, one policy. The blob store must hold the bytes already used plus
 * the incoming ones; the entry table must hold one more entry.
 */
static int
d_parse_pool_internal_reserve(
    struct dj_parse_pool* _pool,
    uint32_t              _length
)
{
    // refuse a total that would wrap before the growth policy ever sees it
    if (_length > (0xFFFFFFFFu - _pool->used))
    {
        return -1;
    }

    void* const bytes = d_parse_grow(_pool->bytes,
                                     &_pool->capacity,
                                     _pool->used + _length,
                                     1u,
                                     (_pool->flags &
                                      D_PARSE_POOL_OWNS_BYTES) != 0u);

    // check if the blob store could be made large enough
    if (!bytes)
    {
        return -1;
    }

    _pool->bytes = (char*)bytes;

    void* const entries = d_parse_grow(_pool->entries,
                                       &_pool->entry_capacity,
                                       _pool->count + 1u,
                                       (uint32_t)sizeof(*_pool->entries),
                                       (_pool->flags &
                                        D_PARSE_POOL_OWNS_ENTRIES) != 0u);

    // check if the entry table could be made large enough
    if (!entries)
    {
        return -1;
    }

    _pool->entries = (struct dj_parse_pool_entry*)entries;

    return 0;
}

#else

/**
 * @brief Checks that one more blob of a given length fits: without the
 *        pool's heap, a pool holds what its caller's storage holds.
 *
 * @param[in] _pool    the pool.
 * @param[in] _length  the length of the blob about to be stored.
 * @return 0 when the blob and its entry fit; -1 when they do not, rather
 *         than overrun the caller's storage.
 */
static int
d_parse_pool_internal_reserve(
    struct dj_parse_pool* _pool,
    uint32_t              _length
)
{
    // without growth, refuse rather than overrun the caller's storage
    if ( (!_pool->bytes)                               ||
         (!_pool->entries)                             ||
         ((_pool->capacity - _pool->used) < _length)   ||
         (_pool->count >= _pool->entry_capacity)       )
    {
        return -1;
    }

    return 0;
}

#endif  // D_INTERNAL_PARSE_POOL_HEAP

/*
d_parse_pool_reset
  Zeroes the byte cursor and the entry count; the storage and its flags stay.
*/
void
d_parse_pool_reset(
    struct dj_parse_pool* _pool
)
{
    if (!_pool)
    {
        return;
    }

    _pool->used  = 0u;
    _pool->count = 0u;

    return;
}

/*
d_parse_pool_release
  Frees the bytes and the entry table, each only under its own ownership flag,
then zeroes the struct.
*/
void
d_parse_pool_release(
    struct dj_parse_pool* _pool
)
{
    if (!_pool)
    {
        return;
    }

#if (D_INTERNAL_PARSE_POOL_HEAP == 1)
    // free only what this pool allocated; caller storage is never touched
    if ( (_pool->bytes != NULL) &&
         ((_pool->flags & D_PARSE_POOL_OWNS_BYTES) != 0u) )
    {
        free(_pool->bytes);
    }

    if ( (_pool->entries != NULL) &&
         ((_pool->flags & D_PARSE_POOL_OWNS_ENTRIES) != 0u) )
    {
        free(_pool->entries);
    }
#endif  // D_INTERNAL_PARSE_POOL_HEAP

    memset(_pool,
           0,
           sizeof(*_pool));

    return;
}

/*
d_parse_pool_find
  A linear search that compares lengths first, so memcmp runs only on entries of
the same size.
*/
uint32_t
d_parse_pool_find(
    const struct dj_parse_pool* _pool,
    const void*                 _data,
    uint32_t                    _length
)
{
    // reject a missing pool or storage; a zero-length blob is not interned,
    // since it carries no information an index could not
    if ( (!_pool)           ||
         (!_pool->entries)  ||
         (!_pool->bytes)    ||
         (!_data)           ||
         (_length == 0u)    )
    {
        return D_PARSE_POOL_NONE;
    }

    // scan, filtering on length first so most candidates cost one comparison
    for (uint32_t index = 0u; index < _pool->count; index++)
    {
        if (_pool->entries[index].length != _length)
        {
            continue;
        }

        const char* const candidate = _pool->bytes +
                                      _pool->entries[index].offset;

        if (memcmp(candidate,
                   _data,
                   (size_t)_length) == 0)
        {
            return index;
        }
    }

    return D_PARSE_POOL_NONE;
}

/*
d_parse_pool_intern
  Interning is what makes an operand comparable as an integer: two terms that
name the same class get the same index, so a later pass can ask whether two
alternatives begin with the same set without looking at any bytes.
*/
uint32_t
d_parse_pool_intern(
    struct dj_parse_pool* _pool,
    const void*           _data,
    uint32_t              _length
)
{
    if ( (!_pool)        ||
         (!_data)        ||
         (_length == 0u) )
    {
        return D_PARSE_POOL_NONE;
    }

    const uint32_t existing = d_parse_pool_find(_pool,
                                                _data,
                                                _length);

    // an identical blob already stored is the answer; that is the whole point
    if (existing != D_PARSE_POOL_NONE)
    {
        return existing;
    }

    // room for the blob and its entry, grown where the pool has a heap
    if (d_parse_pool_internal_reserve(_pool,
                                      _length) != 0)
    {
        return D_PARSE_POOL_NONE;
    }

    const uint32_t index = _pool->count;

    memcpy(_pool->bytes + _pool->used,
           _data,
           (size_t)_length);

    _pool->entries[index].offset = _pool->used;
    _pool->entries[index].length = _length;

    _pool->used += _length;
    _pool->count++;

    return index;
}

/*
d_parse_pool_intern_string
  The terminator is stored with the text, so d_parse_pool_string hands back a
printable pointer with no copy.
*/
uint32_t
d_parse_pool_intern_string(
    struct dj_parse_pool* _pool,
    const char*           _text
)
{
    if (!_text)
    {
        return D_PARSE_POOL_NONE;
    }

    const size_t length = strlen(_text) + 1u;

    return d_parse_pool_intern(_pool,
                               _text,
                               (uint32_t)length);
}

/**
 * @brief Folds one value into a 64-bit FNV-1a digest.
 *
 * @param[in] _digest  the digest so far.
 * @param[in] _value   the value to fold in.
 * @return the digest with the value folded in.
 */
static uint64_t
d_parse_pool_internal_fold(
    uint64_t _digest,
    uint64_t _value
)
{
    return (_digest ^ _value) * D_INTERNAL_POOL_FNV_PRIME;
}

/*
d_parse_pool_hash
  FNV-1a over the entry lengths and the blob bytes, in index order - not over
the raw byte store, because two pools reaching the same contents by different
intern orders would otherwise digest differently. This is a cache key, not a
cryptographic hash.
*/
uint64_t
d_parse_pool_hash(
    const struct dj_parse_pool* _pool
)
{
    // no pool, or one without storage, digests as an empty one
    if ( (!_pool)           ||
         (!_pool->entries)  ||
         (!_pool->bytes)    )
    {
        return D_INTERNAL_POOL_FNV_BASIS;
    }

    uint64_t digest = D_INTERNAL_POOL_FNV_BASIS;

    // fold each blob in index order, length first, so a run of equal-looking
    // entries cannot alias by concatenation
    for (uint32_t index = 0u; index < _pool->count; index++)
    {
        const uint32_t    length = _pool->entries[index].length;
        const char* const data   = _pool->bytes + _pool->entries[index].offset;

        digest = d_parse_pool_internal_fold(digest,
                                            length);

        // then each byte of the blob
        for (uint32_t byte = 0u; byte < length; byte++)
        {
            digest = d_parse_pool_internal_fold(digest,
                                                (unsigned char)data[byte]);
        }
    }

    return digest;
}
