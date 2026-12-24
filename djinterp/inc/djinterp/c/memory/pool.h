/*******************************************************************************
* djinterp [memory]                                                       pool.h
*
* The fixed-slot pool: an allocator that hands out one size. Every slot is
* alike, so there is no size class to search, no header to store and no
* fragmentation to manage: taking a slot is a pop, giving one back a push, and
* both are O(1) with no arithmetic beyond an index.
*   The slot's size is a run-time parameter, not a compile-time one, which is
* the deliberate difference from a template and what makes this the C core:
* one compiled implementation serves every element type of a program. The C++
* face supplies the size and alignment as compile-time constants and wraps
* this struct in zero bytes: it computes the same geometry earlier, not
* differently.
*   Each pool chooses one of three release policies at init:
*
*   monotonic      a release does nothing; slots come back only on reset. The
*                  fastest, and correct whenever the pool's contents all die
*                  together.
*   free list      released slots are threaded onto a list, by index, inside
*                  the slots' own storage. A take pops and a release pushes:
*                  the policy most callers mean by a pool.
*   generational   the free list, with a counter beside each slot that
*                  advances on every release. A handle carries the counter it
*                  was issued against, so resolving a handle whose slot has
*                  been reused reports D_MEM_ERR_STALE instead of handing back
*                  the new occupant. That turns a class of use-after-free from
*                  silent corruption into a checked failure, and makes the
*                  pool usable as a slot map or an entity table.
*
*   A pool never moves a slot it handed out: it grows by taking another block
* from its source, so interior pointers, intrusive lists and graphs of pooled
* nodes all stay valid across any growth.
*   Where the free-list walk or the guard bands are built, a slot released
* twice is reported, and the pool's reading decides how (cfg_pool.h, section
* 6): BANDS_FIRST names it D_MEM_ERR_CORRUPT, since the first release's link
* broke the leading band; FREE_LIST_FIRST names it D_MEM_ERR_RELEASED; and
* EXACT, the default where both are built, names it D_MEM_ERR_RELEASED when
* every band byte the link does not occupy is intact, and D_MEM_ERR_CORRUPT
* when one is not. A pool takes its reading at init, from its configuration or
* the knob, and keeps it.
*   The pool constructs and destroys nothing: slots are raw aligned storage,
* and an object's lifetime is the caller's, or in C++ the wrapper's. It is not
* thread-safe, for the arena's reason: a lock on the take path would cost every
* single-threaded caller an atomic. The header is C99, C11, C17 and C23, and
* C++11 through C++26.
*
* HOW TO USE
* ----------
*   Include it, or memory.h. Fill a struct dj_pool_config (from
* d_pool_config_default, or d_pool_config_from_env), prepare the pool with
* d_pool_init, then take and give back slots with d_pool_acquire and
* d_pool_release, or by handle.
*
* OPTIONS
* -------
*   The pool's configuration: its slot size and alignment, its source, its block
* size and limits, and its release policy (D_POOL_POLICY_MONOTONIC, _FREE_LIST
* or _GENERATIONAL); d_pool_config_from_env reads it from the environment.
*
* CONFIGURATION
* -------------
*   cfg_pool.h: the index and generation widths (D_CFG_POOL_INDEX_BITS and
* D_CFG_POOL_GENERATION_BITS), the policies a build carries, how a second
* release is read, and the abstract machine (D_CFG_POOL_MACHINE).
* cfg_mem_common.h's knobs, accounting, poisoning and guard bands among them,
* reach the pool too.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/memory/pool.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  SCALARS AND TYPES
    -----------------
    1.  Scalars
    2.  The policy and the handle
    3.  The pool
    4.  Configuration and cursors
2.  LIFECYCLE
    ---------
    1.  Initialization and teardown
3.  ACQUIRE AND RELEASE
    -------------------
    1.  Slots
4.  HANDLES
    -------
    1.  Generational handles
5.  ADDRESSING
    ----------
    1.  Slots by index
6.  ITERATION
    ---------
    1.  Cursors
7.  QUERIES
    -------
    1.  Population and geometry
8.  GEOMETRY HELPERS
    ----------------
    1.  Before a pool exists
9.  THE ABSTRACT MACHINE
    --------------------
    1.  The pool's schema
10. LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_MEMORY_POOL_H
#define DJINTERP_C_MEMORY_POOL_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "../djinterp.h"                           // framework root
#include "./mem_common.h"                          // the vocabulary
#include "./mem_source.h"                          // struct dj_mem_source
#include "../../config/c/memory/cfg_pool.h"        // D_INTERNAL_POOL_*
#include "../../config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_*
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint8_t, uint16_t, uint32_t,
                                                // UINT32_MAX


D_EXTERN_C_BEGIN

// forward declarations
struct dj_option_env;      // option_env's; 9.1's schema names them in a
struct dj_option_env_var;  // machine build


//==============================================================================
// 1.  SCALARS AND TYPES
//==============================================================================

// 1.1    Scalars
//------------------------------------------------------------------------------
// D_INTERNAL_POOL_INDEX_TYPE
//   macro (internal): the unsigned type dj_pool_index names, of the width
// D_CFG_POOL_INDEX_BITS chooses.
#if (D_INTERNAL_POOL_INDEX_BITS == 16)
#   define D_INTERNAL_POOL_INDEX_TYPE uint16_t
#elif (D_INTERNAL_POOL_INDEX_BITS == 64)
#   define D_INTERNAL_POOL_INDEX_TYPE uint64_t
#else
#   define D_INTERNAL_POOL_INDEX_TYPE uint32_t
#endif

// D_INTERNAL_POOL_GENERATION_TYPE
//   macro (internal): the unsigned type dj_pool_generation names, of the width
// D_CFG_POOL_GENERATION_BITS chooses.
#if (D_INTERNAL_POOL_GENERATION_BITS == 8)
#   define D_INTERNAL_POOL_GENERATION_TYPE uint8_t
#elif (D_INTERNAL_POOL_GENERATION_BITS == 32)
#   define D_INTERNAL_POOL_GENERATION_TYPE uint32_t
#elif (D_INTERNAL_POOL_GENERATION_BITS == 64)
#   define D_INTERNAL_POOL_GENERATION_TYPE uint64_t
#else
#   define D_INTERNAL_POOL_GENERATION_TYPE uint16_t
#endif

// dj_pool_index
//   type: names one slot of one pool. Its width is D_CFG_POOL_INDEX_BITS,
// and it is also the free-list link stored inside a free slot - so it is
// simultaneously the pool's addressing range and its minimum slot size.
typedef D_INTERNAL_POOL_INDEX_TYPE dj_pool_index;

// D_POOL_INDEX_MAX
//   constant: the largest value a dj_pool_index holds.
#if (D_INTERNAL_POOL_INDEX_BITS == 16)
#   define D_POOL_INDEX_MAX         ((dj_pool_index)UINT16_MAX)
#elif (D_INTERNAL_POOL_INDEX_BITS == 64)
#   define D_POOL_INDEX_MAX         ((dj_pool_index)UINT64_MAX)
#else
#   define D_POOL_INDEX_MAX         ((dj_pool_index)UINT32_MAX)
#endif

// D_POOL_INDEX_NONE
//   constant: the index that names no slot. The free list terminates on it,
// and a null handle carries it. Taken as the maximum rather than zero, so
// that slot zero is an ordinary slot and no index arithmetic needs a bias.
#define D_POOL_INDEX_NONE           D_POOL_INDEX_MAX

// dj_pool_generation
//   type: the reuse counter stored beside a generational pool's slot. Its
// width is D_CFG_POOL_GENERATION_BITS, and it is paid on every slot of such a
// pool - see the note in cfg_pool.h about why 16 bits is usually right.
typedef D_INTERNAL_POOL_GENERATION_TYPE dj_pool_generation;

// 1.2    The policy and the handle
//------------------------------------------------------------------------------
// dj_pool_policy
//   enum: what release() does with a slot. Declared whatever the build
// compiles, so code naming a policy still compiles where that policy is
// absent - d_pool_init reports D_MEM_ERR_INVALID rather than failing to
// build. Degrade, never error.
//
//   NAMED `policy` RATHER THAN `release` DELIBERATELY, and the reason is a
// parity hazard worth recording. C keeps enum TAGS in a separate namespace
// from ordinary identifiers, so `enum d_pool_release` and a function
// `d_pool_release()` coexist happily - the header compiles clean as C. C++
// has no such separation: the function name hides the type, `::d_pool_release`
// names the function, and every declaration using the type fails. One
// declaration would then have meant two different things in the two
// languages, which is precisely what the parity law forbids. Renaming the
// enum costs nothing and removes the collision at the source.
enum dj_pool_policy
{
    // release is a no-op; slots return only on reset. No free list, no
    // generation, and therefore the smallest possible slot
    D_POOL_POLICY_MONOTONIC    = 0,

    // released slots are threaded onto an index-linked free list inside
    // their own storage and reused by the next acquire
    D_POOL_POLICY_FREE_LIST    = 1,

    // as free-list, plus a per-slot generation counter, so that a handle
    // outliving its slot is detected rather than silently redirected
    D_POOL_POLICY_GENERATIONAL = 2
};

// dj_pool_handle
//   struct: a generation-checked reference to a slot. Two integers, copied by
// value, and - unlike a pointer - SAFE TO STORE ACROSS A RELEASE, because
// resolving it after the slot has been reused reports D_MEM_ERR_STALE instead
// of returning the new occupant.
//   A handle is also relocatable: it names a slot by index, so a pool that
// has been moved, serialized, or reloaded still answers the same handles.
struct dj_pool_handle
{
    dj_pool_index      index;
    dj_pool_generation generation;
};

// 1.3    The pool
//------------------------------------------------------------------------------
// dj_pool_block
//   struct: the header of one block of slots, placed at the front of the
// block obtained from the upstream source. The slots follow it, aligned.
//   EVERY BLOCK IN A POOL HOLDS EXACTLY THE SAME NUMBER OF SLOTS. That is
// what turns "which block holds slot n" into a division instead of a walk,
// and it is why the count is here for checking rather than for arithmetic.
struct dj_pool_block
{
    struct dj_pool_block* next;         // the next block, or NULL
    dj_pool_index         first_index;  // the index of this block's first slot
    dj_pool_index         slot_count;   // slots in this block
};

// dj_pool
//   struct: a fixed-slot allocator over one or more blocks.
struct dj_pool
{
    // where blocks come from. Resolved at init
    struct dj_mem_source   source;

    struct dj_pool_block*  head;             // first block
    struct dj_pool_block*  tail;             // the block the bump cursor is in

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    // block pointers by block number, so that slot index -> address is a
    // division and an index rather than a walk. Grown by doubling
    struct dj_pool_block** blocks;
    dj_mem_size            block_capacity;   // entries the table can hold
#endif

    // --- slot geometry, computed once at init ---
    dj_mem_size            stride;           // bytes from one slot to the next
    dj_mem_size            payload;          // caller-visible bytes per slot
    dj_mem_size            align;            // slot alignment
#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    dj_mem_size            generation_offset; // the counter's place in a slot
#endif

    // --- population ---
    dj_pool_index          slots_per_block;
    dj_pool_index          capacity;         // slots that exist
    dj_pool_index          live;             // slots currently acquired
    dj_pool_index          bump;             // next never-yet-used slot index
    dj_pool_index          max_slots;        // hard ceiling; 0 means unbounded
    dj_mem_size            block_count;

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    dj_pool_index          free_head;        // first free slot, or _INDEX_NONE
    dj_pool_index          free_count;
#endif

    uint8_t               policy;           // enum dj_pool_policy, narrowed
    uint8_t               double_release;   // the reading, resolved at init

#if (D_INTERNAL_MEM_STATS == 1)
    struct dj_mem_stats    stats;
#endif
};

// 1.4    Configuration and cursors
//------------------------------------------------------------------------------
// dj_pool_config
//   struct: how one pool differs from the configured defaults. The two size
// fields are MANDATORY - a pool with no slot size is not a pool - and
// everything else may be zero.
struct dj_pool_config
{
    // the caller-visible bytes in one slot. Must be non-zero
    dj_mem_size          slot_size;

    // the alignment each slot must satisfy; 0 means the configured default.
    // Raised where the free list needs more, which is the one place the pool
    // may hand back a stricter alignment than was asked for - never a weaker
    // one
    dj_mem_size          slot_align;

    // where blocks come from. Unset (zeroed) means the configured default
    struct dj_mem_source source;

    // slots in every block; 0 means initial_slots, or the configured default.
    // Note that this fixes the size of EVERY block, not just the first
    dj_pool_index        slots_per_block;

    // slots to reserve at init; 0 reserves nothing, so a pool that is created
    // and never used costs its struct and no more
    dj_pool_index        initial_slots;

    // a ceiling on total slots; 0 means unbounded. The knob that turns a pool
    // into a budget: past it, acquire reports exhaustion rather than growing
    dj_pool_index        max_slots;

    // what release() does with a slot
    enum dj_pool_policy policy;

    // how a second release of a slot is read: D_POOL_DOUBLE_RELEASE_DEFAULT
    // (0) for the knob's reading, or BANDS_FIRST, FREE_LIST_FIRST or EXACT
    // (cfg_pool.h, section 6). A reading this build can't make fails init
    // with D_MEM_ERR_INVALID. Added last, so a configuration zeroed by a
    // caller who never heard of it takes the knob's
    uint8_t             double_release;
};

#if (D_INTERNAL_POOL_ITERATE == 1)

// dj_pool_cursor
//   struct: a position in a slot walk. A VALUE THE CALLER HOLDS, so iteration
// costs the pool nothing and several walks may run at once.
struct dj_pool_cursor
{
    struct dj_pool_block* block;
    dj_pool_index         index;        // global slot index
    dj_pool_index         offset;       // slot number within the block
};

#endif  // D_INTERNAL_POOL_ITERATE


//==============================================================================
// 2.  LIFECYCLE
//==============================================================================

// 2.1    Initialization and teardown
//------------------------------------------------------------------------------
/**
 * @brief Builds the configuration a pool of the given geometry takes when
 *        nothing else is specified.
 *
 * @param[in] _slot_size   the caller-visible bytes per slot; must be non-zero.
 * @param[in] _slot_align  the alignment each slot must satisfy; 0 means the
 *                         configured default.
 * @return a configuration naming the free-list policy and the configured
 *         defaults throughout. Free-list rather than monotonic because a caller
 *         who has not thought about the question means "a pool", and a pool
 *         that never reuses a slot would surprise them.
 */
