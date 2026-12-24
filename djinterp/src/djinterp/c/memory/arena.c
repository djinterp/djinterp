/*******************************************************************************
* djinterp [memory]                                                      arena.c
*
* The monotonic bump arena (arena.h): the regions' geometry and chain, the
* growth policy, the bump and the reuse of the regions a reset or a rewind
* keeps, the lifecycle, mark and rewind, the queries, and the operation table
* that presents an arena as a dj_mem_source.
*   The chain is kept in cursor order. Every region after the cursor's is
* empty, and the cursor moves only to a region just after it: a kept region
* that serves a request moves up to there, and a new region is linked in
* there. So what was allocated since a mark lies in the mark's region past
* its offset, or in a region after it, which is the premise rewind rests on.
*   A build without chaining has one region, and the chain's functions
* collapse to it; the two whose work differs in shape, linking a region in
* and moving one up, are chosen per build.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/arena.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/
#include "../../../../inc/djinterp/c/memory/arena.h"  // corresponding header
// std
#include <stddef.h>  // size_t, NULL
#include <string.h>  // memcpy, memset, strlen
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"           // framework root
#include "../../../../inc/djinterp/c/memory/mem_common.h"  // d_mem_* kernels
#include "../../../../inc/djinterp/c/memory/mem_source.h"  // d_mem_source_*
#include "../../../../inc/djinterp/config/c/memory/cfg_arena.h"  // D_INTERNAL_ARENA_*
#include "../../../../inc/djinterp/config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_STATS
#include "../../../../inc/djinterp/config/c/memory/cfg_mem_source.h"  // D_INTERNAL_MEM_SOURCE_*
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t


//==============================================================================
// 1.  REGIONS
//==============================================================================

/**
 * @brief Where a region's payload begins, from its header.
 *
 * @param[in] _align  the arena's region alignment.
 * @return the header's size rounded up to `_align`.
 *
 * The block is requested at `_align`, so this offset lands the payload on an
 * `_align` boundary and leaves no arithmetic for allocation time.
 */
static
dj_mem_size
d_internal_arena_payload_offset(
    dj_mem_size _align
)
{
    return d_mem_align_up((dj_mem_size)sizeof(struct dj_arena_region),
                          _align);
}

/**
 * @brief The address of a region's payload.
 *
 * @param[in] _region  the region; not `NULL`.
 * @param[in] _align   the arena's region alignment.
 * @return the payload's first byte.
 */
static
char*
d_internal_arena_payload(
    struct dj_arena_region* _region,
    dj_mem_size             _align
)
{
    return ( (char*)_region +
             (size_t)d_internal_arena_payload_offset(_align) );
}

/**
 * @brief The size of the block that backs a region of a given capacity.
 *
 * @param[in] _capacity  the region's payload capacity.
 * @param[in] _align     the arena's region alignment.
 * @return the block's bytes, or 0 when they cannot be counted.
 *
 * Computed rather than stored, which keeps the header to three fields: the
 * alignment is fixed for the arena's life, so the formula gives at release
 * the size it gave at growth.
 */
static
dj_mem_size
d_internal_arena_block_bytes(
    dj_mem_size _capacity,
    dj_mem_size _align
)
{
    const dj_mem_size offset = d_internal_arena_payload_offset(_align);

    // a capacity this near the counter's limit leaves no room for the header
    if (d_mem_add_would_overflow(offset,
                                 _capacity))
    {
        return 0;
    }

    return (dj_mem_size)(offset + _capacity);
}

/**
 * @brief The region the cursor is in.
 *
 * @param[in] _arena  the arena; not `NULL`.
 * @return the region, or `NULL` when the arena holds none.
 *
 * A field of a chained arena; without chaining, the head is the only region
 * there is.
 */
static
struct dj_arena_region*
d_internal_arena_current(
    const struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    return _arena->current;
#else
    return _arena->head;
#endif  // D_INTERNAL_ARENA_CHAIN
}

/**
 * @brief The region after another in the chain.
 *
 * @param[in] _region  the region; not `NULL`.
 * @return the next region, or `NULL` after the last; always `NULL` without
 *         chaining, so a walk of the chain is written once.
 */
static
struct dj_arena_region*
d_internal_arena_next(
    const struct dj_arena_region* _region
)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    return _region->next;
#else
    D_MEM_UNUSED(_region);

    return NULL;
#endif  // D_INTERNAL_ARENA_CHAIN
}

/**
 * @brief Puts the cursor in a region.
 *
 * @param[in,out] _arena   the arena; not `NULL`.
 * @param[in]     _region  the region, already in the chain; `NULL` only for
 *                         an arena with no region.
 *
 * Without chaining the cursor is always in the head, so there is nothing to
 * move.
 */
static
void
d_internal_arena_set_cursor(
    struct dj_arena*        _arena,
    struct dj_arena_region* _region
)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    _arena->current = _region;
#else
    D_MEM_UNUSED(_arena);
    D_MEM_UNUSED(_region);
#endif  // D_INTERNAL_ARENA_CHAIN

    return;
}

/**
 * @brief Forgets the chain: no cursor, no tail, no regions counted.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 *
 * Leaves `head` to the caller, which has just released or adopted it.
 */
static
void
d_internal_arena_clear_chain(
    struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_CHAIN == 1)
    _arena->current      = NULL;
    _arena->tail         = NULL;
    _arena->region_count = 0;
#else
    D_MEM_UNUSED(_arena);
#endif  // D_INTERNAL_ARENA_CHAIN

    return;
}

// forward declarations
/**
 * @brief Links a new, empty region in just after the cursor, and moves the
 *        cursor to it.
 *
 * @param[in,out] _arena   the arena; not `NULL`.
 * @param[in,out] _region  the region; not `NULL`, and in no chain.
 */
static
void
d_internal_arena_link(
    struct dj_arena*        _arena,
    struct dj_arena_region* _region
);

/**
 * @brief Moves a region kept ahead of the cursor up to just after it, and
 *        moves the cursor to it.
 *
 * @param[in,out] _arena   the arena; not `NULL`, and holding a region.
 * @param[in,out] _before  the region just before `_region` in the chain.
 * @param[in,out] _region  the region, ahead of the cursor.
 */
static
void
d_internal_arena_move_up(
    struct dj_arena*        _arena,
    struct dj_arena_region* _before,
    struct dj_arena_region* _region
);

#if (D_INTERNAL_ARENA_CHAIN == 1)

/*
d_internal_arena_link
  Linked after the cursor rather than at the tail, so the regions kept ahead
of the cursor stay ahead of the new one: the chain stays in cursor order, and
every region after the new cursor is still empty. The tail moves only when
the cursor's region was the tail. An arena with no region takes this one as
its head, and then its tail and cursor too.
*/
static
void
d_internal_arena_link(
    struct dj_arena*        _arena,
    struct dj_arena_region* _region
)
{
    struct dj_arena_region* const current = _arena->current;

    // the first region heads the chain; any other follows the cursor's
    if (current)
    {
        _region->next = current->next;
        current->next = _region;
    }
    else
    {
        _region->next = NULL;
        _arena->head  = _region;
    }

    // the tail moves only when the region was linked after it
    if (_arena->tail == current)
    {
        _arena->tail = _region;
    }

    _arena->current      = _region;
    _arena->region_count = (dj_mem_size)(_arena->region_count + 1);

    return;
}

