/*******************************************************************************
* djinterp [memory]                                                       pool.c
*
* The fixed-slot pool of pool.h: the slot geometry, the block table that makes
* resolving a handle O(1), the free list linked by index, the three release
* policies and the generational handles.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/pool.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../inc/djinterp/c/memory/pool.h"  // corresponding header
// std
#include <stddef.h>  // NULL, size_t
#include <string.h>  // memcpy, strlen
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_*
#include "../../../../inc/djinterp/config/c/memory/cfg_pool.h"  // D_INTERNAL_POOL_*
#include "../../../../inc/djinterp/c/memory/mem_common.h"  // dj_mem_block,
                                                           // dj_mem_size
#include "../../../../inc/djinterp/c/memory/mem_source.h"  // d_mem_source_allocate
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uintptr_t

// the abstract machine's, only when a build opts in (pool.h, section 9)
#if (D_INTERNAL_POOL_MACHINE == 1)
    // djinterp
    #include "../../../../inc/djinterp/c/option/option_env.h"  // frames
#endif  // D_INTERNAL_POOL_MACHINE


//==============================================================================
// 1.  INTERNAL GEOMETRY
//==============================================================================

// D_INTERNAL_POOL_LINK_SIZE
//   macro (internal): the size of the link a free slot holds. An index link is
// D_CFG_POOL_INDEX_BITS wide; a pointer link is a pointer. It is the pool's
// minimum slot size, which is why the choice is a knob.
#if (D_INTERNAL_POOL_INDEXED_LINKS == 1)
#   define D_INTERNAL_POOL_LINK_SIZE   ((dj_mem_size)sizeof(dj_pool_index))
#else
#   define D_INTERNAL_POOL_LINK_SIZE   D_MEM_LINK_SIZE
#endif

// D_INTERNAL_POOL_LINK_ALIGN
//   macro (internal): the alignment of that link.
#if (D_INTERNAL_POOL_INDEXED_LINKS == 1)
#   define D_INTERNAL_POOL_LINK_ALIGN  ((dj_mem_size)sizeof(dj_pool_index))
#else
#   define D_INTERNAL_POOL_LINK_ALIGN  D_MEM_LINK_ALIGN
#endif

// D_INTERNAL_POOL_GEN_ALIGN
//   macro (internal): the alignment the generation counter needs.
#define D_INTERNAL_POOL_GEN_ALIGN                                             \
    ((dj_mem_size)sizeof(dj_pool_generation))

// D_INTERNAL_POOL_LEAD
//   macro (internal): the bytes between a slot's first byte and the byte the
// CALLER sees - the leading guard band, or zero when redzones are off.
//   Everything internal to this file addresses slots by their BASE, and every
// pointer crossing the API boundary is a PAYLOAD pointer, base + lead. Keeping
// that distinction explicit is not pedantry: conflating the two wrote the
// leading guard band on top of the preceding block's header, which is a
// corruption that appears as a crash in an unrelated allocation later.
#define D_INTERNAL_POOL_LEAD(_pool)     d_mem_redzone_lead((_pool)->align)

// D_INTERNAL_POOL_PAYLOAD_OF
//   macro (internal): the caller-visible pointer for a slot base.
#define D_INTERNAL_POOL_PAYLOAD_OF(_pool, _base)                              \
    ((void*)((char*)(_base) + (size_t)D_INTERNAL_POOL_LEAD(_pool)))

// D_INTERNAL_POOL_BASE_OF
//   macro (internal): the slot base for a caller-visible pointer.
#define D_INTERNAL_POOL_BASE_OF(_pool, _payload)                              \
    ((void*)((char*)(_payload) - (size_t)D_INTERNAL_POOL_LEAD(_pool)))

/*
d_pool_align_for
  Exposed rather than internal because a caller sizing a buffer for a pool - or
a C++ wrapper asserting that it adds nothing - needs the answer before any pool
exists.
*/
dj_mem_size
d_pool_align_for(
    dj_mem_size         _slot_align,
    enum dj_pool_policy _policy
)
{

    // a monotonic pool never stores a link, so its slots answer only to the
    // caller's alignment - which is how it reaches the smallest slot of the
    // three policies
    dj_mem_size link_align = (_policy == D_POOL_POLICY_MONOTONIC)
                    ? (dj_mem_size)0
                    : D_INTERNAL_POOL_LINK_ALIGN;

    return d_mem_slot_align(_slot_align,
                            link_align);
}

/*
d_pool_stride_for
  The stride is the slot size the pool ACTUALLY uses, and it is what a caller
must multiply by to size a backing buffer. Like d_pool_align_for, it is exposed
because the answer is needed before a pool exists.
*/
dj_mem_size
d_pool_stride_for(
    dj_mem_size         _slot_size,
    dj_mem_size         _slot_align,
    enum dj_pool_policy _policy
)
{
    dj_mem_size gen_offset = 0;

    dj_mem_size align = d_pool_align_for(_slot_align,
                                         _policy);

    if (align == 0)
    {
        return 0;
    }

    dj_mem_size link_size = (_policy == D_POOL_POLICY_MONOTONIC)
                    ? (dj_mem_size)0
                    : D_INTERNAL_POOL_LINK_SIZE;

    dj_mem_size stride = d_mem_slot_size(_slot_size,
                                         align,
                                         link_size);

    if (stride == 0)
    {
        return 0;
    }

#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    // a generational slot carries its counter AFTER the payload rather than
    // before it. Before it, the counter would have to be padded out to the
    // slot alignment to keep the payload aligned - sixteen wasted bytes on a
    // 16-aligned slot for a two-byte counter. After it, the counter lands in
    // padding the stride was going to contain anyway whenever the payload is
    // not already a multiple of the alignment.
    if (_policy == D_POOL_POLICY_GENERATIONAL)
    {
        gen_offset = d_mem_align_up(stride,
                                    D_INTERNAL_POOL_GEN_ALIGN);

        if (d_mem_add_would_overflow(gen_offset,
                                     (dj_mem_size)sizeof(dj_pool_generation)))
        {
            return 0;
        }

        stride = (dj_mem_size)(gen_offset + sizeof(dj_pool_generation));

        if (d_mem_align_would_overflow(stride,
                                       align))
        {
            return 0;
        }

        stride = d_mem_align_up(stride,
                                align);
    }
#else
    D_MEM_UNUSED(gen_offset);
#endif

    return stride;
}

#if (D_INTERNAL_POOL_GENERATIONAL == 1)

/**
 * @brief Computes where inside a slot the generation counter sits.
 *
 * @param[in] _payload_stride  the stride the slot would have WITHOUT a
 *                             generation, as returned by d_mem_slot_size.
 * @return the offset of the counter from the start of the slot.
 */
static
dj_mem_size
d_internal_pool_generation_offset(
    dj_mem_size _payload_stride
)
{
    return d_mem_align_up(_payload_stride,
                          D_INTERNAL_POOL_GEN_ALIGN);
}

/**
 * @brief Locates the generation counter belonging to a slot.
 *
 * @param[in]     _pool  the pool; must not be `NULL` and must be generational.
 * @param[in,out] _slot  the slot's first byte; must not be `NULL`.
 * @return a pointer to the slot's counter.
 */
static
dj_pool_generation*
d_internal_pool_generation_at(
    const struct dj_pool* _pool,
    void*                 _slot
)
{
    return (dj_pool_generation*)(void*)
           ((char*)_slot + (size_t)_pool->generation_offset);
}

#endif  // D_INTERNAL_POOL_GENERATIONAL

/**
 * @brief Computes the total size of the upstream block backing one block of
 *        slots.
 *
 * @param[in] _slots   the slots the block will hold.
 * @param[in] _stride  the byte stride between slots.
 * @param[in] _align   the slot alignment.
 * @return the block size in bytes, or 0 if the computation would overflow.
 */
static
dj_mem_size
d_internal_pool_block_bytes(
    dj_pool_index _slots,
    dj_mem_size   _stride,
    dj_mem_size   _align
)
{
    dj_mem_size block_size = (dj_mem_size)sizeof(struct dj_pool_block);
    dj_mem_size header     = d_mem_align_up(block_size,
                                            _align);

    if (d_mem_mul_would_overflow((dj_mem_size)_slots,
                                 _stride))
    {
        return 0;
    }

    dj_mem_size body = (dj_mem_size)((dj_mem_size)_slots * _stride);

    if (d_mem_add_would_overflow(header,
                                 body))
    {
        return 0;
    }

    return (dj_mem_size)(header + body);
}