struct dj_pool_config
d_pool_config_default(
    dj_mem_size _slot_size,
    dj_mem_size _slot_align
);

/**
 * @brief Prepares a pool.
 *
 * @param[out] _pool    the pool to prepare; must not be `NULL`.
 * @param[in]  _config  the geometry and policy; must not be `NULL`, since a
 *                      pool with no slot size is not a pool.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_NULL` when a pointer argument is
 *         `NULL`, `D_MEM_ERR_INVALID` when the geometry is inadmissible, or the
 *         named release policy or reading of a second release was not compiled,
 *         `D_MEM_ERR_OVERFLOW` when the geometry does not fit, or
 *         `D_MEM_ERR_EXHAUSTED` when initial slots were requested and could not
 *         be taken.
 */
enum dj_mem_status
d_pool_init(
    struct dj_pool*              _pool,
    const struct dj_pool_config* _config
);

/**
 * @brief Ensures the pool has room for at least `_slots` slots in total.
 *
 * @param[in,out] _pool   the pool; must not be `NULL`.
 * @param[in]     _slots  the total capacity wanted, not the additional
 *                        capacity.
 * @return `D_MEM_OK` on success (including when the capacity was already
 *         sufficient), or whatever d_internal_pool_grow reported.
 */
enum dj_mem_status
d_pool_reserve(
    struct dj_pool* _pool,
    dj_pool_index   _slots
);

