/*******************************************************************************
* djinterp [memory]                                                      arena.h
*
* The monotonic bump arena, the shared C core of the memory subframework: a
* pointer that moves forward. An allocation aligns the cursor, returns it and
* advances it, so it costs an add and a compare, and an arena carries no
* per-allocation header, free list or size class: its overhead on an object is
* the alignment padding the object asked for.
*   An arena gives nothing back one object at a time. Everything comes back at
* once: d_arena_reset takes back every byte and keeps the regions,
* d_arena_rewind takes back what was allocated since a mark, and
* d_arena_release gives every region to the source. That is the trade an
* arena makes, and it fits a phase with a known end: a parse, a frame, a
* request, a compilation unit.
*   A chained arena never moves a byte it handed out. It grows by adding a
* region, so a tree, a graph or any structure of interior pointers can be
* built in one. The regions a reset or a rewind keeps are used again, in
* chain order, before the arena asks its source for another, so a workload
* that repeats asks the source for nothing after its first pass.
*   d_arena_as_source presents an arena as a struct dj_mem_source, so a pool,
* a slab or another arena can draw its blocks from it: one upstream request,
* and every allocator of a program carved from it.
*   An arena is not thread-safe: a lock in the allocation path would cost every
* single-threaded caller, so a caller that shares one locks it.
*
* HOW TO USE
* ----------
*   Prepare an arena with d_arena_init (over a source) or d_arena_init_buffer
* (over memory of your own), allocate from it, and give everything back at
* the end of the phase:
*
*     struct dj_arena arena;
*
*     d_arena_init(&arena, NULL);
*     node = d_arena_allocate(&arena, sizeof(*node), 0);
*     ...
*     d_arena_reset(&arena);    // the next phase reuses the regions
*     ...
*     d_arena_release(&arena);  // the regions go back to the source
*
*   A mark makes the arena a stack: d_arena_mark_get, allocate, then
* d_arena_rewind to the mark.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time. Each arena's source,
* first region, budget, region alignment and growth policy are the arguments
* of its init (struct dj_arena_config).
*
* CONFIGURATION
* -------------
*   The D_CFG_ARENA_* knobs of config/c/memory/cfg_arena.h: whether an arena may
* hold more than one region, how the next region is sized, the regions'
* geometry, mark and rewind, and the optional calls (d_arena_extend,
* d_arena_pop_last, d_arena_owns, d_arena_as_source). cfg_mem_common.h's
* D_CFG_MEM_* knobs, the counter width, accounting, poisoning and guard bands
* among them, reach the arena too.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/memory/arena.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  TYPES
    -----
    1.  The growth policy
         1.  dj_arena_growth
    2.  Regions and the arena
         1.  dj_arena_region
         2.  dj_arena
         3.  D_ARENA_FLAG_FOREIGN_HEAD
         4.  D_ARENA_FLAG_FIXED
    3.  Configuration and marks
         1.  dj_arena_config
         2.  dj_arena_mark
2.  LIFECYCLE
    ---------
    1.  Initialization
    2.  Bulk reclamation
3.  ALLOCATION
    ----------
    1.  Allocation
    2.  The last allocation
4.  MARK AND REWIND
    ---------------
    1.  Marks
5.  QUERIES
    -------
    1.  Population
    2.  Accounting and ownership
6.  COMPOSITION
    -----------
    1.  The arena as a source
7.  LAYOUT ASSERTIONS
    -----------------
    1.  The headers' budget
*/

#ifndef DJINTERP_C_MEMORY_ARENA_H
#define DJINTERP_C_MEMORY_ARENA_H 1

// std
#include <stddef.h>                           // offsetof
// djinterp
#include "../djinterp.h"                      // framework root
#include "./mem_common.h"                     // dj_mem_size, dj_mem_status,
                                              // dj_mem_block, dj_mem_stats
#include "./mem_source.h"                     // struct dj_mem_source
#include "../../config/c/memory/cfg_arena.h"  // D_INTERNAL_ARENA_*
#include "../../config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_*
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  TYPES
//==============================================================================