/**
 * @brief Computes the address of a block's first slot.
 *
 * @param[in,out] _block  the block header; must not be `NULL`.
 * @param[in]     _align  the slot alignment.
 * @return a pointer to the first slot.
 */
static
char*
d_internal_pool_block_slots(
    struct dj_pool_block* _block,
    dj_mem_size           _align
)
{
    return ( (char*)_block +
             (size_t)d_mem_align_up((dj_mem_size)sizeof(struct dj_pool_block),
                                    _align) );
}


//==============================================================================
// 2.  BLOCK TABLE
//==============================================================================

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)

/**
 * @brief Makes room in the block table for one more entry, doubling when full.
 *
 * @param[in,out] _pool  the pool; must not be `NULL`.
 * @return `D_MEM_OK` on success, or `D_MEM_ERR_EXHAUSTED` when the source
 *         refused.
 *
 * The table is what turns "which block holds slot n" into a division and an
 * array index. Without it the answer costs a walk of the block chain, which is
 * fine for a diagnostic and useless for handle resolution - which is why the
 * generational policy forces this on.
 */
static
enum dj_mem_status
d_internal_pool_table_grow(
    struct dj_pool* _pool
)
{

    if (_pool->block_count < _pool->block_capacity)
    {
        return D_MEM_OK;
    }

    dj_mem_size wanted = (_pool->block_capacity == 0)
                    ? (dj_mem_size)8
                    : (dj_mem_size)(_pool->block_capacity * 2);

    if (d_mem_mul_would_overflow(wanted,
                                 (dj_mem_size)sizeof(struct dj_pool_block*)))
    {
        return D_MEM_ERR_OVERFLOW;
    }

    dj_mem_size old_bytes = (dj_mem_size)(_pool->block_capacity *
                                         sizeof(struct dj_pool_block*));
    dj_mem_size new_bytes = (dj_mem_size)(wanted *
                                         sizeof(struct dj_pool_block*));
    dj_mem_size entry     = (dj_mem_size)sizeof(struct dj_pool_block*);
    void*       moved     = d_mem_source_reallocate(&_pool->source,
                                                    (void*)_pool->blocks,
                                                    old_bytes,
                                                    new_bytes,
                                                    entry);
    struct dj_pool_block** table = (struct dj_pool_block**)moved;

    if (!table)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    _pool->blocks         = table;
    _pool->block_capacity = wanted;

    return D_MEM_OK;
}

#endif  // D_INTERNAL_POOL_BLOCK_TABLE

/**
 * @brief Finds the block holding a given slot index.
 *
 * @param[in] _pool   the pool; must not be `NULL`.
 * @param[in] _index  the slot index.
 * @return the block holding that slot, or `NULL` when the index names no slot.
 *
 * With the block table this is a division and an array index. Without it, it is
 * a walk of the chain - correct either way, which is what lets the table be
 * optional for pools that never resolve a handle.
 */
static
struct dj_pool_block*
d_internal_pool_block_for(
    const struct dj_pool* _pool,
    dj_pool_index         _index
)
{
    if (_index >= _pool->capacity)
    {
        return NULL;
    }

    dj_mem_size number = (dj_mem_size)((dj_mem_size)_index /
                                      (dj_mem_size)_pool->slots_per_block);

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    if ( (_pool->blocks) &&
         (number < _pool->block_count) )
    {
        return _pool->blocks[number];
    }

    return NULL;
#else
    struct dj_pool_block* block = _pool->head;

    while ( (block) &&
            (number > 0) )
    {
        block = block->next;
        --number;
    }

    return block;
#endif
}

/**
 * @brief Computes the address of a slot from its index.
 *
 * @param[in] _pool   the pool; must not be `NULL`.
 * @param[in] _index  the slot index.
 * @return a pointer to the slot's first byte, or `NULL` when the index names no
 *         slot.
 */
static
void*
d_internal_pool_slot_at(
    const struct dj_pool* _pool,
    dj_pool_index         _index
)
{

    struct dj_pool_block* block = d_internal_pool_block_for(_pool,
                                                            _index);

    if (!block)
    {
        return NULL;
    }

    dj_mem_size offset = (dj_mem_size)((dj_mem_size)_index -
                                      (dj_mem_size)block->first_index);

    return (void*)(d_internal_pool_block_slots(block,
                                               _pool->align) +
                   (size_t)(offset * _pool->stride));
}


//==============================================================================
// 3.  FREE LIST
//==============================================================================

#if (D_INTERNAL_POOL_FREE_LIST == 1)

/**
 * @brief Reads the free-list link stored inside a free slot.
 *
 * @param[in]     _pool  the pool; must not be `NULL`.
 * @param[in,out] _slot  a free slot; must not be `NULL`.
 * @return the index of the next free slot, or D_POOL_INDEX_NONE at the end.
 *
 * The link lives in the slot's own payload storage, which is why a pool's
 * minimum slot size is the link's size: a free slot has no other use for those
 * bytes, so the list costs nothing that was not already there.
 */
static
dj_pool_index
d_internal_pool_link_read(
    const struct dj_pool* _pool,
    void*                 _slot
)
{
#if (D_INTERNAL_POOL_INDEXED_LINKS == 1)
    dj_pool_index next = D_POOL_INDEX_NONE;

    D_MEM_UNUSED(_pool);

    // read through memcpy rather than a cast: the slot is raw storage whose
    // effective type changes with every acquire, and a cast-and-dereference
    // would be an aliasing violation the optimiser is entitled to act on
    memcpy(&next,
           _slot,
           sizeof(dj_pool_index));

    return next;
#else
    void* next = NULL;

    memcpy(&next,
           _slot,
           sizeof(void*));

    if (!next)
    {
        return D_POOL_INDEX_NONE;
    }

    //   A stored pointer link is a slot BASE, because that is where the link
    // itself lives; d_pool_index_of speaks the PUBLIC convention and takes a
    // payload pointer. Converting here is what keeps the two conventions from
    // meeting: without it, a build with redzones AND pointer links reads every
    // link back as "no such slot" and silently truncates the free list to one
    // entry - which shows up only as a pool that grows when it should have
    // recycled.
    return d_pool_index_of(_pool,
                           D_INTERNAL_POOL_PAYLOAD_OF(_pool,
                                                      next));
#endif
}

/**
 * @brief Writes the free-list link into a free slot.
 *
 * @param[in,out] _pool  the pool; must not be `NULL`.
 * @param[in,out] _slot  the slot to link; must not be `NULL`.
 * @param[in]     _next  the index of the next free slot, or D_POOL_INDEX_NONE.
 */
static
void
d_internal_pool_link_write(
    struct dj_pool* _pool,
    void*           _slot,
    dj_pool_index   _next
)
{
#if (D_INTERNAL_POOL_INDEXED_LINKS == 1)
    D_MEM_UNUSED(_pool);

    memcpy(_slot,
           &_next,
           sizeof(dj_pool_index));
#else

    void* next = (_next == D_POOL_INDEX_NONE)
              ? NULL
              : d_internal_pool_slot_at(_pool,
                                        _next);

    memcpy(_slot,
           &next,
           sizeof(void*));
#endif

    return;
}

#if (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)

/**
 * @brief Reports whether a slot index may go on the free list: whether it is
 *        there already, and whether the list still ends.
 *
 * @param[in] _pool   the pool; must not be `NULL`.
 * @param[in] _index  the slot index to look for.
 * @return `D_MEM_OK` when the index is not on the free list;
 *         `D_MEM_ERR_RELEASED` when it is; `D_MEM_ERR_CORRUPT` when the list
 *         holds more links than the pool has slots, which only a list already
 *         looped can.
 *
 * O(free slots), which is why this is compiled only under the testing preset.
 * Its value is that a double free otherwise threads the list through itself,
 * after which two callers hold the same slot and the corruption surfaces
 * arbitrarily far from its cause.
 */