/**
 * @brief Reclaims every slot, keeping the blocks for reuse.
 *
 * @param[in,out] _pool  the pool to reset; may be `NULL`.
 */
void
d_pool_reset(
    struct dj_pool* _pool
);

/**
 * @brief Returns every block to the upstream source and leaves the pool in its
 *        initialized-but-empty state, ready to be used again.
 *
 * @param[in,out] _pool  the pool to release; may be `NULL`.
 */
void
d_pool_release(
    struct dj_pool* _pool
);


//==============================================================================
// 3.  ACQUIRE AND RELEASE
//==============================================================================

// 3.1    Slots
//------------------------------------------------------------------------------
/**
 * @brief Takes one slot from the pool.
 *
 * @param[in,out] _pool  the pool; must not be `NULL`.
 * @return a pointer to one slot's worth of storage, aligned as the pool was
 *         configured, or `NULL` when the pool is full and could not grow.
 */
void*
d_pool_acquire(
    struct dj_pool* _pool
);

/**
 * @brief Takes one slot from the pool, reporting why a failure failed.
 *
 * @param[in,out] _pool  the pool; must not be `NULL`.
 * @param[out]    _out   receives the slot on success, or the empty block on
 *                       failure; must not be `NULL`.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, or `D_MEM_ERR_EXHAUSTED`.
 */