/*
d_internal_arena_move_up
  Unlinked from where it was and linked in after the cursor, the region
leaves the regions it was behind ahead of the new cursor, so the chain stays
in cursor order and the regions passed over wait for the requests after this
one. When the region was the tail, the one before it becomes the tail.
*/
static
void
d_internal_arena_move_up(
    struct dj_arena*        _arena,
    struct dj_arena_region* _before,
    struct dj_arena_region* _region
)
{
    struct dj_arena_region* const current = _arena->current;

    // a region already just after the cursor stays where it is
    if (_before != current)
    {
        _before->next = _region->next;

        // the region leaves the tail; the one before it takes its place
        if (_arena->tail == _region)
        {
            _arena->tail = _before;
        }

        _region->next = current->next;
        current->next = _region;
    }

    _arena->current = _region;

    return;
}

#else

/*
d_internal_arena_link
  Without chaining the arena takes one region, its head.
*/
static
void
d_internal_arena_link(
    struct dj_arena*        _arena,
    struct dj_arena_region* _region
)
{
    _arena->head = _region;

    return;
}

/*
d_internal_arena_move_up
  Without chaining no region is kept ahead of the cursor, so nothing is ever
moved: the walk that would call this finds no region to walk.
*/
static
void
d_internal_arena_move_up(
    struct dj_arena*        _arena,
    struct dj_arena_region* _before,
    struct dj_arena_region* _region
)
{
    D_MEM_UNUSED(_arena);
    D_MEM_UNUSED(_before);
    D_MEM_UNUSED(_region);

    return;
}

#endif  // D_INTERNAL_ARENA_CHAIN

/**
 * @brief Empties a region down to an offset.
 *
 * @param[in]     _arena   the arena; not `NULL`.
 * @param[in,out] _region  the region; not `NULL`.
 * @param[in]     _used    the offset its used bytes go back to.
 *
 * The bytes given back are poisoned where the build says so. An offset past
 * the region's used bytes moves the cursor forward over bytes nothing holds,
 * which wastes them and harms nothing.
 */
static
void
d_internal_arena_truncate(
    const struct dj_arena*  _arena,
    struct dj_arena_region* _region,
    dj_mem_size             _used
)
{
    // what is given back is poisoned
    if (_region->used > _used)
    {
        d_mem_poison_free(
            (void*)(d_internal_arena_payload(_region,
                                             _arena->align) +
                    (size_t)_used),
            (dj_mem_size)(_region->used - _used));
    }

    _region->used = _used;

    return;
}

/**
 * @brief The capacity of the largest region kept ahead of the cursor.
 *
 * @param[in] _arena  the arena; not `NULL`.
 * @return the capacity, or 0 when no region is kept ahead.
 *
 * Every region ahead of the cursor is empty, so its capacity is what it can
 * hold.
 */
static
dj_mem_size
d_internal_arena_largest_ahead(
    const struct dj_arena* _arena
)
{
    const struct dj_arena_region* const current =
        d_internal_arena_current(_arena);

    // an arena with no region keeps nothing
    if (!current)
    {
        return 0;
    }

    dj_mem_size largest = 0;

    // the regions after the cursor's, each empty
    for (const struct dj_arena_region* region = d_internal_arena_next(current);
         region;
         region = d_internal_arena_next(region))
    {
        // the largest so far
        if (region->capacity > largest)
        {
            largest = region->capacity;
        }
    }

    return largest;
}

/**
 * @brief Forgets the most recent allocation, so it can no longer be
 *        extended in place or popped.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 */
static
void
d_internal_arena_forget_last(
    struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)
    _arena->last_ptr  = NULL;
    _arena->last_size = 0;
#else
    D_MEM_UNUSED(_arena);
#endif  // D_INTERNAL_ARENA_LAST_ALLOC

    return;
}


//==============================================================================
// 2.  GROWTH
//==============================================================================

/**
 * @brief Whether the arena may obtain another region.
 *
 * @param[in] _arena  the arena; not `NULL`.
 * @return `true` when it is not fixed and, in a build without chaining, holds
 *         no region yet; `false` otherwise.
 */
static
bool
d_internal_arena_can_grow(
    const struct dj_arena* _arena
)
{
    return ( ((_arena->flags & D_ARENA_FLAG_FIXED) == 0) &&
             ( (D_INTERNAL_ARENA_CHAIN == 1) ||
               (_arena->head == NULL) ) );
}

/**
 * @brief The growth policy in force for an arena.
 *
 * @param[in] _arena  the arena; not `NULL`.
 * @return the arena's own policy where the policy is a field, or the
 *         compile-time one where it is pinned.
 */
static
enum dj_arena_growth
d_internal_arena_growth_policy(
    const struct dj_arena* _arena
)
{
#if (D_INTERNAL_ARENA_GROWTH_RUNTIME == 1)
    return _arena->growth;
#else
    D_MEM_UNUSED(_arena);

    return (enum dj_arena_growth)D_INTERNAL_ARENA_GROWTH;
#endif  // D_INTERNAL_ARENA_GROWTH_RUNTIME
}

/**
 * @brief The payload capacity of the next region.
 *
 * @param[in] _arena   the arena; not `NULL`.
 * @param[in] _needed  the payload bytes the region must hold at once.
 * @return the capacity to request, or 0 when the budget cannot cover
 *         `_needed`.
 *
 * Four constraints meet here, in order: the growth policy proposes a size;
 * the per-region ceiling caps it, so a doubling arena's twentieth region is
 * not measured in gigabytes; the need overrides both, since the ceiling
 * bounds speculation and not need; and the budget clamps the result, where a
 * clamp below the need means the arena is full, said here rather than by an
 * upstream call that could only fail.
 */
static
dj_mem_size
d_internal_arena_next_capacity(
    const struct dj_arena* _arena,
    dj_mem_size            _needed
)
{
    dj_mem_size proposed = (_arena->next_bytes != 0)
        ? _arena->next_bytes
        : D_INTERNAL_ARENA_REGION_BYTES;

    // the per-region ceiling bounds speculative growth
    if ( (D_INTERNAL_ARENA_MAX_REGION != 0) &&
         (proposed > D_INTERNAL_ARENA_MAX_REGION) )
    {
        proposed = D_INTERNAL_ARENA_MAX_REGION;
    }

    // a request larger than a region gets a region sized to it
    if (proposed < _needed)
    {
        proposed = _needed;
    }

    // without a budget, the proposal stands
    if (_arena->max_bytes == 0)
    {
        return proposed;
    }

    // a spent budget covers nothing
    if (_arena->capacity >= _arena->max_bytes)
    {
        return 0;
    }

    const dj_mem_size budget =
        (dj_mem_size)(_arena->max_bytes - _arena->capacity);

    // the budget clamps the proposal
    if (proposed > budget)
    {
        proposed = budget;
    }

    return (proposed < _needed)
        ? (dj_mem_size)0
        : proposed;
}

/**
 * @brief Advances the size the next region is proposed at, after a region of
 *        `_just_taken` bytes was added.
 *
 * @param[in,out] _arena       the arena; not `NULL`.
 * @param[in]     _just_taken  the capacity of the region just added.
 *
 * A fixed arena's next region is the size it was configured with, however
 * large the last one had to be to hold its request; the others grow from the
 * region just taken. The exponential step is an integer ratio, not a float,
 * so two builds and two languages compute the same sizes, which the parity
 * law requires. The per-region ceiling caps every policy.
 */