static
enum dj_mem_status
d_internal_pool_free_check(
    const struct dj_pool* _pool,
    dj_pool_index         _index
)
{
    void* slot = NULL;

    dj_pool_index cursor = _pool->free_head;
    dj_pool_index guard  = 0;

    while (cursor != D_POOL_INDEX_NONE)
    {
        if (cursor == _index)
        {
            return D_MEM_ERR_RELEASED;
        }

        slot = d_internal_pool_slot_at(_pool,
                                       cursor);

        if (!slot)
        {
            return D_MEM_OK;
        }

        cursor = d_internal_pool_link_read(_pool,
                                           slot);

        // a list already corrupted into a cycle must not hang the check that
        // exists to find corruption
        ++guard;

        if (guard > _pool->capacity)
        {
            return D_MEM_ERR_CORRUPT;
        }
    }

    return D_MEM_OK;
}

/**
 * @brief Checks the guard-band bytes a free-list link doesn't occupy: the whole
 *        rear band, and the leading band from the end of the link on.
 *
 * @note A first release writes its link at the slot's base, which may reach
 *       into the leading band; no release touches any other band byte, so
 *       damage there is damage.
 *
 * @param[in] _pool     the pool; must not be `NULL`.
 * @param[in] _payload  the slot's payload pointer, already proved to be the
 *                      pool's.
 * @return `true` when those bytes are intact, or there are no bands; `false`
 *         when one is not.
 */
static
bool
d_internal_pool_bands_past_link(
    const struct dj_pool* _pool,
    const void*           _payload
)
{
#   if (D_INTERNAL_MEM_REDZONE == 1)
    const unsigned char* const payload  = (const unsigned char*)_payload;
    const unsigned char* const link_end =
        (const unsigned char*)D_INTERNAL_POOL_BASE_OF(_pool,
                                                      _payload) +
        (size_t)D_INTERNAL_POOL_LINK_SIZE;
    const unsigned char*       cursor   = payload -
                                          (size_t)D_MEM_REDZONE_BYTES;
    dj_mem_size                index    = 0;

    // the leading band, from wherever the link ends
    if (cursor < link_end)
    {
        cursor = link_end;
    }

    for (; cursor < payload; ++cursor)
    {
        if (*cursor != (unsigned char)D_MEM_REDZONE_FILL)
        {
            return false;
        }
    }

    // the rear band, whole
    for (index = 0; index < D_MEM_REDZONE_BYTES; ++index)
    {
        if (payload[(size_t)_pool->payload + (size_t)index] !=
            (unsigned char)D_MEM_REDZONE_FILL)
        {
            return false;
        }
    }
#   else
    (void)_pool;
    (void)_payload;
#   endif

    return true;
}

#endif  // D_INTERNAL_POOL_DOUBLE_FREE_CHECK

#endif  // D_INTERNAL_POOL_FREE_LIST


//==============================================================================
// 4.  GROWTH
//==============================================================================

/**
 * @brief The slots the pool's next block holds: its block size, clamped to
 *        what is left under the ceiling.
 *
 * @param[in]  _pool   the pool; must not be `NULL`.
 * @param[out] _slots  receives the count; must not be `NULL`.
 * @return `D_MEM_OK`; `D_MEM_ERR_EXHAUSTED` when the ceiling leaves no room;
 *         or `D_MEM_ERR_OVERFLOW` when the block would run off the index
 *         space.
 *
 * The ceiling clamps the block rather than refusing it, so a pool capped at
 * 300 slots with 256-slot blocks gets a 256 and then a 44. The index space is
 * finite, and running off its end must be a reported failure rather than a
 * wrap into slot zero.
 */
static
enum dj_mem_status
d_internal_pool_next_slots(
    const struct dj_pool* _pool,
    dj_pool_index*        _slots
)
{
    dj_pool_index slots = _pool->slots_per_block;

    *_slots = 0;

    // a ceiling: none left, or fewer than a block
    if (_pool->max_slots != 0)
    {
        if (_pool->capacity >= _pool->max_slots)
        {
            return D_MEM_ERR_EXHAUSTED;
        }

        if ((dj_mem_size)slots >
            (dj_mem_size)(_pool->max_slots - _pool->capacity))
        {
            slots = (dj_pool_index)(_pool->max_slots - _pool->capacity);
        }
    }

    // past the last index
    if ((dj_mem_size)slots >
        (dj_mem_size)(D_POOL_INDEX_NONE - (dj_mem_size)_pool->capacity))
    {
        return D_MEM_ERR_OVERFLOW;
    }

    // nothing to add
    if (slots == 0)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    *_slots = slots;

    return D_MEM_OK;
}

/**
 * @brief Links a new block in at the chain's tail and counts its slots.
 *
 * @param[in,out] _pool    the pool; must not be `NULL`.
 * @param[in,out] _memory  the block's memory, from the pool's source.
 * @param[in]     _slots   the slots it holds.
 * @return the block.
 * @pre where the pool keeps a block table, the table has room for one more.
 *
 * Every slot of a generational pool starts at generation zero, and a handle
 * never carries zero (acquire advances first), so a handle can never match a
 * slot that has not been handed out.
 */
static
struct dj_pool_block*
d_internal_pool_link_block(
    struct dj_pool* _pool,
    void*           _memory,
    dj_pool_index   _slots
)
{
    struct dj_pool_block* const block = (struct dj_pool_block*)_memory;

    block->next        = NULL;
    block->first_index = _pool->capacity;
    block->slot_count  = _slots;

    // the first block heads the chain; any other follows the tail
    if (_pool->tail)
    {
        _pool->tail->next = block;
    }
    else
    {
        _pool->head = block;
    }

    _pool->tail = block;

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    _pool->blocks[_pool->block_count] = block;
#endif

    _pool->block_count = (dj_mem_size)(_pool->block_count + 1);
    _pool->capacity    = (dj_pool_index)(_pool->capacity + _slots);

#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    // a generational pool's slots start at generation zero
    if (_pool->policy == (uint8_t)D_POOL_POLICY_GENERATIONAL)
    {
        d_mem_zero((void*)d_internal_pool_block_slots(block,
                                                      _pool->align),
                   (dj_mem_size)((dj_mem_size)_slots * _pool->stride));
    }
#endif

    return block;
}

/**
 * @brief Obtains one more block of slots from the upstream source and links it
 *        in.
 *
 * @param[in,out] _pool  the pool; must not be `NULL`.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_OVERFLOW` when the geometry would
 *         not fit, or `D_MEM_ERR_EXHAUSTED` when the slot ceiling forbids
 *         growth or the source refused.
 */
static
enum dj_mem_status
d_internal_pool_grow(
    struct dj_pool* _pool
)
{
    dj_pool_index            slots = 0;
    const enum dj_mem_status sized = d_internal_pool_next_slots(_pool,
                                                                &slots);

    // no block can be added
    if (sized != D_MEM_OK)
    {
        return sized;
    }

    const dj_mem_size block_bytes = d_internal_pool_block_bytes(slots,
                                                                _pool->stride,
                                                                _pool->align);

    // a block too large to count
    if (block_bytes == 0)
    {
        return D_MEM_ERR_OVERFLOW;
    }

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    // make room in the table BEFORE taking the block, so a failed table
    // growth does not leave a block that nothing points at
    const enum dj_mem_status status = d_internal_pool_table_grow(_pool);

    // the table cannot grow
    if (status != D_MEM_OK)
    {
        return status;
    }
#endif

    void* const memory = d_mem_source_allocate(&_pool->source,
                                               block_bytes,
                                               _pool->align);

    // the source refused
    if (!memory)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    d_internal_pool_link_block(_pool,
                               memory,
                               slots);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_reserve(&_pool->stats,
                           block_bytes);
#endif

    return D_MEM_OK;
}


//==============================================================================
// 5.  LIFECYCLE
//==============================================================================