enum dj_mem_status
d_pool_acquire_ex(
    struct dj_pool*      _pool,
    struct dj_mem_block* _out
);

/**
 * @brief Returns one slot to the pool.
 *
 * @param[in,out] _pool  the pool; must not be `NULL`.
 * @param[in,out] _slot  the slot to return; may be `NULL`, which is a no-op
 *                       reported as OK.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, `D_MEM_ERR_UNSUPPORTED` for a monotonic
 *         pool, `D_MEM_ERR_FOREIGN` when the pointer names no slot of this
 *         pool, `D_MEM_ERR_CORRUPT` when a guard band was overwritten or the
 *         free list loops, or `D_MEM_ERR_RELEASED` when the slot was already
 *         free. The last two of the free list are found only where
 *         D_CFG_POOL_DOUBLE_FREE_CHECK compiles the walk. A slot released twice
 *         is named by the pool's reading (cfg_pool.h, section 6): BANDS_FIRST
 *         checks the bands first, and the first release's link broke the
 *         leading one, so CORRUPT; FREE_LIST_FIRST walks the list first, so
 *         RELEASED; EXACT walks it first and then checks the bands the link
 *         doesn't occupy, so RELEASED, or CORRUPT if one of those is broken
 *         too. ON THE ORDER OF THE CHECKS. Ownership is established BEFORE
 *         anything reads the memory around the pointer, and that ordering is
 *         load-bearing rather than stylistic: verifying a guard band reads the
 *         bytes on either side of the payload, and a foreign pointer is
 *         precisely the case where those bytes are not ours to read. Checking
 *         the band first turns a caller's mistake - passing the wrong pointer -
 *         into an out-of-bounds read inside the allocator, which is a worse bug
 *         than the one being diagnosed. The guard check still precedes
 *         RECYCLING, which is all its own rationale ever required.
 */