// 1.1    The growth policy
//------------------------------------------------------------------------------
// 1.1.1
// dj_arena_growth
//   enum: how a chained arena sizes each next region. Declared whatever
// D_CFG_ARENA_CHAIN says, so that code naming a policy compiles on a build
// that cannot chain; such an arena never grows, so the policy goes unread.
enum dj_arena_growth
{
    // every region is the same size: bounded waste, linear upstream calls
    D_ARENA_GROWTH_FIXED       = 0,

    // each region exceeds the last by a constant step
    D_ARENA_GROWTH_LINEAR      = 1,

    // each region is NUM/DEN times the last: logarithmic upstream calls
    D_ARENA_GROWTH_EXPONENTIAL = 2
};

// 1.2    Regions and the arena
//------------------------------------------------------------------------------
// 1.2.1
// dj_arena_region
//   struct: the header of one contiguous region, at the front of the block
// obtained from the source; the payload follows it, aligned to the arena's
// region alignment. It is paid once per region, never per allocation, and
// only `used` is read on the hot path, so a field added here is weighed
// against every region of every arena of a program.
struct dj_arena_region
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    struct dj_arena_region* next;      // the next region, or NULL
#endif  // D_INTERNAL_ARENA_CHAIN
    dj_mem_size             capacity;  // payload bytes in this region
    dj_mem_size             used;      // payload bytes handed out
};

// 1.2.2
// dj_arena
//   struct: a monotonic bump allocator over one or more regions. The regions
// form a chain in cursor order: those before the cursor's region are spent
// until the next reset or rewind, and every region after it is empty, kept
// by a reset or a rewind for the allocations that follow.
struct dj_arena
{
    // where regions come from, resolved once at init rather than on every
    // allocation
    struct dj_mem_source    source;

    // the first region; without chaining, the only one
    struct dj_arena_region* head;

    // the payload size of the next region to request. An unchained arena
    // requests one region, and an arena configured with a first-region size
    // must get that size, so the field is kept in both shapes
    dj_mem_size             next_bytes;

#if (D_INTERNAL_ARENA_CHAIN == 1)
    struct dj_arena_region* current;       // the region the cursor is in
    struct dj_arena_region* tail;          // the last region of the chain
    dj_mem_size             region_count;  // the regions in the chain
#endif  // D_INTERNAL_ARENA_CHAIN

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)
    void*                   last_ptr;      // the most recent allocation
    dj_mem_size             last_size;     // its size; 0 when none is popable
#endif  // D_INTERNAL_ARENA_LAST_ALLOC

    dj_mem_size             capacity;      // payload bytes across the regions
    dj_mem_size             max_bytes;     // ceiling on capacity; 0 for none
    dj_mem_size             align;         // the regions' alignment
    uint32_t                flags;         // D_ARENA_FLAG_*

#if (D_INTERNAL_ARENA_GROWTH_RUNTIME == 1)
    enum dj_arena_growth    growth;        // how the next region is sized
#endif  // D_INTERNAL_ARENA_GROWTH_RUNTIME

#if (D_INTERNAL_MEM_STATS == 1)
    struct dj_mem_stats     stats;         // the accounting
#endif  // D_INTERNAL_MEM_STATS
};

// 1.2.3
// D_ARENA_FLAG_FOREIGN_HEAD
//   constant: the first region lies in memory the caller supplied, so
// d_arena_release does not give it to the source. This is what lets
// d_arena_init_buffer make an ordinary arena.
#define D_ARENA_FLAG_FOREIGN_HEAD ((uint32_t)0x00000001u)

// 1.2.4
// D_ARENA_FLAG_FIXED
//   constant: the arena never obtains another region, whatever the build
// supports; the per-arena form of D_CFG_ARENA_CHAIN 0.
#define D_ARENA_FLAG_FIXED ((uint32_t)0x00000002u)

// 1.3    Configuration and marks
//------------------------------------------------------------------------------
// 1.3.1
// dj_arena_config
//   struct: how one arena differs from the configured defaults. A zero field
// means its default, except `growth`, whose zero is D_ARENA_GROWTH_FIXED: a
// caller starts from d_arena_config_default, which names the configured
// policy, and changes the fields it cares about.
struct dj_arena_config
{
    // where regions come from; unset (zeroed) for the configured default
    struct dj_mem_source source;