/*
d_pool_config_default
  Every field is written, the policy among them: the free list where the build
has one, so the default config names the policy a caller most often means.
*/
struct dj_pool_config
d_pool_config_default(
    dj_mem_size _slot_size,
    dj_mem_size _slot_align
)
{
    struct dj_pool_config config;  // filled field by field below

    config.slot_size       = _slot_size;
    config.slot_align      = _slot_align;
    config.source          = d_mem_source_none();
    config.slots_per_block = 0;
    config.initial_slots   = 0;
    config.max_slots       = 0;
#if (D_INTERNAL_POOL_FREE_LIST == 1)
    config.policy         = D_POOL_POLICY_FREE_LIST;
#else
    config.policy         = D_POOL_POLICY_MONOTONIC;
#endif
    config.double_release = D_POOL_DOUBLE_RELEASE_DEFAULT;

    return config;
}

/**
 * @brief Resolves a configuration's reading of a second release: its own, or
 *        the knob's for D_POOL_DOUBLE_RELEASE_DEFAULT.
 *
 * @param[in]  _asked  the configuration's double_release.
 * @param[out] _out    where the reading goes; must not be `NULL`.
 * @return `D_MEM_OK`, or `D_MEM_ERR_INVALID` for a value that is no reading, or
 *         a reading whose checks this build doesn't have: refused, not
 *         exchanged for another, as a policy is.
 */
static
enum dj_mem_status
d_internal_pool_reading(
    uint8_t  _asked,
    uint8_t* _out
)
{
    const int bands = (D_INTERNAL_MEM_REDZONE == 1);
    const int walk  = (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1);

    switch (_asked)
    {
        case D_POOL_DOUBLE_RELEASE_DEFAULT:
        {
            *_out = (uint8_t)D_INTERNAL_POOL_DOUBLE_RELEASE;

            return D_MEM_OK;
        }

        case D_POOL_DOUBLE_RELEASE_BANDS_FIRST:
        {
            *_out = _asked;

            return (bands) ? D_MEM_OK : D_MEM_ERR_INVALID;
        }

        case D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST:
        {
            *_out = _asked;

            return (walk) ? D_MEM_OK : D_MEM_ERR_INVALID;
        }

        case D_POOL_DOUBLE_RELEASE_EXACT:
        {
            *_out = _asked;

            return ( (bands) &&
             (walk) )
        ? D_MEM_OK
        : D_MEM_ERR_INVALID;
        }

        default:
        {
            return D_MEM_ERR_INVALID;
        }
    }
}

/**
 * @brief Says whether a policy is one this build compiled.
 *
 * @param[in] _policy  the configuration's policy.
 * @return `true` for D_POOL_POLICY_MONOTONIC, and for D_POOL_POLICY_FREE_LIST
 *         and D_POOL_POLICY_GENERATIONAL where the build has them; `false`
 *         otherwise.
 *
 * A policy the build did not compile is refused rather than silently
 * exchanged for another: a caller who asked for generational checking and
 * quietly got none is worse off than one who got an error.
 */
static
bool
d_internal_pool_policy_accept(
    enum dj_pool_policy _policy
)
{
#if (D_INTERNAL_POOL_FREE_LIST == 0)
    if (_policy == D_POOL_POLICY_FREE_LIST)
    {
        return false;
    }
#endif
#if (D_INTERNAL_POOL_GENERATIONAL == 0)
    if (_policy == D_POOL_POLICY_GENERATIONAL)
    {
        return false;
    }
#endif

    return ( (_policy == D_POOL_POLICY_MONOTONIC)  ||
             (_policy == D_POOL_POLICY_FREE_LIST)  ||
             (_policy == D_POOL_POLICY_GENERATIONAL) );
}

/**
 * @brief Lays an empty pool out from a configuration already checked.
 *
 * @param[out] _pool     the pool; not `NULL`.
 * @param[in]  _config   the configuration; not `NULL`.
 * @param[in]  _policy   the configuration's policy, accepted.
 * @param[in]  _align    the slot alignment, from d_pool_align_for; not 0.
 * @param[in]  _stride   the slot stride, from d_pool_stride_for; not 0.
 * @param[in]  _reading  the resolved reading of a second release.
 * @post `_pool` holds no block and no slot.
 *
 * Every block holds the same number of slots, so that index-to-block is a
 * division. A configured block size wins; failing that, the initial
 * reservation is taken as the caller's statement of the right size.
 */
static
void
d_internal_pool_lay_out(
    struct dj_pool*              _pool,
    const struct dj_pool_config* _config,
    enum dj_pool_policy          _policy,
    dj_mem_size                  _align,
    dj_mem_size                  _stride,
    uint8_t                      _reading
)
{
    _pool->source  = d_mem_source_resolve(&_config->source);
    _pool->head    = NULL;
    _pool->tail    = NULL;
    _pool->stride  = _stride;
    _pool->payload = _config->slot_size;
    _pool->align   = _align;

    _pool->capacity    = 0;
    _pool->live        = 0;
    _pool->bump        = 0;
    _pool->max_slots   = _config->max_slots;
    _pool->block_count = 0;
    _pool->policy         = (uint8_t)_policy;
    _pool->double_release = _reading;

    _pool->slots_per_block = _config->slots_per_block;

    if (_pool->slots_per_block == 0)
    {
        _pool->slots_per_block = (_config->initial_slots != 0)
            ? _config->initial_slots
            : (dj_pool_index)D_INTERNAL_POOL_SLOTS_PER_BLOCK;
    }

    if (_pool->slots_per_block == 0)
    {
        _pool->slots_per_block = 1;
    }

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    _pool->blocks         = NULL;
    _pool->block_capacity = 0;
#endif

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    _pool->free_head  = D_POOL_INDEX_NONE;
    _pool->free_count = 0;
#endif

#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    _pool->generation_offset = d_internal_pool_generation_offset(
        d_mem_slot_size(_config->slot_size,
                        _align,
                        (_policy == D_POOL_POLICY_MONOTONIC)
                            ? (dj_mem_size)0
                            : D_INTERNAL_POOL_LINK_SIZE));
#endif

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_clear(&_pool->stats);
#endif

    return;
}

/*
d_pool_init
  NO MEMORY IS OBTAINED unless the configuration asks for initial slots, so a
pool that is created and never used costs its struct and nothing else.
*/
enum dj_mem_status
d_pool_init(
    struct dj_pool*              _pool,
    const struct dj_pool_config* _config
)
{
    uint8_t reading = 0;

    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_config != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_config->slot_size != 0,
                  D_MEM_ERR_INVALID);

    enum dj_pool_policy policy = _config->policy;

    // a reading of a second release the build can't make is refused too
    if (d_internal_pool_reading(_config->double_release,
                                &reading) != D_MEM_OK)
    {
        return D_MEM_ERR_INVALID;
    }

    // a policy the build did not compile, or no policy, is refused
    if (!d_internal_pool_policy_accept(policy))
    {
        return D_MEM_ERR_INVALID;
    }

    dj_mem_size align = d_pool_align_for(_config->slot_align,
                                         policy);
    dj_mem_size stride = d_pool_stride_for(_config->slot_size,
                                           _config->slot_align,
                                           policy);

    if (align == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    if (stride == 0)
    {
        return D_MEM_ERR_OVERFLOW;
    }

    d_internal_pool_lay_out(_pool,
                            _config,
                            policy,
                            align,
                            stride,
                            reading);

    if (_config->initial_slots != 0)
    {
        return d_pool_reserve(_pool,
                              _config->initial_slots);
    }

    return D_MEM_OK;
}

/*
d_pool_reserve
  Grows a block at a time until the capacity reaches the count, and stops at the
first block the source refuses, keeping the blocks it already took.
*/
enum dj_mem_status
d_pool_reserve(
    struct dj_pool* _pool,
    dj_pool_index   _slots
)
{
    enum dj_mem_status status = D_MEM_OK;

    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

    while (_pool->capacity < _slots)
    {
        status = d_internal_pool_grow(_pool);

        if (status != D_MEM_OK)
        {
            return status;
        }
    }

    return D_MEM_OK;
}