enum dj_mem_status
d_pool_release_slot(
    struct dj_pool* _pool,
    void*           _slot
);


//==============================================================================
// 4.  HANDLES
//==============================================================================

// 4.1    Generational handles
//------------------------------------------------------------------------------
#if (D_INTERNAL_POOL_GENERATIONAL == 1)
/**
 * @brief Builds the handle that names no slot.
 *
 * @return a handle that never resolves.
 */
struct dj_pool_handle
d_pool_handle_null(void);

/**
 * @brief Reports whether a handle names no slot.
 *
 * @param[in] _handle  the handle to test.
 * @return `true` if the handle is the null handle; `false` otherwise.
 */
bool
d_pool_handle_is_null(
    struct dj_pool_handle _handle
);

/**
 * @brief Takes one slot and returns a generation-checked handle to it.
 *
 * @param[in,out] _pool  the pool; must not be `NULL` and must be generational.
 * @param[out]    _out   receives the handle on success, or the null handle on
 *                       failure; must not be `NULL`.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, `D_MEM_ERR_UNSUPPORTED` when the pool
 *         is not generational, or `D_MEM_ERR_EXHAUSTED`.
 */
enum dj_mem_status
d_pool_acquire_handle(
    struct dj_pool*        _pool,
    struct dj_pool_handle* _out
);

/**
 * @brief Turns a handle back into a slot pointer.
 *
 * @param[in] _pool    the pool; must not be `NULL`.
 * @param[in] _handle  the handle to resolve.
 * @return a pointer to the slot, or `NULL` when the handle is null, foreign, or
 *         stale.
 */
void*
d_pool_resolve(
    const struct dj_pool* _pool,
    struct dj_pool_handle _handle
);