static
void
d_internal_arena_advance_next_bytes(
    struct dj_arena* _arena,
    dj_mem_size      _just_taken
)
{
    const enum dj_arena_growth policy = d_internal_arena_growth_policy(_arena);

    // a fixed arena keeps its configured size
    if (policy == D_ARENA_GROWTH_FIXED)
    {
        return;
    }

    dj_mem_size next = _just_taken;

    // a step past the region just taken, unless it would overflow
    if (policy == D_ARENA_GROWTH_LINEAR)
    {
        next = d_mem_add_would_overflow(_just_taken,
                                        D_INTERNAL_ARENA_GROWTH_STEP)
            ? _just_taken
            : (dj_mem_size)(_just_taken + D_INTERNAL_ARENA_GROWTH_STEP);
    }
    else if (!d_mem_mul_would_overflow(_just_taken,
                                       D_INTERNAL_ARENA_GROWTH_NUM))
    {
        next = (dj_mem_size)((_just_taken * D_INTERNAL_ARENA_GROWTH_NUM) /
                             D_INTERNAL_ARENA_GROWTH_DEN);
    }

    // the per-region ceiling bounds the proposal
    if ( (D_INTERNAL_ARENA_MAX_REGION != 0) &&
         (next > D_INTERNAL_ARENA_MAX_REGION) )
    {
        next = D_INTERNAL_ARENA_MAX_REGION;
    }

    _arena->next_bytes = next;

    return;
}

/**
 * @brief Obtains one more region from the source and links it in just after
 *        the cursor, which moves to it.
 *
 * @param[in,out] _arena   the arena; not `NULL`.
 * @param[in]     _needed  the payload bytes the region must hold.
 * @return `D_MEM_OK`; `D_MEM_ERR_OVERFLOW` when the block's size cannot be
 *         counted; or `D_MEM_ERR_EXHAUSTED` when the arena may not grow,
 *         its budget forbids it, or the source refused.
 *
 * An arena that may not grow reports exhaustion rather than
 * D_MEM_ERR_UNSUPPORTED: the caller asked for an allocation, not for growth,
 * and no room left is exhaustion however it came about. D_MEM_ERR_UNSUPPORTED
 * is kept for an operation a configuration forbids.
 */
static
enum dj_mem_status
d_internal_arena_grow(
    struct dj_arena* _arena,
    dj_mem_size      _needed
)
{
    // a fixed arena, or an unchained one with its region, takes no other
    if (!d_internal_arena_can_grow(_arena))
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    const dj_mem_size capacity = d_internal_arena_next_capacity(_arena,
                                                                _needed);

    // the budget cannot cover the need
    if (capacity == 0)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    const dj_mem_size block_bytes = d_internal_arena_block_bytes(capacity,
                                                                 _arena->align);

    // the block's size cannot be counted
    if (block_bytes == 0)
    {
        return D_MEM_ERR_OVERFLOW;
    }

    void* const block = d_mem_source_allocate(&_arena->source,
                                              block_bytes,
                                              _arena->align);

    // the source refused
    if (!block)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    struct dj_arena_region* const region = (struct dj_arena_region*)block;

    region->capacity = capacity;
    region->used     = 0;

    d_internal_arena_link(_arena,
                          region);
    d_internal_arena_advance_next_bytes(_arena,
                                        capacity);

    _arena->capacity = (dj_mem_size)(_arena->capacity + capacity);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_reserve(&_arena->stats,
                           block_bytes);
#endif  // D_INTERNAL_MEM_STATS

    return D_MEM_OK;
}


//==============================================================================
// 3.  THE BUMP
//==============================================================================

/**
 * @brief Serves a request from one region, if the region can hold it.
 *
 * @param[in]     _arena   the arena; not `NULL`.
 * @param[in,out] _region  the region; `NULL` holds nothing.
 * @param[in]     _bytes   the payload size.
 * @param[in]     _align   the normalized alignment.
 * @return the payload, or `NULL` when the region cannot hold the request,
 *         which leaves the region as it was.
 *
 * The hot path: one alignment computation, three overflow guards, one
 * comparison and one add. The span is the leading guard, the payload and the
 * trailing guard; both guards are zero-width without redzones, so it is the
 * same expression in every configuration.
 */
static
void*
d_internal_arena_bump(
    const struct dj_arena*  _arena,
    struct dj_arena_region* _region,
    dj_mem_size             _bytes,
    dj_mem_size             _align
)
{
    // an arena with no region yet holds nothing
    if (!_region)
    {
        return NULL;
    }

    char* const       base    = d_internal_arena_payload(_region,
                                                         _arena->align);
    const dj_mem_size lead    = d_mem_redzone_lead(_align);
    const dj_mem_size padding =
        d_mem_align_padding((dj_mem_size)(uintptr_t)(base + _region->used),
                            _align);

    // the cursor, padded, must be countable
    if (d_mem_add_would_overflow(_region->used,
                                 padding))
    {
        return NULL;
    }

    const dj_mem_size start = (dj_mem_size)(_region->used + padding);

    // the span, the payload with both guards, must be countable
    if ( (d_mem_add_would_overflow(_bytes,
                                   lead)) ||
         (d_mem_add_would_overflow((dj_mem_size)(_bytes + lead),
                                   D_MEM_REDZONE_BYTES)) )
    {
        return NULL;
    }

    const dj_mem_size span = (dj_mem_size)(_bytes + lead + D_MEM_REDZONE_BYTES);

    // the end must be countable
    if (d_mem_add_would_overflow(start,
                                 span))
    {
        return NULL;
    }

    // the one comparison of the hot path
    if ((dj_mem_size)(start + span) > _region->capacity)
    {
        return NULL;
    }

    _region->used = (dj_mem_size)(start + span);

    return (void*)(base + (size_t)start + (size_t)lead);
}

/**
 * @brief Serves a request from the first region kept ahead of the cursor
 *        that can hold it, and moves that region up to just after the cursor.
 *
 * @param[in,out] _arena  the arena; not `NULL`.
 * @param[in]     _bytes  the payload size.
 * @param[in]     _align  the normalized alignment.
 * @return the payload, or `NULL` when no region ahead can hold it.
 *
 * Every region ahead of the cursor is empty, so the bump either fits a
 * region or leaves it untouched, and the bump itself is the test: no region
 * that could hold the request is passed over, whatever its padding comes to.
 * First fit keeps a workload that repeats on the same regions in the same
 * order.
 */
static
void*
d_internal_arena_take_ahead(
    struct dj_arena* _arena,
    dj_mem_size      _bytes,
    dj_mem_size      _align
)
{
    struct dj_arena_region* const current = d_internal_arena_current(_arena);

    // an arena with no region keeps nothing
    if (!current)
    {
        return NULL;
    }

    struct dj_arena_region* before = current;

    // the regions ahead, in chain order: the first that fits is taken
    for (struct dj_arena_region* region = d_internal_arena_next(current);
         region;
         region = d_internal_arena_next(region))
    {
        void* const payload = d_internal_arena_bump(_arena,
                                                    region,
                                                    _bytes,
                                                    _align);

        // this region holds the request, and the cursor moves to it
        if (payload)
        {
            d_internal_arena_move_up(_arena,
                                     before,
                                     region);

            return payload;
        }

        before = region;
    }

    return NULL;
}

/**
 * @brief The capacity a new region needs to hold a request whatever its
 *        address: the payload, both guards, and the worst alignment padding.
 *
 * @param[in]  _bytes   the payload size.
 * @param[in]  _align   the normalized alignment.
 * @param[out] _needed  the capacity; not `NULL`.
 * @return `D_MEM_OK`, or `D_MEM_ERR_OVERFLOW` when it cannot be counted.
 */