/*
d_pool_reset
  NO DESTRUCTOR RUNS - the pool holds raw storage, and anything with a lifetime
must have been finalized by the caller first.
  A GENERATIONAL POOL ADVANCES EVERY SLOT'S COUNTER, so that every handle issued
before the reset is stale afterwards. That is the property that makes reset safe
on a generational pool: the bulk reclaim invalidates the handles that named the
reclaimed slots, rather than leaving them pointing at whatever lands there next.
*/
void
d_pool_reset(
    struct dj_pool* _pool
)
{
#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    struct dj_pool_block* block      = NULL;
    char*                 slots      = NULL;
    dj_pool_index         i          = 0;
    dj_pool_generation*   generation = NULL;
#endif

    if (!_pool)
    {
        return;
    }

#if (D_INTERNAL_POOL_GENERATIONAL == 1)
    if (_pool->policy == (uint8_t)D_POOL_POLICY_GENERATIONAL)
    {
        block = _pool->head;

        while (block)
        {
            slots = d_internal_pool_block_slots(block,
                                                _pool->align);

            for (i = 0; i < block->slot_count; ++i)
            {
                generation = d_internal_pool_generation_at(
                                 _pool,
                                 (void*)(slots + (size_t)((dj_mem_size)i *
                                                          _pool->stride)));

                *generation = (dj_pool_generation)(*generation + 1);
            }

            block = block->next;
        }
    }
#endif

    _pool->live = 0;
    _pool->bump = 0;

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    _pool->free_head  = D_POOL_INDEX_NONE;
    _pool->free_count = 0;
#endif

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_reset(&_pool->stats);
#endif

    return;
}

/*
d_pool_release
  Reads each block's successor before the block goes back to its source, then
leaves the pool empty and still usable, as a freshly prepared one is.
*/
void
d_pool_release(
    struct dj_pool* _pool
)
{
    struct dj_pool_block* next        = NULL;
    dj_mem_size           block_bytes = 0;

    if (!_pool)
    {
        return;
    }

    struct dj_pool_block* block = _pool->head;

    while (block)
    {
        next        = block->next;
        block_bytes = d_internal_pool_block_bytes(block->slot_count,
                                                  _pool->stride,
                                                  _pool->align);

        d_mem_source_release(&_pool->source,
                             (void*)block,
                             block_bytes,
                             _pool->align);

        block = next;
    }

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    if (_pool->blocks)
    {
        d_mem_source_release(
            &_pool->source,
            (void*)_pool->blocks,
            (dj_mem_size)(_pool->block_capacity *
                         sizeof(struct dj_pool_block*)),
            (dj_mem_size)sizeof(struct dj_pool_block*));

        _pool->blocks         = NULL;
        _pool->block_capacity = 0;
    }
#endif

    _pool->head        = NULL;
    _pool->tail        = NULL;
    _pool->capacity    = 0;
    _pool->live        = 0;
    _pool->bump        = 0;
    _pool->block_count = 0;

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    _pool->free_head  = D_POOL_INDEX_NONE;
    _pool->free_count = 0;
#endif

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_clear(&_pool->stats);
#endif

    return;
}


//==============================================================================
// 6.  ACQUIRE AND RELEASE
//==============================================================================

/**
 * @brief Takes the next slot, from the free list if one is waiting and from the
 *        bump region otherwise, growing when neither can supply one.
 *
 * @param[in,out] _pool   the pool; must not be `NULL`.
 * @param[out]    _index  receives the index of the slot taken; must not be
 *                        `NULL`.
 * @return a pointer to the slot, or `NULL` on failure.
 */
static
void*
d_internal_pool_take(
    struct dj_pool* _pool,
    dj_pool_index*  _index
)
{
    void*         slot = NULL;
    dj_pool_index index = D_POOL_INDEX_NONE;

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    // (1) a recycled slot, if there is one. This is the common path in a
    // steady-state pool and costs one load and one store
    if (_pool->free_head != D_POOL_INDEX_NONE)
    {
        index = _pool->free_head;
        slot  = d_internal_pool_slot_at(_pool,
                                        index);

        if (slot)
        {
            _pool->free_head  = d_internal_pool_link_read(_pool,
                                                          slot);
            _pool->free_count = (dj_pool_index)(_pool->free_count - 1);
            *_index           = index;

            return slot;
        }

        // a free list pointing outside the pool is corruption; drop it rather
        // than follow it, and let the bump region answer instead
        _pool->free_head  = D_POOL_INDEX_NONE;
        _pool->free_count = 0;
    }
#endif

    // (2) a slot that has never been used
    if (_pool->bump >= _pool->capacity)
    {
        if (d_internal_pool_grow(_pool) != D_MEM_OK)
        {
            return NULL;
        }
    }

    index = _pool->bump;
    slot  = d_internal_pool_slot_at(_pool,
                                    index);

    if (!slot)
    {
        return NULL;
    }

    _pool->bump = (dj_pool_index)(_pool->bump + 1);
    *_index     = index;

    return slot;
}

/*
d_pool_acquire
  d_pool_acquire_ex, with the status folded into a NULL result.
*/
void*
d_pool_acquire(
    struct dj_pool* _pool
)
{
    struct dj_mem_block block = d_mem_block_empty();

    if (d_pool_acquire_ex(_pool,
                          &block) != D_MEM_OK)
    {
        return NULL;
    }

    return block.ptr;
}

/*
d_pool_acquire_ex
  Empties the output block first, so a failure leaves a block a caller may test
without reading the status. The slot is taken from the free list or the bump,
then prepared and guarded before it is counted.
*/
enum dj_mem_status
d_pool_acquire_ex(
    struct dj_pool*      _pool,
    struct dj_mem_block* _out
)
{

    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

    *_out = d_mem_block_empty();
    dj_pool_index index = D_POOL_INDEX_NONE;
    void*         base  = d_internal_pool_take(_pool,
                                      &index);

    if (!base)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    _pool->live = (dj_pool_index)(_pool->live + 1);

    void* payload = D_INTERNAL_POOL_PAYLOAD_OF(_pool,
                                               base);

    d_mem_prepare(payload,
                  _pool->payload);
    d_mem_redzone_write(payload,
                        _pool->payload);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_acquire(&_pool->stats,
                           _pool->payload);
#endif

    *_out = d_mem_block_make(payload,
                             _pool->payload);

    return D_MEM_OK;
}

#if (D_INTERNAL_POOL_FREE_LIST == 1)

/**
 * @brief Checks that a slot may be released: the pool's, not released
 *        already, its guard bands whole.
 *
 * @param[in]  _pool   the pool; must not be `NULL`, and not monotonic.
 * @param[in]  _slot   the slot; must not be `NULL`.
 * @param[out] _index  receives the slot's index; D_POOL_INDEX_NONE where it is
 *                     not the pool's.
 * @return `D_MEM_OK`; `D_MEM_ERR_FOREIGN` for a slot that is not the pool's;
 *         `D_MEM_ERR_RELEASED` for one released already; or
 *         `D_MEM_ERR_CORRUPT` for one whose bands are damaged.
 *
 * The pointer is established as the pool's BEFORE anything around it is
 * read. Under FREE_LIST_FIRST and EXACT the free list is asked first: a slot
 * on it was released already, and EXACT then asks its bands whether memory
 * was damaged as well. The bands are read before the slot is recycled, so a
 * report names the block that overran rather than whatever lands there next;
 * under BANDS_FIRST the free list is asked after them.
 */
static
enum dj_mem_status
d_internal_pool_release_check(
    const struct dj_pool* _pool,
    void*                 _slot,
    dj_pool_index*        _index
)
{
    *_index = d_pool_index_of(_pool,
                              _slot);

    // a pointer that is not one of this pool's slots
    if (*_index == D_POOL_INDEX_NONE)
    {
        return D_MEM_ERR_FOREIGN;
    }

#   if (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
    // FREE_LIST_FIRST and EXACT: the free list first
    if (_pool->double_release != (uint8_t)D_POOL_DOUBLE_RELEASE_BANDS_FIRST)
    {
        const enum dj_mem_status status = d_internal_pool_free_check(_pool,
                                                                     *_index);

        // EXACT: released, and its bands damaged too
        if ( (status == D_MEM_ERR_RELEASED)                                   &&
             (_pool->double_release == (uint8_t)D_POOL_DOUBLE_RELEASE_EXACT)  &&
             (!d_internal_pool_bands_past_link(_pool,
                                               _slot)) )
        {
            return D_MEM_ERR_CORRUPT;
        }

        // released already
        if (status != D_MEM_OK)
        {
            return status;
        }
    }
#   endif

    // the guard bands, before the slot is recycled
    if (!d_mem_redzone_verify(_slot,
                              _pool->payload))
    {
        return D_MEM_ERR_CORRUPT;
    }

#   if (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
    // BANDS_FIRST: the free list after the bands
    if (_pool->double_release == (uint8_t)D_POOL_DOUBLE_RELEASE_BANDS_FIRST)
    {
        return d_internal_pool_free_check(_pool,
                                          *_index);
    }
#   endif

    return D_MEM_OK;
}