/**
 * @brief Turns a handle back into a slot pointer, reporting why a failure
 *        failed.
 *
 * @param[in]  _pool    the pool; must not be `NULL`.
 * @param[in]  _handle  the handle to resolve.
 * @param[out] _out     receives the slot on success, or `NULL` on failure; must
 *                      not be `NULL`.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, `D_MEM_ERR_UNSUPPORTED` when the pool
 *         is not generational, `D_MEM_ERR_FOREIGN` when the index names no
 *         slot, or `D_MEM_ERR_STALE` when the slot has been released since the
 *         handle was issued.
 */
enum dj_mem_status
d_pool_resolve_ex(
    const struct dj_pool* _pool,
    struct dj_pool_handle _handle,
    void**                _out
);

/**
 * @brief Returns the slot a handle names to the pool.
 *
 * @param[in,out] _pool    the pool; must not be `NULL`.
 * @param[in]     _handle  the handle whose slot should be returned.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, `D_MEM_ERR_UNSUPPORTED`,
 *         `D_MEM_ERR_FOREIGN`, or `D_MEM_ERR_STALE` - the last meaning the slot
 *         was already released, which this detects rather than double-freeing.
 */
enum dj_mem_status
d_pool_release_handle(
    struct dj_pool*       _pool,
    struct dj_pool_handle _handle
);

/**
 * @brief Reports whether a handle still names the slot it was issued against.
 *
 * @param[in] _pool    the pool; may be `NULL`.
 * @param[in] _handle  the handle to test.
 * @return a boolean value corresponding to either: - `true`, if the handle
 *         resolves, or - `false`, if it is null, foreign, or stale.
 */
bool
d_pool_handle_is_live(
    const struct dj_pool* _pool,
    struct dj_pool_handle _handle
);
#endif


//==============================================================================
// 5.  ADDRESSING
//==============================================================================

// 5.1    Slots by index
//------------------------------------------------------------------------------
/**
 * @brief Returns the slot with the given index.
 *
 * @param[in] _pool   the pool; may be `NULL`.
 * @param[in] _index  the slot index.
 * @return a pointer to the slot, or `NULL` when the index names no slot.
 */
void*
d_pool_at(
    const struct dj_pool* _pool,
    dj_pool_index         _index
);

/**
 * @brief Returns the index of the slot a pointer names.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @param[in] _slot  the address to locate; may be `NULL`.
 * @return the slot's index, or D_POOL_INDEX_NONE when the address names no slot
 *         of this pool. An address INSIDE a slot but not at its start also
 *         yields NONE: partial-slot pointers are a caller error, not a rounding
 *         case.
 */
dj_pool_index
d_pool_index_of(
    const struct dj_pool* _pool,
    const void*           _slot
);


//==============================================================================
// 6.  ITERATION
//==============================================================================

// 6.1    Cursors
//------------------------------------------------------------------------------
#if (D_INTERNAL_POOL_ITERATE == 1)
/**
 * @brief Opens a walk over every slot the pool has ever handed out, in index
 *        order.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return a cursor at the first slot, or an exhausted cursor when the pool is
 *         empty.
 */
struct dj_pool_cursor
d_pool_first(
    const struct dj_pool* _pool
);

/**
 * @brief Reports whether a cursor still names a slot.
 *
 * @param[in] _pool    the pool; may be `NULL`.
 * @param[in] _cursor  the cursor; may be `NULL`.
 * @return `true` if the cursor names a slot that has been handed out; `false`
 *         otherwise.
 */
bool
d_pool_cursor_valid(
    const struct dj_pool*        _pool,
    const struct dj_pool_cursor* _cursor
);

/**
 * @brief Returns the slot a cursor names.
 *
 * @param[in] _pool    the pool; may be `NULL`.
 * @param[in] _cursor  the cursor; may be `NULL`.
 * @return a pointer to the slot, or `NULL` when the cursor is exhausted.
 */
void*
d_pool_cursor_slot(
    const struct dj_pool*        _pool,
    const struct dj_pool_cursor* _cursor
);

/**
 * @brief Advances a cursor to the following slot.
 *
 * @param[in]     _pool    the pool; may be `NULL`.
 * @param[in,out] _cursor  the cursor to advance; may be `NULL`.
 */