    // the payload size of the first region; 0 for D_CFG_ARENA_REGION_BYTES
    dj_mem_size          initial_bytes;

    // a ceiling on the payload of every region together; 0 for none. Past
    // it, allocation reports D_MEM_ERR_EXHAUSTED rather than asking the
    // source, which turns an arena into a budget
    dj_mem_size          max_bytes;

    // the alignment regions are requested at; 0 for the configured default
    dj_mem_size          align;

    // how the next region is sized; read only where the policy is a field
    // (D_CFG_ARENA_GROWTH_RUNTIME)
    enum dj_arena_growth growth;
};

#if (D_INTERNAL_ARENA_MARKS == 1)

// 1.3.2
// dj_arena_mark
//   struct: a position in an arena, taken by d_arena_mark_get and returned
// to by d_arena_rewind. The caller holds it and the arena keeps no record of
// it, so marks nest and cost the arena nothing. A reset, a release and a
// rewind to an earlier mark invalidate it.
struct dj_arena_mark
{
    struct dj_arena_region* region;  // the cursor's region when taken
    dj_mem_size             used;    // that region's used bytes when taken
};

#endif  // D_INTERNAL_ARENA_MARKS


//==============================================================================
// 2.  LIFECYCLE
//==============================================================================

// 2.1    Initialization
//------------------------------------------------------------------------------
/**
 * @brief Builds the configuration an arena takes when it is given none.
 *
 * @note Every field is the zero d_arena_init reads as its default, and
 *       `growth` names the configured policy, so changing one field of the
 *       result changes one thing.
 *
 * @return the configuration of the configured defaults.
 */
struct dj_arena_config
d_arena_config_default(void);

/**
 * @brief Prepares an arena over a source; obtains no memory.
 *
 * @note The first region is taken on the first allocation, so an arena that
 *       is made and never used costs its struct alone.
 *
 * @param[out] _arena   the arena to prepare; not `NULL`.
 * @param[in]  _config  how it differs from the defaults; `NULL` for no
 *                      difference.
 * @pre `_arena` holds no region: one in use is released first, or its
 *      regions are lost to it.
 * @return `D_MEM_OK`; `D_MEM_ERR_NULL` when `_arena` is `NULL`; or
 *         `D_MEM_ERR_INVALID` when the configuration names an inadmissible
 *         alignment, which leaves the arena empty and with no source: it
 *         allocates nothing, d_arena_is_valid says it is not valid, and
 *         releasing it is safe.
 */
enum dj_mem_status
d_arena_init(
    struct dj_arena*              _arena,
    const struct dj_arena_config* _config
);

/**
 * @brief Prepares an arena over memory the caller owns, with no source.
 *
 * @note The arena puts its one region's header at the first suitably aligned
 *       address of the buffer and hands out the rest. It never obtains a
 *       second region, and d_arena_release gives the buffer to no one.
 *
 * @param[out] _arena   the arena to prepare; not `NULL`.
 * @param[in]  _buffer  the memory; not `NULL`, and it outlives the arena.
 * @param[in]  _bytes   its length: room for the alignment padding, a region
 *                      header and at least one byte.
 * @return `D_MEM_OK`; `D_MEM_ERR_NULL` when a pointer is `NULL`; or
 *         `D_MEM_ERR_INVALID` when the buffer is too small to hold a region,
 *         which leaves the arena empty and with no source: it allocates
 *         nothing, leaves the buffer alone, and releasing it is safe.
 */
enum dj_mem_status
d_arena_init_buffer(
    struct dj_arena* _arena,
    void*            _buffer,
    dj_mem_size      _bytes
);

// 2.2    Bulk reclamation
//------------------------------------------------------------------------------
/**
 * @brief Takes back every byte the arena handed out, and keeps its regions.
 *
 * @note No destructor runs: the arena deals in storage, and the caller
 *       finishes anything with a lifetime first. The allocations that follow
 *       are served from the kept regions, in chain order, before the arena
 *       asks its source for another.
 *
 * @param[in,out] _arena  the arena; `NULL` does nothing.
 * @post every pointer the arena handed out, and every mark taken from it, is
 *       invalid; the arena holds the same regions, all of them empty.
 */