/**
 * @brief Puts a checked slot on the free list.
 *
 * @param[in,out] _pool   the pool; must not be `NULL`.
 * @param[in,out] _slot   the slot, checked by d_internal_pool_release_check.
 * @param[in]     _index  its index.
 * @post the slot heads the free list; its generation, where the pool keeps
 *       them, has advanced.
 *
 * The counter advances before the slot is recycled, so that every handle
 * issued against the old occupant fails to resolve from here on. The
 * free-list link lives at the slot BASE, whose storage is guaranteed wide
 * enough for it; the payload region alone is not.
 */
static
void
d_internal_pool_recycle(
    struct dj_pool* _pool,
    void*           _slot,
    dj_pool_index   _index
)
{
    void* const base = D_INTERNAL_POOL_BASE_OF(_pool,
                                               _slot);

#   if (D_INTERNAL_POOL_GENERATIONAL == 1)
    // a generational pool's handles to the old occupant go stale
    if (_pool->policy == (uint8_t)D_POOL_POLICY_GENERATIONAL)
    {
        dj_pool_generation* const generation =
            d_internal_pool_generation_at(_pool,
                                          base);

        *generation = (dj_pool_generation)(*generation + 1);
    }
#   endif

    d_mem_poison_free(_slot,
                      _pool->payload);
    d_internal_pool_link_write(_pool,
                               base,
                               _pool->free_head);

    _pool->free_head  = _index;
    _pool->free_count = (dj_pool_index)(_pool->free_count + 1);

    // a live count never goes below zero
    if (_pool->live > 0)
    {
        _pool->live = (dj_pool_index)(_pool->live - 1);
    }

#   if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_release(&_pool->stats,
                           _pool->payload);
#   endif

    return;
}

#endif  // D_INTERNAL_POOL_FREE_LIST

/*
d_pool_release_slot
  What happens depends on the policy, and the differences are the reason the
policy exists: MONOTONIC nothing. The slot returns on reset, and this call
reports D_MEM_ERR_UNSUPPORTED so a caller cannot believe otherwise. FREE_LIST
the slot goes on the list and the next acquire will hand it out again.
GENERATIONAL as free-list, and the slot's counter advances first, which is what
makes every handle naming it stale from here on.
*/
enum dj_mem_status
d_pool_release_slot(
    struct dj_pool* _pool,
    void*           _slot
)
{
    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

    // releasing nothing is no error
    if (!_slot)
    {
        return D_MEM_OK;
    }

    // nothing here reads memory, so it is safe on any pointer at all
    if (_pool->policy == (uint8_t)D_POOL_POLICY_MONOTONIC)
    {
        return D_MEM_ERR_UNSUPPORTED;
    }

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    dj_pool_index            index  = D_POOL_INDEX_NONE;
    const enum dj_mem_status status = d_internal_pool_release_check(_pool,
                                                                    _slot,
                                                                    &index);

    // not the pool's, released already, or damaged
    if (status != D_MEM_OK)
    {
        return status;
    }

    d_internal_pool_recycle(_pool,
                            _slot,
                            index);

    return D_MEM_OK;
#else
    return D_MEM_ERR_UNSUPPORTED;
#endif  // D_INTERNAL_POOL_FREE_LIST
}


//==============================================================================
// 7.  HANDLES
//==============================================================================

#if (D_INTERNAL_POOL_GENERATIONAL == 1)

/*
d_pool_handle_null
  Index D_POOL_INDEX_NONE and generation 0, written field by field so both faces
build it alike.
*/
struct dj_pool_handle
d_pool_handle_null(void)
{
    struct dj_pool_handle handle;

    handle.index      = D_POOL_INDEX_NONE;
    handle.generation = 0;

    return handle;
}

/*
d_pool_handle_is_null
  Only the index decides: a null handle's generation means nothing.
*/
bool
d_pool_handle_is_null(
    struct dj_pool_handle _handle
)
{
    return (_handle.index == D_POOL_INDEX_NONE);
}

/*
d_pool_acquire_handle
  UNLIKE A POINTER, THE RESULT IS SAFE TO STORE. Resolving it after the slot has
been released and reused reports D_MEM_ERR_STALE rather than handing back the
new occupant, which is the entire reason the generational policy exists.
*/
enum dj_mem_status
d_pool_acquire_handle(
    struct dj_pool*        _pool,
    struct dj_pool_handle* _out
)
{

    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

    *_out = d_pool_handle_null();

    if (_pool->policy != (uint8_t)D_POOL_POLICY_GENERATIONAL)
    {
        return D_MEM_ERR_UNSUPPORTED;
    }

    dj_pool_index index = D_POOL_INDEX_NONE;
    void*         base  = d_internal_pool_take(_pool,
                                      &index);

    if (!base)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    // the counter advances on acquire as well as on release, so that a fresh
    // slot's counter is never zero - and a zero-initialised handle
    // therefore cannot accidentally resolve to a never-used slot
    dj_pool_generation* generation = d_internal_pool_generation_at(_pool,
                                                                   base);
    *generation = (dj_pool_generation)(*generation + 1);

    _pool->live = (dj_pool_index)(_pool->live + 1);

    void* payload = D_INTERNAL_POOL_PAYLOAD_OF(_pool,
                                               base);

    d_mem_prepare(payload,
                  _pool->payload);
    d_mem_redzone_write(payload,
                        _pool->payload);

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_acquire(&_pool->stats,
                           _pool->payload);
#endif

    _out->index      = index;
    _out->generation = *generation;

    return D_MEM_OK;
}

/*
d_pool_resolve_ex
  Clears the output first. The policy, the handle and the index are judged
before the slot is read, and the generation beside the slot decides last, so a
stale handle never reaches the slot's new occupant.
*/
enum dj_mem_status
d_pool_resolve_ex(
    const struct dj_pool* _pool,
    struct dj_pool_handle _handle,
    void**                _out
)
{

    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

    *_out = NULL;

    if (_pool->policy != (uint8_t)D_POOL_POLICY_GENERATIONAL)
    {
        return D_MEM_ERR_UNSUPPORTED;
    }

    if (d_pool_handle_is_null(_handle))
    {
        return D_MEM_ERR_FOREIGN;
    }

    void* base = d_internal_pool_slot_at(_pool,
                                         _handle.index);

    if (!base)
    {
        return D_MEM_ERR_FOREIGN;
    }

    dj_pool_generation* generation = d_internal_pool_generation_at(_pool,
                                                                   base);

    // the whole mechanism, in one comparison: the slot remembers how many
    // times it has turned over, and the handle remembers which turn it was
    // issued on
    if (*generation != _handle.generation)
    {
        return D_MEM_ERR_STALE;
    }

    *_out = D_INTERNAL_POOL_PAYLOAD_OF(_pool,
                                       base);

    return D_MEM_OK;
}

/*
d_pool_resolve
  d_pool_resolve_ex, with the status folded into a NULL result.
*/
void*
d_pool_resolve(
    const struct dj_pool* _pool,
    struct dj_pool_handle _handle
)
{
    void* slot = NULL;

    if (d_pool_resolve_ex(_pool,
                          _handle,
                          &slot) != D_MEM_OK)
    {
        return NULL;
    }

    return slot;
}

/*
d_pool_handle_is_live
  A handle is live exactly when it resolves.
*/
bool
d_pool_handle_is_live(
    const struct dj_pool* _pool,
    struct dj_pool_handle _handle
)
{
    return (d_pool_resolve(_pool,
                           _handle) != NULL);
}