void
d_pool_next(
    const struct dj_pool*  _pool,
    struct dj_pool_cursor* _cursor
);
#endif


//==============================================================================
// 7.  QUERIES
//==============================================================================

// 7.1    Population and geometry
//------------------------------------------------------------------------------
/**
 * @brief Reports whether a pool has been initialized.
 *
 * @param[in] _pool  the pool to test; may be `NULL`.
 * @return `true` if the pool has a slot geometry; `false` otherwise.
 */
bool
d_pool_is_valid(
    const struct dj_pool* _pool
);

/**
 * @brief Reports how many slots are currently acquired.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the live slot count, or 0 when `_pool` is `NULL`.
 */
dj_pool_index
d_pool_size(
    const struct dj_pool* _pool
);

/**
 * @brief Reports how many slots exist.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the total slot count across every block, or 0 when `_pool` is `NULL`.
 */
dj_pool_index
d_pool_capacity(
    const struct dj_pool* _pool
);

/**
 * @brief Reports how many slots could be handed out without growing.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the free-list length plus the unused bump region, or 0 when `_pool`
 *         is `NULL`.
 */
dj_pool_index
d_pool_available(
    const struct dj_pool* _pool
);

/**
 * @brief Reports the caller-visible bytes in one slot.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the payload size, or 0 when `_pool` is `NULL`. NOTE that this is what
 *         the caller asked for, not the stride - use d_pool_bytes_allocated to
 *         learn what the pool actually costs.
 */
dj_mem_size
d_pool_slot_size(
    const struct dj_pool* _pool
);

/**
 * @brief Reports the alignment every slot satisfies.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the slot alignment, or 0 when `_pool` is `NULL`. May be stricter than
 *         what was requested, where the free list's link demanded more; never
 *         weaker.
 */
dj_mem_size
d_pool_slot_align(
    const struct dj_pool* _pool
);

/**
 * @brief Reports how many blocks the pool holds.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the block count, or 0 when `_pool` is `NULL`.
 */
dj_mem_size
d_pool_block_count(
    const struct dj_pool* _pool
);

/**
 * @brief Reports the total bytes the pool holds from its upstream source,
 *        including per-block headers and the block table.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return the byte total, or 0 when `_pool` is `NULL`.
 */
dj_mem_size
d_pool_bytes_allocated(
    const struct dj_pool* _pool
);

/**
 * @brief Reports the fraction of the pool's slots that are currently acquired.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return a value in [0.0, 1.0], or 0.0 when `_pool` is `NULL` or has no slots
 *         yet.
 */
double
d_pool_utilization(
    const struct dj_pool* _pool
);

/**
 * @brief Copies out a pool's accounting block.
 *
 * @param[in]  _pool  the pool to read; must not be `NULL`.
 * @param[out] _out   receives a copy of the block; must not be `NULL`.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_NULL` when either pointer is
 *         `NULL`, or `D_MEM_ERR_UNSUPPORTED` when this build carries no
 *         accounting - in which case `_out` is zeroed rather than left
 *         undefined.
 */
enum dj_mem_status
d_pool_stats(
    const struct dj_pool* _pool,
    struct dj_mem_stats*  _out
);

#if (D_INTERNAL_POOL_OWNS == 1)
/**
 * @brief Reports whether a pointer names a slot of this pool.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @param[in] _slot  the address to locate; may be `NULL`.
 * @return `true` if `_slot` is the first byte of a slot of this pool; `false`
 *         otherwise.
 */
bool
d_pool_owns(
    const struct dj_pool* _pool,
    const void*           _slot
);
#endif
/**
 * @brief The reading of a second release the pool took at init.
 *
 * @param[in] _pool  the pool; may be `NULL`.
 * @return D_POOL_DOUBLE_RELEASE_BANDS_FIRST, _FREE_LIST_FIRST or _EXACT; 0 when
 *         the build has neither check, or `_pool` is `NULL`.
 */
uint8_t
d_pool_double_release(
    const struct dj_pool* _pool
);


//==============================================================================
// 8.  GEOMETRY HELPERS
//==============================================================================