void
d_arena_reset(
    struct dj_arena* _arena
);

/**
 * @brief Gives every region but the first back to the source, then resets.
 *
 * @note The middle ground between reset and release: an arena that spiked
 *       once gives the spike back and keeps the region it always uses.
 *
 * @param[in,out] _arena  the arena; `NULL` does nothing.
 * @post as d_arena_reset; the arena holds one region at most.
 */
void
d_arena_trim(
    struct dj_arena* _arena
);

/**
 * @brief Gives every region back to the source, and leaves the arena empty
 *        and ready for use.
 *
 * @note A region the caller supplied (d_arena_init_buffer) is given to no
 *       one.
 *
 * @param[in,out] _arena  the arena; `NULL` does nothing.
 * @post as d_arena_reset; the arena holds no region. An arena that was over
 *       the caller's buffer has no source left, and allocates nothing more.
 */
void
d_arena_release(
    struct dj_arena* _arena
);


//==============================================================================
// 3.  ALLOCATION
//==============================================================================

// 3.1    Allocation
//------------------------------------------------------------------------------
/**
 * @brief Allocates bytes from the arena.
 *
 * @note A request is served from the cursor's region; failing that, from the
 *       first region kept ahead of the cursor that can hold it, which moves
 *       up to just after the cursor; failing that, from a new region the
 *       source supplies, linked just after the cursor.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _bytes  the size; 0 returns `NULL`, and is no error.
 * @param[in]     _align  the alignment, a power of two; 0 for the configured
 *                        default.
 * @return the bytes, uninitialized (poisoned or zeroed where the build says
 *         so), or `NULL` when the arena can neither serve the request nor
 *         grow to.
 */
void*
d_arena_allocate(
    struct dj_arena* _arena,
    dj_mem_size      _bytes,
    dj_mem_size      _align
);

/**
 * @brief Allocates bytes from the arena, and says why when it cannot.
 *
 * @note Served as d_arena_allocate serves a request.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _bytes  the size; not 0.
 * @param[in]     _align  the alignment, a power of two; 0 for the configured
 *                        default.
 * @param[out]    _out    the block, or the empty block on failure; not
 *                        `NULL`.
 * @return `D_MEM_OK`; `D_MEM_ERR_NULL` when a pointer is `NULL`;
 *         `D_MEM_ERR_INVALID` for a zero size or an inadmissible alignment;
 *         `D_MEM_ERR_OVERFLOW` when the size, with its guard bands and its
 *         padding, cannot be counted; or `D_MEM_ERR_EXHAUSTED` when no
 *         region can hold it and the arena may not, or could not, grow.
 */
enum dj_mem_status
d_arena_allocate_ex(
    struct dj_arena*     _arena,
    dj_mem_size          _bytes,
    dj_mem_size          _align,
    struct dj_mem_block* _out
);

/**
 * @brief Allocates storage for `_count` elements of `_element_size` bytes.
 *
 * @note The product is checked: a count that overflowed it would give an
 *       allocation smaller than the caller believes it has.
 *
 * @param[in,out] _arena         the arena; not `NULL`.
 * @param[in]     _count         the element count.
 * @param[in]     _element_size  the size of one element.
 * @param[in]     _align         the alignment, a power of two; 0 for the
 *                               configured default.
 * @return the storage, or `NULL` when the product overflows or the arena
 *         cannot serve it.
 */
void*
d_arena_allocate_array(
    struct dj_arena* _arena,
    dj_mem_size      _count,
    dj_mem_size      _element_size,
    dj_mem_size      _align
);

/**
 * @brief Allocates zeroed storage for `_count` elements of `_element_size`
 *        bytes.
 *
 * @note A count of 0 is served as 1, so that `NULL` always means the
 *       allocation failed and never that the array is empty. The product is
 *       checked, as d_arena_allocate_array checks it.
 *
 * @param[in,out] _arena         the arena; not `NULL`.
 * @param[in]     _count         the element count.
 * @param[in]     _element_size  the size of one element; not 0.
 * @param[in]     _align         the alignment, a power of two; 0 for the
 *                               configured default.
 * @return the storage, every byte 0, or `NULL` when the product overflows or
 *         the arena cannot serve it.
 */