static
enum dj_mem_status
d_internal_arena_needed(
    dj_mem_size  _bytes,
    dj_mem_size  _align,
    dj_mem_size* _needed
)
{
    const dj_mem_size lead = d_mem_redzone_lead(_align);
    const dj_mem_size rest = (dj_mem_size)(D_MEM_REDZONE_BYTES + _align);

    // the payload with its leading guard, then the trailing guard and padding
    if ( (d_mem_add_would_overflow(_bytes,
                                   lead)) ||
         (d_mem_add_would_overflow((dj_mem_size)(_bytes + lead),
                                   rest)) )
    {
        return D_MEM_ERR_OVERFLOW;
    }

    *_needed = (dj_mem_size)(_bytes + lead + rest);

    return D_MEM_OK;
}

/**
 * @brief Serves a request the cursor's region cannot hold: from a region
 *        kept ahead of the cursor, or from a new one.
 *
 * @param[in,out] _arena    the arena; not `NULL`.
 * @param[in]     _bytes    the payload size.
 * @param[in]     _align    the normalized alignment.
 * @param[out]    _payload  the payload, or `NULL` on failure; not `NULL`.
 * @return `D_MEM_OK`; `D_MEM_ERR_OVERFLOW` when a new region's size cannot be
 *         counted; or `D_MEM_ERR_EXHAUSTED` when no kept region can hold the
 *         request and the arena may not, or could not, grow.
 *
 * The slow path. The source is asked only when no kept region can hold the
 * request, so a workload that repeats asks it for nothing after its first
 * pass. A new region is sized to the request at its worst padding, so the
 * bump into it cannot fail; there is no third attempt.
 */
static
enum dj_mem_status
d_internal_arena_serve(
    struct dj_arena* _arena,
    dj_mem_size      _bytes,
    dj_mem_size      _align,
    void**           _payload
)
{
    *_payload = d_internal_arena_take_ahead(_arena,
                                            _bytes,
                                            _align);

    // a kept region held it, and the source is not asked
    if (*_payload)
    {
        return D_MEM_OK;
    }

    dj_mem_size              needed = 0;
    const enum dj_mem_status sized  = d_internal_arena_needed(_bytes,
                                                              _align,
                                                              &needed);

    // a request too large to count with its guards and padding
    if (sized != D_MEM_OK)
    {
        return sized;
    }

    const enum dj_mem_status grown = d_internal_arena_grow(_arena,
                                                           needed);

    // no region can be added
    if (grown != D_MEM_OK)
    {
        return grown;
    }

    *_payload = d_internal_arena_bump(_arena,
                                      d_internal_arena_current(_arena),
                                      _bytes,
                                      _align);

    return (*_payload)
        ? D_MEM_OK
        : D_MEM_ERR_EXHAUSTED;
}


//==============================================================================
// 4.  LIFECYCLE
//==============================================================================

/*
d_arena_config_default
  Exists to be read rather than to be needed: every field but the growth
policy is the zero d_arena_init already reads as its default, and the policy
is spelled out because its zero is FIXED.
*/
struct dj_arena_config
d_arena_config_default(void)
{
    const struct dj_arena_config config =
    {
        d_mem_source_none(),                           // source
        0,                                             // initial_bytes
        0,                                             // max_bytes
        0,                                             // align
        (enum dj_arena_growth)D_INTERNAL_ARENA_GROWTH  // growth
    };

    return config;
}