/*
d_pool_release_handle
  Preferred over releasing by pointer on a generational pool: the handle already
carries the index, so this is O(1) where the pointer form must first find which
block the address belongs to.
*/
enum dj_mem_status
d_pool_release_handle(
    struct dj_pool*       _pool,
    struct dj_pool_handle _handle
)
{
    void* payload = NULL;

    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

    enum dj_mem_status status = d_pool_resolve_ex(_pool,
                                                  _handle,
                                                  &payload);

    if (status != D_MEM_OK)
    {
        return status;
    }

    if (!d_mem_redzone_verify(payload,
                              _pool->payload))
    {
        return D_MEM_ERR_CORRUPT;
    }

    void* base = D_INTERNAL_POOL_BASE_OF(_pool,
                                          payload);
    dj_pool_generation* generation = d_internal_pool_generation_at(_pool,
                                                                   base);
    *generation = (dj_pool_generation)(*generation + 1);

    d_mem_poison_free(payload,
                      _pool->payload);

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    d_internal_pool_link_write(_pool,
                               base,
                               _pool->free_head);

    _pool->free_head  = _handle.index;
    _pool->free_count = (dj_pool_index)(_pool->free_count + 1);
#endif

    if (_pool->live > 0)
    {
        _pool->live = (dj_pool_index)(_pool->live - 1);
    }

#if (D_INTERNAL_MEM_STATS == 1)
    d_mem_stats_on_release(&_pool->stats,
                           _pool->payload);
#endif

    return D_MEM_OK;
}

#endif  // D_INTERNAL_POOL_GENERATIONAL


//==============================================================================
// 8.  ADDRESSING
//==============================================================================

/*
d_pool_at
  This does NOT say whether the slot is live - the pool holds raw storage and
does not track occupancy per slot except through the generation counter. On a
generational pool, resolve a handle instead.
*/
void*
d_pool_at(
    const struct dj_pool* _pool,
    dj_pool_index         _index
)
{

    if (!_pool)
    {
        return NULL;
    }

    void* base = d_internal_pool_slot_at(_pool,
                                         _index);

    if (!base)
    {
        return NULL;
    }

    return D_INTERNAL_POOL_PAYLOAD_OF(_pool,
                                      base);
}

/*
d_pool_index_of
  COST: O(blocks), because the block table indexes by slot number and not by
address, so the block containing an arbitrary address must be found by scanning.
That is why a generational caller should release by handle - the handle already
carries the index - and why this is documented rather than hidden.
*/
dj_pool_index
d_pool_index_of(
    const struct dj_pool* _pool,
    const void*           _slot
)
{
    const char* slots  = NULL;
    dj_mem_size span   = 0;
    dj_mem_size offset = 0;

    if ( (!_pool) ||
         (!_slot) )
    {
        return D_POOL_INDEX_NONE;
    }

    // the caller holds a PAYLOAD pointer; slot arithmetic is done on bases
    const char*           target = (const char*)_slot -
                                   (size_t)D_INTERNAL_POOL_LEAD(_pool);
    struct dj_pool_block* block  = _pool->head;

    while (block)
    {
        slots = d_internal_pool_block_slots(block,
                                            _pool->align);
        span  = (dj_mem_size)((dj_mem_size)block->slot_count * _pool->stride);

        if ( ((uintptr_t)target >= (uintptr_t)slots) &&
             ((uintptr_t)target <  (uintptr_t)(slots + (size_t)span)) )
        {
            offset = (dj_mem_size)(target - slots);

            // an address partway into a slot is a caller error rather than a
            // slot to round to, and is reported as naming no slot
            if ((offset % _pool->stride) != 0)
            {
                return D_POOL_INDEX_NONE;
            }

            return (dj_pool_index)((dj_mem_size)block->first_index +
                                  (offset / _pool->stride));
        }

        block = block->next;
    }

    return D_POOL_INDEX_NONE;
}


//==============================================================================
// 9.  ITERATION
//==============================================================================

#if (D_INTERNAL_POOL_ITERATE == 1)

/*
d_pool_first
  WHAT THE WALK CANNOT TELL YOU: a pool holds raw storage and does not record
which slots are live, so the walk visits released slots too. A caller that needs
live-only iteration should either keep its own occupancy set or use a
generational pool and check each slot's handle. Saying so here is better than a
walk that quietly lies.
*/
struct dj_pool_cursor
d_pool_first(
    const struct dj_pool* _pool
)
{
    struct dj_pool_cursor cursor;  // filled field by field below

    cursor.block  = NULL;
    cursor.index  = 0;
    cursor.offset = 0;

    if ( (_pool) &&
         (_pool->bump > 0) )
    {
        cursor.block = _pool->head;
    }

    return cursor;
}

/*
d_pool_cursor_valid
  A cursor is valid while it names a block and its index is below the bump:
slots past the bump have never been handed out.
*/
bool
d_pool_cursor_valid(
    const struct dj_pool*        _pool,
    const struct dj_pool_cursor* _cursor
)
{
    if ( (!_pool)    ||
         (!_cursor)  ||
         (!_cursor->block) )
    {
        return false;
    }

    return (_cursor->index < _pool->bump);
}

/*
d_pool_cursor_slot
  The cursor's block, its offset times the stride, then the payload's place in
the slot, which is past the leading guard band where bands are built.
*/
void*
d_pool_cursor_slot(
    const struct dj_pool*        _pool,
    const struct dj_pool_cursor* _cursor
)
{
    if (!d_pool_cursor_valid(_pool,
                             _cursor))
    {
        return NULL;
    }

    return D_INTERNAL_POOL_PAYLOAD_OF(
               _pool,
               d_internal_pool_block_slots(_cursor->block,
                                           _pool->align) +
                   (size_t)((dj_mem_size)_cursor->offset * _pool->stride));
}

/*
d_pool_next
  Moves the index and the offset together, and steps to the next block when the
offset passes the block's slot count.
*/
void
d_pool_next(
    const struct dj_pool*  _pool,
    struct dj_pool_cursor* _cursor
)
{
    if ( (!_pool)    ||
         (!_cursor)  ||
         (!_cursor->block) )
    {
        return;
    }

    _cursor->index  = (dj_pool_index)(_cursor->index + 1);
    _cursor->offset = (dj_pool_index)(_cursor->offset + 1);

    // crossing a block boundary is the only thing this has to get right, and
    // it is a comparison rather than a division because the cursor already
    // knows where it is
    if (_cursor->offset >= _cursor->block->slot_count)
    {
        _cursor->block  = _cursor->block->next;
        _cursor->offset = 0;
    }

    return;
}

#endif  // D_INTERNAL_POOL_ITERATE


//==============================================================================
// 10. QUERIES
//==============================================================================

/*
d_pool_is_valid
  A prepared pool has a stride and a payload size; a zeroed or refused one has
neither.
*/
bool
d_pool_is_valid(
    const struct dj_pool* _pool
)
{
    if (!_pool)
    {
        return false;
    }

    return ( (_pool->stride != 0) &&
             (_pool->payload != 0) );
}

/*
d_pool_size
  The live count the pool keeps; a NULL pool holds none.
*/
dj_pool_index
d_pool_size(
    const struct dj_pool* _pool
)
{
    if (!_pool)
    {
        return 0;
    }

    return _pool->live;
}

/*
d_pool_capacity
  The capacity the pool keeps; a NULL pool has none.
*/
dj_pool_index
d_pool_capacity(
    const struct dj_pool* _pool
)
{
    if (!_pool)
    {
        return 0;
    }

    return _pool->capacity;
}

/*
d_pool_available
  The slots past the bump, plus the free list's where the build has one.
*/
dj_pool_index
d_pool_available(
    const struct dj_pool* _pool
)
{

    if (!_pool)
    {
        return 0;
    }

    dj_mem_size available = (dj_mem_size)((dj_mem_size)_pool->capacity -
                                         (dj_mem_size)_pool->bump);

#if (D_INTERNAL_POOL_FREE_LIST == 1)
    available = (dj_mem_size)(available + (dj_mem_size)_pool->free_count);
#endif

    return (dj_pool_index)available;
}