void*
d_arena_allocate_zeroed_array(
    struct dj_arena* _arena,
    dj_mem_size      _count,
    dj_mem_size      _element_size,
    dj_mem_size      _align
);

/**
 * @brief Gives an array room for more elements: in place where it is the
 *        arena's most recent allocation and its region has room, by a copy
 *        otherwise; the elements past those it holds are zeroed.
 *
 * @note In place only where D_CFG_ARENA_LAST_ALLOC builds d_arena_extend,
 *       which this calls; without it, every growth is a copy. An array
 *       appended to in a loop, with nothing else allocated between its
 *       growths, then never moves. The growth policy is the caller's: double
 *       `_capacity`, say, and pass that as `_wanted`.
 *
 * @param[in,out] _arena         the arena; not `NULL`.
 * @param[in]     _data          the array; `NULL` when it has no storage yet.
 * @param[in]     _count         the elements it holds, which are kept; at most
 *                               `_capacity`.
 * @param[in]     _capacity      the elements it has room for; 0 with `_data`
 *                               `NULL`.
 * @param[in]     _wanted        the elements to make room for; more than
 *                               `_capacity`.
 * @param[in]     _element_size  the size of one element; not 0.
 * @param[in]     _align         the alignment it was allocated at; 0 for the
 *                               configured default.
 * @return the array, which is `_data` when it grew in place, its first
 *         `_count` elements kept and the rest zeroed; or `NULL` on failure, a
 *         size that overflows among them, which leaves `_data` as it was.
 * @post when the result is not `_data`, the old storage stays allocated, and
 *       unused, until the next reset or rewind.
 */
void*
d_arena_grow_array(
    struct dj_arena* _arena,
    void*            _data,
    dj_mem_size      _count,
    dj_mem_size      _capacity,
    dj_mem_size      _wanted,
    dj_mem_size      _element_size,
    dj_mem_size      _align
);

/**
 * @brief Copies a range of bytes into the arena.
 *
 * @param[in,out] _arena   the arena; not `NULL`.
 * @param[in]     _source  the bytes; `NULL` returns `NULL`.
 * @param[in]     _bytes   how many; 0 returns `NULL`.
 * @param[in]     _align   the alignment, a power of two; 0 for the
 *                         configured default.
 * @return the copy, or `NULL` when the arena cannot serve it.
 */
void*
d_arena_duplicate(
    struct dj_arena* _arena,
    const void*      _source,
    dj_mem_size      _bytes,
    dj_mem_size      _align
);

/**
 * @brief Copies a null-terminated string into the arena, terminator and all.
 *
 * @note The copy is aligned to 1: a string needs no more, and a stricter
 *       alignment would pad the commonest allocation an arena makes.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _text   the string; `NULL` returns `NULL`.
 * @return the copy, or `NULL` when the arena cannot serve it.
 */
char*
d_arena_duplicate_string(
    struct dj_arena* _arena,
    const char*      _text
);

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)

// 3.2    The last allocation
//------------------------------------------------------------------------------
/**
 * @brief Grows an allocation: in place when it is the arena's most recent
 *        and its region has room, by a copy otherwise.
 *
 * @note A buffer appended to in a loop grows in place each time nothing
 *       else was allocated between, which makes a growable buffer on an
 *       arena cost a compare and an add per growth.
 *
 * @param[in,out] _arena      the arena; not `NULL`.
 * @param[in]     _ptr        the allocation; not `NULL`.
 * @param[in]     _old_bytes  its size.
 * @param[in]     _new_bytes  the size wanted; at least `_old_bytes`.
 * @param[in]     _align      the alignment it was allocated at.
 * @return the grown allocation, which is `_ptr` when it grew in place, or
 *         `NULL` on failure, which leaves `_ptr` as it was.
 * @post when the result is not `_ptr`, the bytes at `_ptr` stay allocated,
 *       and unused, until the next reset or rewind.
 */