/*
d_arena_init
  Obtains no memory: the first region is taken by the first allocation, so a
prepared arena that is never used costs its struct and nothing else, which
makes it reasonable to give one to every object that might need one. The
region alignment is raised to D_MEM_LINK_ALIGN where it is lower, since a
region's header sits at the front of a block requested at that alignment.
  Every field is written before the configuration is judged, the arena fixed
and with no source, and only an admissible configuration then gives it its
source and frees it to grow. So a refused configuration leaves an arena
that allocates nothing and is safe to release, which is what a C++ face,
whose constructor cannot return the status, relies on.
*/
enum dj_mem_status
d_arena_init(
    struct dj_arena*              _arena,
    const struct dj_arena_config* _config
)
{
    D_MEM_REQUIRE(_arena != NULL,
                  D_MEM_ERR_NULL);

    const struct dj_arena_config config = (_config)
        ? *_config
        : d_arena_config_default();
    const dj_mem_size            align  =
        d_mem_align_accept((config.align != 0)
                               ? config.align
                               : D_INTERNAL_ARENA_REGION_ALIGN);

    _arena->source     = d_mem_source_none();
    _arena->head       = NULL;
    _arena->capacity   = 0;
    _arena->max_bytes  = config.max_bytes;
    _arena->flags      = D_ARENA_FLAG_FIXED;
    _arena->align      = (align < D_MEM_LINK_ALIGN)
        ? D_MEM_LINK_ALIGN
        : align;
    _arena->next_bytes = (config.initial_bytes != 0)
        ? config.initial_bytes
        : D_INTERNAL_ARENA_REGION_BYTES;

    d_internal_arena_clear_chain(_arena);
    d_internal_arena_forget_last(_arena);

#if (D_INTERNAL_ARENA_GROWTH_RUNTIME == 1)
    _arena->growth = config.growth;
#endif  // D_INTERNAL_ARENA_GROWTH_RUNTIME

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_clear(&_arena->stats);
#endif  // D_INTERNAL_MEM_STATS

    // an alignment that is no power of two, or out of range, is refused
    if (align == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    _arena->source = d_mem_source_resolve(&config.source);
    _arena->flags  = 0;

    return D_MEM_OK;
}

/*
d_arena_init_buffer
  The freestanding shape: a static array becomes a whole allocator, and
nothing in the program calls malloc. The buffer carries no alignment promise,
so the region header goes at its first suitably aligned address and the rest
is the payload. The arena is fixed and given no source before the buffer is
judged, so a buffer too small leaves an arena that allocates nothing rather
than one over the default source; one that fits is flagged foreign-headed
too, so release leaves the buffer to the caller.
*/
enum dj_mem_status
d_arena_init_buffer(
    struct dj_arena* _arena,
    void*            _buffer,
    dj_mem_size      _bytes
)
{
    D_MEM_REQUIRE(_arena != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_buffer != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_bytes != 0,
                  D_MEM_ERR_INVALID);

    const enum dj_mem_status status = d_arena_init(_arena,
                                                   NULL);

    // the defaults are always admissible, but a status is a status
    if (status != D_MEM_OK)
    {
        return status;
    }

    // the caller's memory, from which the arena takes no other region
    _arena->source = d_mem_source_none();
    _arena->flags  = D_ARENA_FLAG_FIXED;

    char* const       start      = (char*)_buffer;
    const dj_mem_size header_pad =
        d_mem_align_padding((dj_mem_size)(uintptr_t)start,
                            _arena->align);
    const dj_mem_size offset     =
        d_internal_arena_payload_offset(_arena->align);

    // the padding and the header together must be countable
    if (d_mem_add_would_overflow(header_pad,
                                 offset))
    {
        return D_MEM_ERR_INVALID;
    }

    // the buffer must hold the padding, the header and a payload
    if ((dj_mem_size)(header_pad + offset) >= _bytes)
    {
        return D_MEM_ERR_INVALID;
    }

    struct dj_arena_region* const region =
        (struct dj_arena_region*)(void*)(start + (size_t)header_pad);

    region->capacity = (dj_mem_size)(_bytes - header_pad - offset);
    region->used     = 0;

    _arena->flags    = (uint32_t)(D_ARENA_FLAG_FOREIGN_HEAD |
                                  D_ARENA_FLAG_FIXED);
    _arena->capacity = region->capacity;

    d_internal_arena_link(_arena,
                          region);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_reserve(&_arena->stats,
                           _bytes);
#endif  // D_INTERNAL_MEM_STATS

    return D_MEM_OK;
}

/*
d_arena_reset
  Empties every region and puts the cursor in the head. The regions stay in
the chain, which is already in cursor order, so the requests that follow
reach them through the slow path's first fit, and a workload that repeats
lands on the regions it used before, in the same order, asking the source
for nothing. No destructor runs: the arena deals in storage, which is why
this is fast.
*/
void
d_arena_reset(
    struct dj_arena* _arena
)
{
    // a NULL arena has nothing to reset
    if (!_arena)
    {
        return;
    }

    // every region is emptied, the bytes it gave poisoned
    for (struct dj_arena_region* region = _arena->head;
         region;
         region = d_internal_arena_next(region))
    {
        d_internal_arena_truncate(_arena,
                                  region,
                                  0);
    }

    d_internal_arena_set_cursor(_arena,
                                _arena->head);
    d_internal_arena_forget_last(_arena);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_reset(&_arena->stats);
#endif  // D_INTERNAL_MEM_STATS

    return;
}

/*
d_arena_trim
  Gives back every region after the head, then makes the chain again from
the head alone and resets. Each region's block size is computed again from
its capacity, the size it was obtained at.
*/
void
d_arena_trim(
    struct dj_arena* _arena
)
{
    // a NULL arena has nothing to trim
    if (!_arena)
    {
        return;
    }

    struct dj_arena_region* const head = _arena->head;

    // an arena with regions keeps its head and gives back the rest
    if (head)
    {
        struct dj_arena_region* region = d_internal_arena_next(head);

        // read each region's successor before the region goes back
        while (region)
        {
            struct dj_arena_region* const next = d_internal_arena_next(region);
            const dj_mem_size             block_bytes =
                d_internal_arena_block_bytes(region->capacity,
                                             _arena->align);

            _arena->capacity =
                (dj_mem_size)(_arena->capacity - region->capacity);

#if (D_INTERNAL_MEM_STATS == 1)
            d_mem_stats_on_unreserve(&_arena->stats,
                                     block_bytes);
#endif  // D_INTERNAL_MEM_STATS

            d_mem_source_release(&_arena->source,
                                 (void*)region,
                                 block_bytes,
                                 _arena->align);

            region = next;
        }

        d_internal_arena_clear_chain(_arena);
        d_internal_arena_link(_arena,
                              head);
    }

    d_arena_reset(_arena);

    return;
}

/*
d_arena_release
  Hands every region the arena obtained back to its source, reading each
region's successor before the region goes. A head in the caller's own buffer
(d_arena_init_buffer) is left alone: it was never the source's to take back.
The arena is left prepared and empty, its flags cleared.
*/
void
d_arena_release(
    struct dj_arena* _arena
)
{
    // a NULL arena has nothing to release
    if (!_arena)
    {
        return;
    }

    const bool              foreign_head =
        ((_arena->flags & D_ARENA_FLAG_FOREIGN_HEAD) != 0);
    struct dj_arena_region* region       = _arena->head;

    // every region goes back, but the caller's buffer
    while (region)
    {
        struct dj_arena_region* const next = d_internal_arena_next(region);

        // a region the arena obtained goes back to its source
        if ( (!foreign_head) ||
             (region != _arena->head) )
        {
            d_mem_source_release(&_arena->source,
                                 (void*)region,
                                 d_internal_arena_block_bytes(region->capacity,
                                                              _arena->align),
                                 _arena->align);
        }

        region = next;
    }

    _arena->head     = NULL;
    _arena->capacity = 0;
    _arena->flags    = 0;

    d_internal_arena_clear_chain(_arena);
    d_internal_arena_forget_last(_arena);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_clear(&_arena->stats);
#endif  // D_INTERNAL_MEM_STATS

    return;
}


//==============================================================================
// 5.  ALLOCATION
//==============================================================================

/*
d_arena_allocate
  d_arena_allocate_ex, with the status folded into a NULL result.
*/
void*
d_arena_allocate(
    struct dj_arena* _arena,
    dj_mem_size      _bytes,
    dj_mem_size      _align
)
{
    struct dj_mem_block block = d_mem_block_empty();

    // any failure, the zero size among them, is NULL
    if (d_arena_allocate_ex(_arena,
                            _bytes,
                            _align,
                            &block) != D_MEM_OK)
    {
        return NULL;
    }

    return block.ptr;
}

/*
d_arena_allocate_ex
  The fast path bumps the cursor's region and touches nothing else; only
when that fails does the slow path look at the regions kept ahead of the
cursor, then at the source. The payload is then prepared (poisoned or zeroed
where the build says so) and fenced by its guard bands.
*/
enum dj_mem_status
d_arena_allocate_ex(
    struct dj_arena*     _arena,
    dj_mem_size          _bytes,
    dj_mem_size          _align,
    struct dj_mem_block* _out
)
{
    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_arena != NULL,
                  D_MEM_ERR_NULL);

    *_out = d_mem_block_empty();

    // a zero size is malformed in this form
    if (_bytes == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    const dj_mem_size align = d_mem_align_accept(_align);

    // an alignment that is no power of two, or out of range, is refused
    if (align == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    void* payload = d_internal_arena_bump(_arena,
                                          d_internal_arena_current(_arena),
                                          _bytes,
                                          align);

    // the cursor's region is full: a kept region, or a new one
    if (!payload)
    {
        const enum dj_mem_status status = d_internal_arena_serve(_arena,
                                                                 _bytes,
                                                                 align,
                                                                 &payload);

        // no region can hold it
        if (status != D_MEM_OK)
        {
            return status;
        }
    }

    d_mem_prepare(payload,
                  _bytes);
    d_mem_redzone_write(payload,
                        _bytes);

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)
    _arena->last_ptr  = payload;
    _arena->last_size = _bytes;
#endif  // D_INTERNAL_ARENA_LAST_ALLOC

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_acquire(&_arena->stats,
                           _bytes);
#endif  // D_INTERNAL_MEM_STATS

    *_out = d_mem_block_make(payload,
                             _bytes);

    return D_MEM_OK;
}

/*
d_arena_allocate_array
  The product is checked before anything is allocated, which is the reason
this exists rather than leaving the multiplication to each caller.
*/
void*
d_arena_allocate_array(
    struct dj_arena* _arena,
    dj_mem_size      _count,
    dj_mem_size      _element_size,
    dj_mem_size      _align
)
{
    dj_mem_size total = 0;

    // a product that overflows allocates nothing
    if (d_mem_mul_checked(_count,
                          _element_size,
                          &total) != D_MEM_OK)
    {
        return NULL;
    }

    return d_arena_allocate(_arena,
                            total,
                            _align);
}

/*
d_arena_allocate_zeroed_array
  A checked array, at least one element long, zeroed: what a table built in
an arena wants, where NULL must mean only failure.
*/
void*
d_arena_allocate_zeroed_array(
    struct dj_arena* _arena,
    dj_mem_size      _count,
    dj_mem_size      _element_size,
    dj_mem_size      _align
)
{
    const dj_mem_size count = (_count > 0) ? _count : 1;
    dj_mem_size       total = 0;

    // a product that overflows allocates nothing
    if (d_mem_mul_checked(count,
                          _element_size,
                          &total) != D_MEM_OK)
    {
        return NULL;
    }

    void* const data = d_arena_allocate(_arena,
                                        total,
                                        _align);

    // the storage starts zeroed
    if (data)
    {
        memset(data,
               0,
               (size_t)total);
    }

    return data;
}

/*
d_arena_grow_array
  The array's bytes extended, where it lies when it can, then the elements
past those it holds zeroed: an extension in place keeps whatever the region
held there, and a copy brings the old capacity's bytes, so both are cleared
the same way. Without the last allocation's tracking, a growth is always a
new allocation and a copy of the kept elements.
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
)
{
    dj_mem_size kept_bytes = 0;
    dj_mem_size old_bytes  = 0;
    dj_mem_size new_bytes  = 0;

    // a shrink, a count past the room, or a size that overflows is refused
    if ( (!_arena)                                     ||
         (_wanted <= _capacity)                        ||
         (_count > _capacity)                          ||
         (d_mem_mul_checked(_count,
                            _element_size,
                            &kept_bytes) != D_MEM_OK)  ||
         (d_mem_mul_checked(_capacity,
                            _element_size,
                            &old_bytes) != D_MEM_OK)   ||
         (d_mem_mul_checked(_wanted,
                            _element_size,
                            &new_bytes) != D_MEM_OK) )
    {
        return NULL;
    }

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)
    void* const grown = (_data != NULL)
                        ? d_arena_extend(_arena,
                                         _data,
                                         old_bytes,
                                         new_bytes,
                                         _align)
                        : d_arena_allocate(_arena,
                                           new_bytes,
                                           _align);
#else
    void* const grown = d_arena_allocate(_arena,
                                         new_bytes,
                                         _align);

    // without the last allocation's tracking, the kept elements are copied
    if ( (grown)  &&
         (_data)  &&
         (kept_bytes > 0) )
    {
        memcpy(grown,
               _data,
               (size_t)kept_bytes);
    }
#endif  // D_INTERNAL_ARENA_LAST_ALLOC

    // what lies past the kept elements is cleared
    if (grown)
    {
        memset((unsigned char*)grown + kept_bytes,
               0,
               (size_t)(new_bytes - kept_bytes));
    }

    return grown;
}

/*
d_arena_duplicate
  An allocation and a copy; nothing to copy is no allocation.
*/
void*
d_arena_duplicate(
    struct dj_arena* _arena,
    const void*      _source,
    dj_mem_size      _bytes,
    dj_mem_size      _align
)
{
    // nothing to copy
    if ( (!_source) ||
         (_bytes == 0) )
    {
        return NULL;
    }

    void* const copy = d_arena_allocate(_arena,
                                        _bytes,
                                        _align);

    // the bytes go into the copy when there is one
    if (copy)
    {
        memcpy(copy,
               _source,
               (size_t)_bytes);
    }

    return copy;
}

/*
d_arena_duplicate_string
  The commonest thing an arena is asked to do: a parser, a command line and
a configuration reader all intern strings, and writing it at each call site
is where the terminator gets forgotten. The length is checked so that the
terminator's byte can be counted.
*/
char*
d_arena_duplicate_string(
    struct dj_arena* _arena,
    const char*      _text
)
{
    // nothing to copy
    if (!_text)
    {
        return NULL;
    }

    const size_t length = strlen(_text);

    // the terminator's byte must be countable
    if ((dj_mem_size)length > (dj_mem_size)(D_MEM_SIZE_MAX - 1))
    {
        return NULL;
    }

    const dj_mem_size bytes = (dj_mem_size)(length + 1);
    void* const       copy  = d_arena_allocate(_arena,
                                               bytes,
                                               1);

    // the string, terminator and all, goes into the copy when there is one
    if (copy)
    {
        memcpy(copy,
               _text,
               (size_t)bytes);
    }

    return (char*)copy;
}

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)