/*
d_pool_slot_size
  The payload size, not the stride: what a caller may use of a slot.
*/
dj_mem_size
d_pool_slot_size(
    const struct dj_pool* _pool
)
{
    if (!_pool)
    {
        return 0;
    }

    return _pool->payload;
}

/*
d_pool_slot_align
  The alignment the pool resolved at init.
*/
dj_mem_size
d_pool_slot_align(
    const struct dj_pool* _pool
)
{
    if (!_pool)
    {
        return 0;
    }

    return _pool->align;
}

/*
d_pool_block_count
  The count of blocks the pool took from its source.
*/
dj_mem_size
d_pool_block_count(
    const struct dj_pool* _pool
)
{
    if (!_pool)
    {
        return 0;
    }

    return _pool->block_count;
}

/*
d_pool_bytes_allocated
  This is the honest cost of the pool, as distinct from capacity times slot size
- which omits exactly the overhead a caller weighing the pool wants to see.
*/
dj_mem_size
d_pool_bytes_allocated(
    const struct dj_pool* _pool
)
{

    if (!_pool)
    {
        return 0;
    }

    dj_mem_size           total = 0;
    struct dj_pool_block* block = _pool->head;

    while (block)
    {
        total = (dj_mem_size)(total +
                             d_internal_pool_block_bytes(block->slot_count,
                                                         _pool->stride,
                                                         _pool->align));
        block = block->next;
    }

#if (D_INTERNAL_POOL_BLOCK_TABLE == 1)
    total = (dj_mem_size)(total +
                         (_pool->block_capacity *
                          sizeof(struct dj_pool_block*)));
#endif

    return total;
}

/*
d_pool_utilization
  Live slots over capacity, in double; 0.0 for a pool with no capacity.
*/
double
d_pool_utilization(
    const struct dj_pool* _pool
)
{
    if ( (!_pool) ||
         (_pool->capacity == 0) )
    {
        return 0.0;
    }

    return ((double)_pool->live / (double)_pool->capacity);
}

/*
d_pool_stats
  A copy of the pool's accounting block where the build keeps one; otherwise a
cleared block and D_MEM_ERR_UNSUPPORTED.
*/
enum dj_mem_status
d_pool_stats(
    const struct dj_pool* _pool,
    struct dj_mem_stats*  _out
)
{
    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_pool != NULL,
                  D_MEM_ERR_NULL);

#if (D_INTERNAL_MEM_STATS == 1)
    *_out = _pool->stats;

    return D_MEM_OK;
#else
    d_mem_stats_clear(_out);

    return D_MEM_ERR_UNSUPPORTED;
#endif
}

#if (D_INTERNAL_POOL_OWNS == 1)

/*
d_pool_double_release
  The reading the pool took at init.
*/
uint8_t
d_pool_double_release(
    const struct dj_pool* _pool
)
{
    return (_pool) ? _pool->double_release : (uint8_t)0;
}

/*
d_pool_owns
  A slot is the pool's exactly when d_pool_index_of finds its index.
*/
bool
d_pool_owns(
    const struct dj_pool* _pool,
    const void*           _slot
)
{
    return (d_pool_index_of(_pool,
                            _slot) != D_POOL_INDEX_NONE);
}

#endif  // D_INTERNAL_POOL_OWNS

///////////////////////////////////////////////////////////////////////////////
///                  XI.   THE ABSTRACT MACHINE (OPT-IN)                    ///
///////////////////////////////////////////////////////////////////////////////

#if (D_INTERNAL_POOL_MACHINE == 1)

// d_internal_pool_readings
//   constant: the readings this build can make, by name, with their values;
// with neither check built, "none", which is the only reading there is.
static const struct dj_option_env_name d_internal_pool_readings[] =
{
#   if (D_INTERNAL_MEM_REDZONE == 1) && (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
    { "bands_first",     (int64_t)D_POOL_DOUBLE_RELEASE_BANDS_FIRST },
    { "free_list_first", (int64_t)D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST },
    { "exact",           (int64_t)D_POOL_DOUBLE_RELEASE_EXACT }
#   elif (D_INTERNAL_MEM_REDZONE == 1)
    { "bands_first",     (int64_t)D_POOL_DOUBLE_RELEASE_BANDS_FIRST }
#   elif (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
    { "free_list_first", (int64_t)D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST }
#   else
    { "none",            (int64_t)0 }
#   endif
};

// dj_internal_pool_unbuilt
//   constant: the readings ruled but not built here, refused by name; none
// when both the guard bands and the free-list walk are built.
#   if !( (D_INTERNAL_MEM_REDZONE == 1) &&                                    \
          (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1) )
static const struct dj_option_env_name dj_internal_pool_unbuilt[] =
{
#       if (D_INTERNAL_MEM_REDZONE == 1)
    { "free_list_first", (int64_t)D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST },
#       elif (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
    { "bands_first",     (int64_t)D_POOL_DOUBLE_RELEASE_BANDS_FIRST },
#       else
    { "bands_first",     (int64_t)D_POOL_DOUBLE_RELEASE_BANDS_FIRST },
    { "free_list_first", (int64_t)D_POOL_DOUBLE_RELEASE_FREE_LIST_FIRST },
#       endif
    { "exact",           (int64_t)D_POOL_DOUBLE_RELEASE_EXACT }
};
#   endif

// D_INTERNAL_POOL_UNBUILT
//   macro (internal): the table of unbuilt readings, or NULL when there are
// none.
#   if (D_INTERNAL_MEM_REDZONE == 1) && (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
#       define D_INTERNAL_POOL_UNBUILT        NULL
#   else
#       define D_INTERNAL_POOL_UNBUILT        dj_internal_pool_unbuilt
#   endif

// D_INTERNAL_POOL_UNBUILT_COUNT
//   macro (internal): the rows of that table.
#   if (D_INTERNAL_MEM_REDZONE == 1) && (D_INTERNAL_POOL_DOUBLE_FREE_CHECK == 1)
#       define D_INTERNAL_POOL_UNBUILT_COUNT  0u
#   else
#       define D_INTERNAL_POOL_UNBUILT_COUNT                                  \
            (sizeof(dj_internal_pool_unbuilt) /                               \
             sizeof(dj_internal_pool_unbuilt[0]))
#   endif

// dj_internal_pool_env_vars
//   constant: the schema; the row's default is the knob's reading.
static const struct dj_option_env_var
dj_internal_pool_env_vars[D_POOL_ENV_VAR_COUNT] =
{
    D_OPTION_ENV_ROW_REFUSING(D_OPTION_ENV_KIND_CHOICE,
                              "double_release",
                              d_internal_pool_readings,
                              sizeof(d_internal_pool_readings) /
                                  sizeof(d_internal_pool_readings[0]),
                              D_INTERNAL_POOL_UNBUILT,
                              D_INTERNAL_POOL_UNBUILT_COUNT,
                              NULL,
                              D_INTERNAL_POOL_DOUBLE_RELEASE,
                              INT64_MIN,
                              INT64_MAX,
                              0.0,
                              NULL,
                              "D_CFG_POOL_DOUBLE_RELEASE",
                              "how a pool reads a second release of a slot",
                              0u)
};

/*
d_pool_env_vars
  The table is constant, so frames may borrow it for as long as they live.
*/
const struct dj_option_env_var*
d_pool_env_vars(void)
{
    return dj_internal_pool_env_vars;
}

/*
d_pool_config_from_env
  Takes double_release from the frame when it declares the schema; a frame
that doesn't, or no frame, leaves the configuration's own. The frame holds a
reading this build has, since binding any other fails by name.
*/
bool
d_pool_config_from_env(
    const struct dj_option_env* _env,
    uint32_t                    _scope,
    struct dj_pool_config*      _config
)
{
    // parameter validation
    if (!_config)
    {
        return false;
    }

    // a missing frame leaves the configuration as it is
    if (!_env)
    {
        return true;
    }

    const struct dj_option_result found =
        d_option_env_find(_env,
                          "double_release",
                          strlen("double_release"));

    // a frame without the schema leaves it too
    if (found.is_ok)
    {
        _config->double_release =
            (uint8_t)d_option_env_int(_env,
                                      _scope,
                                      found.payload.value);
    }

    return true;
}


#endif  // D_INTERNAL_POOL_MACHINE