void*
d_arena_extend(
    struct dj_arena* _arena,
    void*            _ptr,
    dj_mem_size      _old_bytes,
    dj_mem_size      _new_bytes,
    dj_mem_size      _align
);

/**
 * @brief Gives the arena's most recent allocation back.
 *
 * @note The one release an arena can make: an allocation that is not the
 *       most recent is refused, not ignored. The alignment padding before
 *       it is not recovered, nor is the part of its leading guard wider than
 *       one band.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _ptr    the allocation; not `NULL`.
 * @param[in]     _bytes  its size.
 * @return `true` when it was the most recent allocation and is given back;
 *         `false`, with nothing changed, otherwise.
 * @post on `true`, `_ptr` is invalid.
 */
bool
d_arena_pop_last(
    struct dj_arena* _arena,
    void*            _ptr,
    dj_mem_size      _bytes
);

#endif  // D_INTERNAL_ARENA_LAST_ALLOC


//==============================================================================
// 4.  MARK AND REWIND
//==============================================================================

#if (D_INTERNAL_ARENA_MARKS == 1)

// 4.1    Marks
//------------------------------------------------------------------------------
/**
 * @brief Takes a mark: the arena's position, to rewind to later.
 *
 * @note Marks nest: taking several and rewinding to them in reverse order is
 *       a stack, with no record kept per allocation.
 *
 * @param[in] _arena  the arena; `NULL` gives an empty mark.
 * @return the mark. A mark from an arena with no region yet is empty, and
 *         rewinding to it empties the arena.
 */
struct dj_arena_mark
d_arena_mark_get(
    const struct dj_arena* _arena
);

/**
 * @brief Returns the arena to a mark.
 *
 * @note Everything allocated since the mark comes back. The regions it
 *       filled are kept, empty, ahead of the cursor, so a burst after the
 *       rewind asks the source for nothing a burst before it obtained.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _mark   a mark taken from this arena since its last reset,
 *                        and not invalidated by a rewind to an earlier mark.
 * @return `D_MEM_OK`; `D_MEM_ERR_NULL` when `_arena` is `NULL`; or, where
 *         D_CFG_ARENA_VALIDATE_MARKS is on, `D_MEM_ERR_FOREIGN` for a mark
 *         that names no region of this arena, which changes nothing. Any
 *         other misused mark is undefined.
 * @post every pointer allocated since the mark, and every mark taken since
 *       it, is invalid.
 */
enum dj_mem_status
d_arena_rewind(
    struct dj_arena*     _arena,
    struct dj_arena_mark _mark
);

#endif  // D_INTERNAL_ARENA_MARKS


//==============================================================================
// 5.  QUERIES
//==============================================================================

// 5.1    Population
//------------------------------------------------------------------------------
/**
 * @brief Whether an arena has been prepared.
 *
 * @param[in] _arena  the arena; may be `NULL`.
 * @return `true` when the arena has a usable source or a region already;
 *         `false` for `NULL` or an arena with neither. A prepared arena
 *         that has allocated nothing yet is valid.
 */
bool
d_arena_is_valid(
    const struct dj_arena* _arena
);

/**
 * @brief The bytes the arena has handed out, guard bands and alignment
 *        padding included.
 *
 * @param[in] _arena  the arena; may be `NULL`.
 * @return the bytes, or 0 for `NULL`.
 */
dj_mem_size
d_arena_used(
    const struct dj_arena* _arena
);

/**
 * @brief The payload bytes of every region the arena holds, the kept ones
 *        included; region headers are overhead, not capacity.
 *
 * @param[in] _arena  the arena; may be `NULL`.
 * @return the bytes, or 0 for `NULL`.
 */
dj_mem_size
d_arena_capacity(
    const struct dj_arena* _arena
);

/**
 * @brief The largest request the arena can serve without asking its source
 *        for more.
 *
 * @note It is the larger of the bytes left in the cursor's region and the
 *       size of the largest region kept ahead of it, each of which is
 *       empty. Alignment padding and guard bands are not deducted, so it is
 *       an upper bound, exact when they are zero.
 *
 * @param[in] _arena  the arena; may be `NULL`.
 * @return the bytes, or 0 for `NULL` or an arena with no region.
 */