/**
 * @brief Grows the arena's most recent allocation where it lies, when its
 *        region has room.
 *
 * @param[in,out] _arena      the arena; not `NULL`.
 * @param[in]     _ptr        the allocation; not `NULL`.
 * @param[in]     _old_bytes  its size.
 * @param[in]     _new_bytes  the size wanted; more than `_old_bytes`.
 * @return `true` when it grew in place; `false`, with nothing changed,
 *         otherwise.
 *
 * The most recent allocation lies in the cursor's region, since only that
 * region is bumped, and grows in place while its trailing guard still ends
 * the region's used bytes: the guard moves out by the growth.
 */
static
bool
d_internal_arena_grow_in_place(
    struct dj_arena* _arena,
    void*            _ptr,
    dj_mem_size      _old_bytes,
    dj_mem_size      _new_bytes
)
{
    struct dj_arena_region* const region = d_internal_arena_current(_arena);

    // only the most recent allocation can grow in place
    if ( (!region)                   ||
         (_arena->last_ptr != _ptr)  ||
         (_arena->last_size != _old_bytes) )
    {
        return false;
    }

    const dj_mem_size offset =
        (dj_mem_size)((char*)_ptr - d_internal_arena_payload(region,
                                                              _arena->align));
    const dj_mem_size delta  = (dj_mem_size)(_new_bytes - _old_bytes);

    // it must still end the region's used bytes, and the region have room
    if ( ((dj_mem_size)(offset + _old_bytes + D_MEM_REDZONE_BYTES) !=
              region->used)                 ||
         (d_mem_add_would_overflow(region->used,
                                   delta))  ||
         ((dj_mem_size)(region->used + delta) > region->capacity) )
    {
        return false;
    }

    region->used = (dj_mem_size)(region->used + delta);

    d_mem_prepare((void*)((char*)_ptr + (size_t)_old_bytes),
                  delta);
    d_mem_redzone_write(_ptr,
                        _new_bytes);

    _arena->last_size = _new_bytes;

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_acquire(&_arena->stats,
                           delta);
#endif  // D_INTERNAL_MEM_STATS

    return true;
}

/*
d_arena_extend
  The in-place case is a comparison and an add, which is what makes a
growable buffer cheap on an arena: a loop that appends and extends touches no
other allocation in between. Otherwise the allocation is copied forward into
an ordinary one, which the slow path may serve from a kept region.
*/
void*
d_arena_extend(
    struct dj_arena* _arena,
    void*            _ptr,
    dj_mem_size      _old_bytes,
    dj_mem_size      _new_bytes,
    dj_mem_size      _align
)
{
    // a NULL argument, or a shrink, is refused
    if ( (!_arena)  ||
         (!_ptr)    ||
         (_new_bytes < _old_bytes) )
    {
        return NULL;
    }

    // there is nothing to grow
    if (_new_bytes == _old_bytes)
    {
        return _ptr;
    }

    // the most recent allocation grows where it lies, when it can
    if (d_internal_arena_grow_in_place(_arena,
                                       _ptr,
                                       _old_bytes,
                                       _new_bytes))
    {
        return _ptr;
    }

    void* const moved = d_arena_allocate(_arena,
                                         _new_bytes,
                                         _align);

    // the old bytes go into the new allocation when there is one
    if (moved)
    {
        memcpy(moved,
               _ptr,
               (size_t)_old_bytes);
    }

    return moved;
}