// 8.1    Before a pool exists
//------------------------------------------------------------------------------
/**
 * @brief Computes the byte stride between consecutive slots, given a slot size,
 *        an alignment and a release policy.
 *
 * @param[in] _slot_size   the caller-visible bytes per slot; must be non-zero.
 * @param[in] _slot_align  the requested alignment; 0 means the configured
 *                         default.
 * @param[in] _policy      the release policy the pool will use.
 * @return the stride in bytes, or 0 when the arguments are inadmissible or the
 *         computation would overflow.
 */
dj_mem_size
d_pool_stride_for(
    dj_mem_size         _slot_size,
    dj_mem_size         _slot_align,
    enum dj_pool_policy _policy
);

/**
 * @brief Computes the alignment a pool's slots will actually carry, given a
 *        requested alignment and a release policy.
 *
 * @param[in] _slot_align  the requested alignment; 0 means the configured
 *                         default.
 * @param[in] _policy      the release policy the pool will use.
 * @return the slot alignment, or 0 when the request is inadmissible. Never
 *         weaker than requested; stricter only where the free list's link
 *         demands it.
 */
dj_mem_size
d_pool_align_for(
    dj_mem_size         _slot_align,
    enum dj_pool_policy _policy
);


//==============================================================================
// 9.  THE ABSTRACT MACHINE
//==============================================================================
// opt in with D_CFG_POOL_MACHINE: the pool's settings as variables of an
// option_env frame (c/option/option_env.h): a program declares the schema in
// its machine's frame, binds what it likes (double_release=exact by text, a
// script, the environment, the command line), and reads the result into a
// configuration. The row's default is the knob's reading, so a frame that
// binds nothing reads the knob; a reading this build doesn't have is listed
// as unbuilt, and binding it fails by name with
// D_OPTION_STATUS_POLICY_REJECTED.

// 9.1    The pool's schema
//------------------------------------------------------------------------------
#if (D_INTERNAL_POOL_MACHINE == 1)

// D_POOL_ENV_VAR_COUNT
//   constant: the rows of d_pool_env_vars: double_release.
#define D_POOL_ENV_VAR_COUNT 1u

/**
 * @brief The pool's schema, for d_option_env_declare_all.
 *
 * @return the D_POOL_ENV_VAR_COUNT rows; constant, and borrowed by any frame
 *         that declares them.
 */
const struct dj_option_env_var*
d_pool_env_vars(void);

/**
 * @brief Reads the schema's settings from a frame into a configuration.
 *
 * @param[in]     _env     the frame; a setting it doesn't declare leaves
 *                         the configuration's as it was.
 * @param[in]     _scope   the scope to read in; D_OPTION_ENV_GLOBAL for none.
 * @param[in,out] _config  the configuration, from d_pool_config_default or
 *                         the caller.
 * @return `true` when read; `false` when `_config` is `NULL`.
 */
bool
d_pool_config_from_env(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    struct dj_pool_config*      _config
);

#endif  // D_INTERNAL_POOL_MACHINE


//==============================================================================
// 10. LAYOUT ASSERTIONS
//==============================================================================

#if (D_INTERNAL_MEM_ASSERT_LAYOUT == 1)

D_STATIC_ASSERT(offsetof(struct dj_pool, source) == 0,
                "dj_pool.source must lead the struct");

D_STATIC_ASSERT(offsetof(struct dj_pool_block, next) == 0,
                "dj_pool_block.next must lead the header");

D_STATIC_ASSERT(offsetof(struct dj_pool_handle, index) == 0,
                "dj_pool_handle.index must lead the handle");

//   A handle is two integers and must stay that way: it is copied by value
// everywhere, and it is the form that would go on a wire if a pool were ever
// serialized.
D_STATIC_ASSERT(sizeof(struct dj_pool_handle) <=
                    (2 * sizeof(dj_pool_index)),
                "dj_pool_handle has grown beyond two indices");

// the block header is the pool's only per-block cost; asserting it makes an
// added field a deliberate act rather than an accident
D_STATIC_ASSERT(sizeof(struct dj_pool_block) <=
                    (sizeof(void*) + (2 * sizeof(dj_pool_index)) +
                     sizeof(void*)),
                "dj_pool_block header has grown beyond its budget");

#endif  // D_INTERNAL_MEM_ASSERT_LAYOUT

D_EXTERN_C_END


#endif  // DJINTERP_C_MEMORY_POOL_H
