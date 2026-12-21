/*******************************************************************************
* djinterp [parse]                                                        pool.h
*
* An intern pool for the variable-length operands an instruction cannot hold.
*   An instruction is a fixed-size POD, which is what makes a program copyable,
* hashable, serialisable, and handed to C without a fix-up. Character classes
* and names do not fit in one, so they live here and the instruction carries an
* index. Interning means an identical blob stored twice gets one entry, so a
* grammar full of `[0-9]` costs one class, and equality of two operands is an
* integer comparison rather than a memcmp.
*
*   The pool is two arrays and no pointers into itself: a byte blob and a table
* of (offset, length). That is deliberate - it means the pool serialises as
* its own bytes, and an index means the same thing after a round trip.
*
*   WHAT THIS IS NOT. It is not a hash table. Lookup is a linear scan filtered
* on length, which is an interning cost paid at BUILD time against a table of
* tens of entries, not a run-time cost. A hash index drops in behind the same
* API the day a grammar makes it matter; nothing above would change.
*
*   Requires: c/djinterp.h (qualifier kit) and config/parse/cfg_parse.h.
*
* HOW TO USE
* ----------
*   Initialize a pool on caller storage (d_parse_pool_init) or on the heap
* (d_parse_pool_init_heap), intern a blob or a string to get its index, and
* read it back with d_parse_pool_data, d_parse_pool_length and
* d_parse_pool_string. Release a heap pool with d_parse_pool_release.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. A pool is storage.
*
* CONFIGURATION
* -------------
*   D_CFG_PARSE_POOL_HEAP compiles the heap pool; D_PARSE_POOL_DEFAULT_BYTES
* and _ENTRIES size it (cfg_parse.h).
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/parse/c/pool.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.09.19
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  Constants
         1.  D_PARSE_POOL_NONE
    2.  The entry
         1.  dj_parse_pool_entry
    3.  The pool
         1.  dj_parse_pool
         2.  Pool flags
              1.  D_PARSE_POOL_OWNS_BYTES
              2.  D_PARSE_POOL_OWNS_ENTRIES
2.  OPERATIONS
    ----------
    1.  Lifetime
    2.  Interning
    3.  Access
    4.  Identity
*/

#ifndef DJINTERP_C_PARSE_POOL_H
#define DJINTERP_C_PARSE_POOL_H 1

// std
#include <stddef.h>                        // size_t, NULL
// djinterp
#include "../../../c/djinterp.h"    // framework root
#include "../config/c/cfg_parse.h"  // D_INTERNAL_PARSE_POOL_* knobs
// re_std
#include "../../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint8_t,
                                                   // uint64_t


// 64-bit floor: this header needs a 64-bit integer type, which dstdint.h
// declares only where the build can spell one. Below it - ISO strict C++98
// wherever int64_t is `long long`: a 32-bit target, 64-bit Windows or macOS -
// the header compiles to nothing (the owner's ruling of 2026.10.03 on round 3's
// question 1, (a)).
#if defined(INT64_MAX)


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    Constants
//------------------------------------------------------------------------------
// 1.1.1
// D_PARSE_POOL_NONE
//   constant: the index meaning "no entry" - returned by a failed intern and
// by a lookup that found nothing, and stored in an instruction operand that
// refers to no blob.
#define D_PARSE_POOL_NONE           0xFFFFFFFFu

// 1.2    The entry
//------------------------------------------------------------------------------
// 1.2.1
// dj_parse_pool_entry
//   struct: where one blob sits in the byte store. An offset rather than a
// pointer, so the table survives a reallocation of the bytes and a round trip
// through a file unchanged.
struct dj_parse_pool_entry
{
    uint32_t offset;
    uint32_t length;
};

// 1.3    The pool
//------------------------------------------------------------------------------
// 1.3.1
// dj_parse_pool
//   struct: the blob store and its table. Either array may be caller-supplied
// or owned; a pool with neither is valid and interns nothing, which is the
// right shape for a family whose instructions carry no variable operands.
struct dj_parse_pool
{
    char*                       bytes;
    uint32_t                    used;
    uint32_t                    capacity;
    struct dj_parse_pool_entry* entries;
    uint32_t                    count;
    uint32_t                    entry_capacity;
    uint8_t                     flags;
    uint8_t                     reserved[3];
};

// 1.3.2
// Pool flags

// 1.3.2.1
// D_PARSE_POOL_OWNS_BYTES
//   constant: the byte store was allocated by the pool and is freed by
// d_parse_pool_release.
#define D_PARSE_POOL_OWNS_BYTES     0x01u

// 1.3.2.2
// D_PARSE_POOL_OWNS_ENTRIES
//   constant: the entry table was allocated by the pool.
#define D_PARSE_POOL_OWNS_ENTRIES   0x02u


//==============================================================================
// 2.  OPERATIONS
//==============================================================================

D_EXTERN_C_BEGIN

// 2.1    Lifetime
//------------------------------------------------------------------------------
/**
 * @brief Initialises a pool over caller-supplied storage.
 *
 * @param[out]    _pool            the pool to initialise; ignored if NULL.
 * @param[in,out] _bytes           storage for blob data; may be NULL.
 * @param[in]     _byte_capacity   how many bytes _bytes holds.
 * @param[in,out] _entries         storage for the entry table; may be NULL.
 * @param[in]     _entry_capacity  how many entries _entries holds.
 */
void
d_parse_pool_init(
    struct dj_parse_pool*       _pool,
    char*                       _bytes,
    uint32_t                    _byte_capacity,
    struct dj_parse_pool_entry* _entries,
    uint32_t                    _entry_capacity
);