/*
d_arena_pop_last
  The cursor goes back past the payload and one guard band. An allocation's
leading guard is one band rounded up to its own alignment, which this call is
not told, so going back one band never reaches the bytes before the
allocation: at worst it leaves the rest of a wider lead, and the padding
before it, unused. Going back by the lead of the region alignment instead
could reach into the allocation before it, wherever that lead was the wider.
*/
bool
d_arena_pop_last(
    struct dj_arena* _arena,
    void*            _ptr,
    dj_mem_size      _bytes
)
{
    // a NULL argument pops nothing
    if ( (!_arena) ||
         (!_ptr) )
    {
        return false;
    }

    struct dj_arena_region* const region = d_internal_arena_current(_arena);

    // only the most recent allocation comes back
    if ( (!region)                   ||
         (_arena->last_ptr != _ptr)  ||
         (_arena->last_size != _bytes) )
    {
        return false;
    }

    const dj_mem_size offset =
        (dj_mem_size)((char*)_ptr - d_internal_arena_payload(region,
                                                              _arena->align));

    // it must still end the region's used bytes
    if ((dj_mem_size)(offset + _bytes + D_MEM_REDZONE_BYTES) != region->used)
    {
        return false;
    }

    d_mem_poison_free(_ptr,
                      _bytes);

    region->used = (offset >= D_MEM_REDZONE_BYTES)
        ? (dj_mem_size)(offset - D_MEM_REDZONE_BYTES)
        : (dj_mem_size)0;

    d_internal_arena_forget_last(_arena);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_release(&_arena->stats,
                           _bytes);
#endif  // D_INTERNAL_MEM_STATS

    return true;
}

#endif  // D_INTERNAL_ARENA_LAST_ALLOC


//==============================================================================
// 6.  MARK AND REWIND
//==============================================================================

#if (D_INTERNAL_ARENA_MARKS == 1)

/*
d_arena_mark_get
  The cursor's region and its used bytes; an arena with no region gives the
empty mark.
*/
struct dj_arena_mark
d_arena_mark_get(
    const struct dj_arena* _arena
)
{
    struct dj_arena_region* const region = (_arena)
        ? d_internal_arena_current(_arena)
        : NULL;
    const struct dj_arena_mark    mark   =
    {
        region,                                       // region
        (region) ? region->used : (dj_mem_size)0      // used
    };

    return mark;
}

/**
 * @brief Whether a region is one of the arena's.
 *
 * @param[in] _arena   the arena; not `NULL`.
 * @param[in] _region  the region; may be `NULL`.
 * @return `true` when `_region` is in the arena's chain; `false` otherwise.
 *
 * A walk of the chain, which is why only a build that validates marks asks.
 */
static
bool
d_internal_arena_holds(
    const struct dj_arena*        _arena,
    const struct dj_arena_region* _region
)
{
    // every region of the chain, from the head
    for (const struct dj_arena_region* region = _arena->head;
         region;
         region = d_internal_arena_next(region))
    {
        // the region is the arena's
        if (region == _region)
        {
            return true;
        }
    }

    return false;
}

/*
d_arena_rewind
  The mark's region goes back to the mark's offset, and the cursor to that
region. What was allocated since the mark lies in the regions after the
mark's, as far as the cursor's: the cursor moves only to a region just after
it. Those are emptied and kept, ahead of the cursor, where the slow path's
first fit finds them, so a burst after the rewind asks the source for nothing
a burst before it obtained. The regions past the cursor are empty already,
so the walk stops at the cursor's.
  A validated build walks the chain first, to refuse a mark from another
arena, a mistake that otherwise corrupts both arenas without a sign.
*/
enum dj_mem_status
d_arena_rewind(
    struct dj_arena*     _arena,
    struct dj_arena_mark _mark
)
{
    D_MEM_REQUIRE(_arena != NULL,
                  D_MEM_ERR_NULL);

    // the empty mark names the arena before it held a region
    if (!_mark.region)
    {
        d_arena_reset(_arena);

        return D_MEM_OK;
    }

    // where marks are validated, one from elsewhere changes nothing
    if ( (D_INTERNAL_ARENA_VALIDATE_MARKS == 1)            &&
         ( (!d_internal_arena_holds(_arena,
                                    _mark.region))         ||
           (_mark.used > _mark.region->capacity) ) )
    {
        return D_MEM_ERR_FOREIGN;
    }

    struct dj_arena_region* const cursor = d_internal_arena_current(_arena);

    d_internal_arena_truncate(_arena,
                              _mark.region,
                              _mark.used);

    // the regions after the mark's, to the cursor's, are emptied
    if (_mark.region != cursor)
    {
        for (struct dj_arena_region* region =
                 d_internal_arena_next(_mark.region);
             region;
             region = d_internal_arena_next(region))
        {
            d_internal_arena_truncate(_arena,
                                      region,
                                      0);

            // past the cursor's region, every region is empty already
            if (region == cursor)
            {
                break;
            }
        }
    }

    d_internal_arena_set_cursor(_arena,
                                _mark.region);
    d_internal_arena_forget_last(_arena);

    return D_MEM_OK;
}

#endif  // D_INTERNAL_ARENA_MARKS


//==============================================================================
// 7.  QUERIES
//==============================================================================

/*
d_arena_is_valid
  A prepared arena has a usable source or, over a caller's buffer, a region;
a released buffer arena has neither.
*/
bool
d_arena_is_valid(
    const struct dj_arena* _arena
)
{
    // a NULL arena is not one
    if (!_arena)
    {
        return false;
    }

    return ( (d_mem_source_is_valid(&_arena->source)) ||
             (_arena->head != NULL) );
}

/*
d_arena_used
  The used bytes of every region, summed; the regions ahead of the cursor add
nothing, being empty.
*/
dj_mem_size
d_arena_used(
    const struct dj_arena* _arena
)
{
    // a NULL arena holds nothing
    if (!_arena)
    {
        return 0;
    }

    dj_mem_size total = 0;

    // every region of the chain, from the head
    for (const struct dj_arena_region* region = _arena->head;
         region;
         region = d_internal_arena_next(region))
    {
        total = (dj_mem_size)(total + region->used);
    }

    return total;
}

/*
d_arena_capacity
  Kept as a running total by growth and trim, so this reads a field.
*/
dj_mem_size
d_arena_capacity(
    const struct dj_arena* _arena
)
{
    // a NULL arena holds nothing
    if (!_arena)
    {
        return 0;
    }

    return _arena->capacity;
}

/*
d_arena_remaining
  The slow path serves a request from the cursor's region or, failing that,
from any region kept ahead of the cursor, so the largest request served
without growing is the larger of the two. Each region ahead is empty, so its
capacity is what it holds; neither figure deducts padding or guard bands,
which is what keeps the answer an upper bound.
*/
dj_mem_size
d_arena_remaining(
    const struct dj_arena* _arena
)
{
    // a NULL arena holds nothing
    if (!_arena)
    {
        return 0;
    }

    const struct dj_arena_region* const region =
        d_internal_arena_current(_arena);

    // an arena with no region serves nothing without growing
    if (!region)
    {
        return 0;
    }

    const dj_mem_size here  = (dj_mem_size)(region->capacity - region->used);
    const dj_mem_size ahead = d_internal_arena_largest_ahead(_arena);

    return (ahead > here)
        ? ahead
        : here;
}