dj_mem_size
d_arena_remaining(
    const struct dj_arena* _arena
);

/**
 * @brief The regions the arena holds, the kept ones included.
 *
 * @param[in] _arena  the arena; may be `NULL`.
 * @return the count: 0 or 1 in a build without chaining, and 0 for `NULL`.
 */
dj_mem_size
d_arena_region_count(
    const struct dj_arena* _arena
);

// 5.2    Accounting and ownership
//------------------------------------------------------------------------------
/**
 * @brief Copies out the arena's accounting.
 *
 * @param[in]  _arena  the arena; not `NULL`.
 * @param[out] _out    the copy; not `NULL`.
 * @return `D_MEM_OK`; `D_MEM_ERR_NULL` when a pointer is `NULL`; or
 *         `D_MEM_ERR_UNSUPPORTED` in a build that keeps no accounting, with
 *         `*_out` zeroed.
 */
enum dj_mem_status
d_arena_stats(
    const struct dj_arena* _arena,
    struct dj_mem_stats*   _out
);

#if (D_INTERNAL_ARENA_OWNS == 1)

/**
 * @brief Whether a pointer lies in memory the arena hands out.
 *
 * @note A walk of the regions, so a diagnostic, not a hot-path call. A
 *       pointer into a region's payload counts; one into its header does
 *       not.
 *
 * @param[in] _arena  the arena; may be `NULL`.
 * @param[in] _ptr    the pointer; may be `NULL`.
 * @return `true` when `_ptr` lies in the payload of a region of the arena;
 *         `false` otherwise, and for `NULL`.
 */
bool
d_arena_owns(
    const struct dj_arena* _arena,
    const void*            _ptr
);

#endif  // D_INTERNAL_ARENA_OWNS


//==============================================================================
// 6.  COMPOSITION
//==============================================================================

#if (D_INTERNAL_ARENA_AS_SOURCE == 1)

// 6.1    The arena as a source
//------------------------------------------------------------------------------
/**
 * @brief Presents the arena as a byte source, for a pool, a slab or another
 *        arena to draw its blocks from.
 *
 * @note The source's release gives a block back only when it is the arena's
 *       most recent allocation and last-allocation tracking is built, and
 *       does nothing otherwise. Its max_size is an upper bound on the next
 *       request it can serve: the larger of d_arena_remaining and what the
 *       arena could still obtain from its own source within its budget.
 *
 * @param[in] _arena  the arena; `NULL` gives the unset source.
 * @pre the arena outlives every allocator that draws from it.
 * @return the source.
 */
struct dj_mem_source
d_arena_as_source(
    struct dj_arena* _arena
);

#endif  // D_INTERNAL_ARENA_AS_SOURCE


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

#if (D_INTERNAL_MEM_ASSERT_LAYOUT == 1)

// 7.1    The headers' budget
//------------------------------------------------------------------------------
// the region header is the arena's only per-region cost, so its size is
// asserted rather than assumed: a field added to it is paid by every region
// of every arena of a program, and this is what makes adding one deliberate.
D_STATIC_ASSERT(offsetof(struct dj_arena, source) == 0,
                "dj_arena.source must lead the struct");

#if (D_INTERNAL_ARENA_CHAIN == 1)
D_STATIC_ASSERT(offsetof(struct dj_arena_region, next) == 0,
                "dj_arena_region.next must lead the header");
#else
D_STATIC_ASSERT(offsetof(struct dj_arena_region, capacity) == 0,
                "dj_arena_region.capacity must lead the unchained header");
#endif  // D_INTERNAL_ARENA_CHAIN

D_STATIC_ASSERT(sizeof(struct dj_arena_region) <=
                    ((3 * sizeof(dj_mem_size)) + sizeof(void*)),
                "dj_arena_region header has grown beyond its budget");

#endif  // D_INTERNAL_MEM_ASSERT_LAYOUT

D_EXTERN_C_END


#endif  // DJINTERP_C_MEMORY_ARENA_H