#if (D_INTERNAL_PARSE_POOL_HEAP == 1)
/**
 * @brief Initialises a pool over storage it allocates and owns, which then
 *        grows on demand.
 *
 * @param[out] _pool            the pool to initialise; ignored if NULL.
 * @param[in]  _byte_capacity   bytes to reserve; 0 selects
 *                              D_PARSE_POOL_DEFAULT_BYTES.
 * @param[in]  _entry_capacity  entries to reserve; 0 selects
 *                              D_PARSE_POOL_DEFAULT_ENTRIES.
 * @post on success the pool owns both arrays; on failure it is left valid,
 *       empty, and owning nothing.
 * @return 0 on success; -1 if _pool is NULL or an allocation was refused.
 */
D_NODISCARD
int
d_parse_pool_init_heap(
    struct dj_parse_pool* _pool,
    uint32_t              _byte_capacity,
    uint32_t              _entry_capacity
);
#endif  // D_INTERNAL_PARSE_POOL_HEAP

/**
 * @brief Empties a pool for reuse, keeping its storage.
 *
 * @warning Every index handed out before this call becomes meaningless. Reset a
 *          pool only alongside the program whose operands refer into it.
 *
 * @param[in,out] _pool  the pool to empty; ignored if NULL.
 */
void
d_parse_pool_reset(
    struct dj_parse_pool* _pool
);

/**
 * @brief Releases any storage the pool owns and leaves it empty.
 *
 * @param[in,out] _pool  the pool to release; ignored if NULL.
 */
void
d_parse_pool_release(
    struct dj_parse_pool* _pool
);

// 2.2    Interning
//------------------------------------------------------------------------------
/**
 * @brief The index of a blob already interned, without adding one.
 *
 * @param[in] _pool    the pool to search; may be NULL.
 * @param[in] _data    the bytes to look for; may be NULL when _length is 0.
 * @param[in] _length  how many bytes to compare.
 * @return the index of the matching entry, or D_PARSE_POOL_NONE when there is
 *         none.
 */
uint32_t
d_parse_pool_find(
    const struct dj_parse_pool* _pool,
    const void*                 _data,
    uint32_t                    _length
);

/**
 * @brief The index of a blob, adding it if it is not already present.
 *
 * @param[in,out] _pool    the pool to intern into; may be NULL.
 * @param[in]     _data    the bytes to store; may be NULL when _length is 0.
 * @param[in]     _length  how many bytes to store.
 * @return the index of the entry, or D_PARSE_POOL_NONE when the pool is absent,
 *         the blob is empty, or storage could not be found for it.
 */
uint32_t
d_parse_pool_intern(
    struct dj_parse_pool* _pool,
    const void*           _data,
    uint32_t              _length
);

/**
 * @brief The index of a string, adding it if it is not already present.
 *
 * @param[in,out] _pool  the pool to intern into; may be NULL.
 * @param[in]     _text  the string to store; may be NULL.
 * @return the index of the entry, or D_PARSE_POOL_NONE on failure. An empty
 *         string interns successfully, since the terminator alone is a byte.
 */
uint32_t
d_parse_pool_intern_string(
    struct dj_parse_pool* _pool,
    const char*           _text
);

// 2.3    Access
//------------------------------------------------------------------------------
/**
 * @brief The length in bytes of an interned blob.
 *
 * @param[in] _pool   the pool to read; may be NULL.
 * @param[in] _index  the index an intern returned.
 * @return the length, or 0 when the index names no entry.
 */
D_INLINE
uint32_t
d_parse_pool_length(
    const struct dj_parse_pool* _pool,
    uint32_t                    _index
)
{
    // reject a missing pool, an unset index, and one past the table
    if ( (!_pool)                  ||
         (!_pool->entries)         ||
         (_index >= _pool->count)  )
    {
        return 0u;
    }

    return _pool->entries[_index].length;
}

/**
 * @brief The bytes of an interned blob.
 *
 * @param[in] _pool   the pool to read; may be NULL.
 * @param[in] _index  the index an intern returned.
 * @return a pointer to the blob, or NULL when the index names no entry.
 */
D_INLINE
const void*
d_parse_pool_data(
    const struct dj_parse_pool* _pool,
    uint32_t                    _index
)
{
    // reject a missing pool, absent storage, and an index past the table
    if ( (!_pool)                  ||
         (!_pool->entries)         ||
         (!_pool->bytes)           ||
         (_index >= _pool->count)  )
    {
        return NULL;
    }

    return _pool->bytes + _pool->entries[_index].offset;
}

/**
 * @brief An interned string, ready to print.
 *
 * @note d_parse_pool_intern_string stores the terminator, so this is the blob
 *       pointer with no copy. Interning raw bytes that happen not to end in a
 *       NUL and reading them back here would not be safe, which is why the two
 *       spellings are separate entry points.
 *
 * @param[in] _pool   the pool to read; may be NULL.
 * @param[in] _index  the index an intern returned.
 * @return the string, or "" when the index names no entry. Never NULL, so a
 *         caller may print the result unconditionally.
 */
D_INLINE
const char*
d_parse_pool_string(
    const struct dj_parse_pool* _pool,
    uint32_t                    _index
)
{
    const void* const data = d_parse_pool_data(_pool,
                                               _index);

    return (data != NULL) ? (const char*)data : "";
}

// 2.4    Identity
//------------------------------------------------------------------------------
/**
 * @brief A 64-bit digest of everything the pool holds.
 *
 * @param[in] _pool  the pool to digest; may be NULL, which digests as the empty
 *                   pool.
 * @return the digest.
 */
uint64_t
d_parse_pool_hash(
    const struct dj_parse_pool* _pool
);

D_EXTERN_C_END

#endif  // defined(INT64_MAX)


#endif  // DJINTERP_C_PARSE_POOL_H