/*
d_arena_region_count
  A field of a chained arena; without chaining, the head or nothing.
*/
dj_mem_size
d_arena_region_count(
    const struct dj_arena* _arena
)
{
    // a NULL arena holds nothing
    if (!_arena)
    {
        return 0;
    }

#if (D_INTERNAL_ARENA_CHAIN == 1)
    return _arena->region_count;
#else
    return (_arena->head)
        ? (dj_mem_size)1
        : (dj_mem_size)0;
#endif  // D_INTERNAL_ARENA_CHAIN
}

/*
d_arena_stats
  A copy of the accounting where it is kept. Where it is not, the copy is
zeroed rather than left undefined, so a caller may print it either way.
*/
enum dj_mem_status
d_arena_stats(
    const struct dj_arena* _arena,
    struct dj_mem_stats*   _out
)
{
    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_arena != NULL,
                  D_MEM_ERR_NULL);

#if (D_INTERNAL_MEM_STATS == 1)
    *_out = _arena->stats;

    return D_MEM_OK;
#else
    d_mem_stats_clear(_out);

    return D_MEM_ERR_UNSUPPORTED;
#endif  // D_INTERNAL_MEM_STATS
}

#if (D_INTERNAL_ARENA_OWNS == 1)

/*
d_arena_owns
  Exact, not heuristic: each region's payload is a block, and the pointer
counts when one of them contains it. A pointer into a header counts for
nothing, and a region kept ahead of the cursor counts, since it is the
arena's.
*/
bool
d_arena_owns(
    const struct dj_arena* _arena,
    const void*            _ptr
)
{
    // a NULL argument names nothing
    if ( (!_arena) ||
         (!_ptr) )
    {
        return false;
    }

    // every region of the chain, from the head
    for (struct dj_arena_region* region = _arena->head;
         region;
         region = d_internal_arena_next(region))
    {
        const struct dj_mem_block block =
            d_mem_block_make((void*)d_internal_arena_payload(region,
                                                             _arena->align),
                             region->capacity);

        // the pointer lies in this region's payload
        if (d_mem_block_contains(&block,
                                 _ptr))
        {
            return true;
        }
    }

    return false;
}

#endif  // D_INTERNAL_ARENA_OWNS


//==============================================================================
// 8.  COMPOSITION
//==============================================================================

#if (D_INTERNAL_ARENA_AS_SOURCE == 1)

/**
 * @brief The arena-as-source allocate slot.
 *
 * @param[in,out] _context  the struct dj_arena; `NULL` allocates nothing.
 * @param[in]     _bytes    the size.
 * @param[in]     _align    the alignment.
 * @return the bytes, or `NULL`.
 */
static
void*
d_internal_arena_source_allocate(
    void*       _context,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    // no arena, no bytes
    if (!_context)
    {
        return NULL;
    }

    return d_arena_allocate((struct dj_arena*)_context,
                            _bytes,
                            _align);
}

/**
 * @brief The arena-as-source release slot.
 *
 * @param[in,out] _context  the struct dj_arena; may be `NULL`.
 * @param[in]     _ptr      the block; may be `NULL`.
 * @param[in]     _bytes    the size it was allocated at.
 * @param[in]     _align    the alignment it was allocated at; unused.
 */
static
void
d_internal_arena_source_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
);

#if (D_INTERNAL_ARENA_LAST_ALLOC == 1)

/*
d_internal_arena_source_release
  An arena frees nothing one block at a time, except its most recent
allocation, which pop-last gives back exactly. That covers what an allocator
drawing from an arena does give back: a block it just took and found it
could not use. Any other block is left to the arena's next reset.
*/
static
void
d_internal_arena_source_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    D_MEM_UNUSED(_align);

    // the most recent allocation goes back; anything else waits for a reset
    if ( (_context) &&
         (_ptr) )
    {
        (void)d_arena_pop_last((struct dj_arena*)_context,
                               _ptr,
                               _bytes);
    }

    return;
}

#else

/*
d_internal_arena_source_release
  Without last-allocation tracking the arena gives nothing back one block at
a time: every block waits for the arena's next reset.
*/
static
void
d_internal_arena_source_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    D_MEM_UNUSED(_context);
    D_MEM_UNUSED(_ptr);
    D_MEM_UNUSED(_bytes);
    D_MEM_UNUSED(_align);

    return;
}

#endif  // D_INTERNAL_ARENA_LAST_ALLOC

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)

/**
 * @brief An upper bound on the largest request a new region could serve.
 *
 * @param[in] _arena  the arena; not `NULL`.
 * @return 0 when the arena may not grow or its budget is spent; otherwise
 *         the budget left, where there is a budget, or the source's own
 *         ceiling, whichever is smaller.
 *
 * A new region's payload is no larger than the budget left, and its block no
 * larger than the source serves, so neither is ever exceeded.
 */
static
dj_mem_size
d_internal_arena_growth_room(
    const struct dj_arena* _arena
)
{
    // a fixed arena, or an unchained one with its region, grows no more
    if (!d_internal_arena_can_grow(_arena))
    {
        return 0;
    }

    const dj_mem_size upstream = d_mem_source_max_size(&_arena->source);

    // without a budget, the source's ceiling is the bound
    if (_arena->max_bytes == 0)
    {
        return upstream;
    }

    // a spent budget covers nothing
    if (_arena->capacity >= _arena->max_bytes)
    {
        return 0;
    }

    const dj_mem_size budget =
        (dj_mem_size)(_arena->max_bytes - _arena->capacity);

    return (budget < upstream)
        ? budget
        : upstream;
}

/**
 * @brief The arena-as-source max_size slot.
 *
 * @param[in] _context  the struct dj_arena; `NULL` serves nothing.
 * @return an upper bound on the next request the arena can serve.
 *
 * A request is served without growing up to d_arena_remaining, and by
 * growing up to what a new region could hold, so the larger of the two is
 * an upper bound in every state: a fixed arena, one at its budget, one with
 * budget left, and one with kept regions larger than that budget. An upper
 * bound is what a growth policy wants, deciding how large a step to try.
 */
static
dj_mem_size
d_internal_arena_source_max_size(
    const void* _context
)
{
    // no arena, nothing served
    if (!_context)
    {
        return 0;
    }

    const struct dj_arena* const arena = (const struct dj_arena*)_context;
    const dj_mem_size            kept  = d_arena_remaining(arena);
    const dj_mem_size            grown = d_internal_arena_growth_room(arena);

    return (grown > kept)
        ? grown
        : kept;
}

#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE

// dj_internal_arena_source_vtable
//   constant: the operation table that presents an arena as a byte source.
static const struct dj_mem_source_vtable dj_internal_arena_source_vtable =
{
    d_internal_arena_source_allocate,
    d_internal_arena_source_release
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    , NULL
#endif  // D_INTERNAL_MEM_SOURCE_REALLOC
#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    , d_internal_arena_source_max_size
#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE
#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    , "arena"
#endif  // D_INTERNAL_MEM_SOURCE_NAMED
};

/*
d_arena_as_source
  The composition point of the subframework: one upstream request, an arena
over it, and every other allocator carved from that, none of them aware of
the arrangement, all of them freed by one d_arena_release. The arena must
outlive them, which nothing here can check.
*/
struct dj_mem_source
d_arena_as_source(
    struct dj_arena* _arena
)
{
    const struct dj_mem_source source =
    {
        (_arena) ? &dj_internal_arena_source_vtable : NULL,  // vtable
        (void*)_arena                                        // context
    };

    return source;
}


#endif  // D_INTERNAL_ARENA_AS_SOURCE
