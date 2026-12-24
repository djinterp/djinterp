/*******************************************************************************
* djinterp [memory]                                                 mem_source.c
*
* The byte sources of mem_source.h: the four built-in sources (system, null,
* buffer and counting), their operation tables, and the protocol's operations
* every allocator calls through, the emulation among them that makes the
* reallocate slot optional: allocate, copy and release.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/mem_source.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../inc/djinterp/c/memory/mem_source.h"  // corresponding header
// std
#include <string.h>  // memcpy
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/config/c/memory/cfg_mem_source.h"  // D_INTERNAL_MEM_*
#include "../../../../inc/djinterp/c/memory/mem_common.h"  // dj_mem_block,
                                                           // dj_mem_size
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t

#if ( (D_INTERNAL_MEM_SOURCE_SYSTEM == 1) ||                                  \
      (D_INTERNAL_MEM_SOURCE_REALLOC == 1) )
#   include <stdlib.h>  // malloc, free, aligned_alloc, posix_memalign
#endif
#if ( (D_INTERNAL_MEM_SOURCE_SYSTEM == 1) &&                                  \
      (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_WIN32) )
#   include <malloc.h>  // _aligned_malloc, _aligned_free
#endif


//==============================================================================
// 1.  THE SYSTEM SOURCE
//==============================================================================

#if (D_INTERNAL_MEM_SOURCE_SYSTEM == 1)

/**
 * @brief Reports whether a request needs more than malloc guarantees.
 *
 * @param[in] _align  the normalized alignment.
 * @return `true` if `_align` exceeds the platform's fundamental alignment;
 *         `false` otherwise.
 *
 * This is the branch that keeps the common case free: malloc already returns
 * memory suitable for any fundamental type, so a request at or below that
 * alignment takes plain malloc and pays none of the over-alignment machinery -
 * no size rounding, no stored raw pointer, no second free routine.
 */
static
bool
d_internal_mem_system_needs_aligned_path(
    dj_mem_size _align
)
{
    return (_align > D_MEM_MAX_ALIGN);
}

#if (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_MANUAL)

/**
 * @brief Satisfies an over-aligned request on a platform with no aligned
 *        allocator.
 *
 * @param[in] _bytes  the payload size; must be non-zero.
 * @param[in] _align  the required alignment; must be a power of two.
 * @return a pointer to `_bytes` aligned bytes, or `NULL` on failure or
 *         overflow.
 *
 * Over-allocates by (align - 1) plus one pointer, aligns the payload inside
 * that range, and stores the raw allocation immediately before the payload so
 * that release can find it again.
 */
static
void*
d_internal_mem_manual_aligned_alloc(
    dj_mem_size _bytes,
    dj_mem_size _align
)
{

    dj_mem_size overhead = 0;
    dj_mem_size total    = 0;
    void*       raw      = NULL;
    char*       payload  = NULL;

    // the payload may start anywhere in the first _align bytes, and one
    // pointer must fit behind wherever it starts
    overhead = (dj_mem_size)(_align + (dj_mem_size)sizeof(void*));

    if (d_mem_add_would_overflow(_bytes,
                                 overhead))
    {
        return NULL;
    }

    total = (dj_mem_size)(_bytes + overhead);
    raw   = malloc((size_t)total);

    if (!raw)
    {
        return NULL;
    }

    // align forward from the first byte that leaves room for the back-pointer
    payload = (char*)raw + sizeof(void*);
    payload = payload +
              (size_t)d_mem_align_padding((dj_mem_size)(uintptr_t)payload,
                                          _align);

    ((void**)payload)[-1] = raw;

    return (void*)payload;
}

/**
 * @brief Releases a block produced by d_internal_mem_manual_aligned_alloc.
 *
 * @param[in,out] _ptr  the payload pointer; must not be `NULL`.
 */
static
void
d_internal_mem_manual_aligned_free(
    void* _ptr
)
{
    free(((void**)_ptr)[-1]);

    return;
}

#endif  // D_CFG_MEM_SOURCE_ALIGN_MANUAL

/**
 * @brief The system source's allocate slot: malloc for ordinary alignments, and
 *        the configured over-alignment path above that.
 *
 * @param[in] _context  unused; the system source is stateless.
 * @param[in] _bytes    the request size.
 * @param[in] _align    the required alignment, already normalized by the
 *                      caller.
 * @return a pointer to `_bytes` bytes aligned to `_align`, or `NULL`.
 */
static
void*
d_internal_mem_system_allocate(
    void*       _context,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    D_MEM_UNUSED(_context);

    if (_bytes == 0)
    {
        return NULL;
    }

    // the fast path: malloc already meets any fundamental alignment
    if (!d_internal_mem_system_needs_aligned_path(_align))
    {
        return malloc((size_t)_bytes);
    }

#if (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_C11)
    {
        dj_mem_size rounded = 0;

        // C11 aligned_alloc requires the size to be a multiple of the
        // alignment; rounding up is the caller's job, not the library's
        if (d_mem_align_would_overflow(_bytes,
                                       _align))
        {
            return NULL;
        }

        rounded = d_mem_align_up(_bytes,
                                 _align);

        return aligned_alloc((size_t)_align,
                             (size_t)rounded);
    }
#elif (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_POSIX)
    {
        void*       result = NULL;
        dj_mem_size align  = _align;

        // posix_memalign additionally requires a multiple of sizeof(void*)

        if (align < (dj_mem_size)sizeof(void*))
        {
            align = (dj_mem_size)sizeof(void*);
        }

        if (posix_memalign(&result,
                           (size_t)align,
                           (size_t)_bytes) != 0)
        {
            return NULL;
        }

        return result;
    }
#elif (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_WIN32)
    return _aligned_malloc((size_t)_bytes,
                           (size_t)_align);
#else
    return d_internal_mem_manual_aligned_alloc(_bytes,
                                               _align);
#endif
}

/**
 * @brief The system source's release slot.
 *
 * @note Chooses the same branch allocate did, which is why the contract
 *       requires the caller to hand back the alignment it was given.
 *
 * @param[in] _context  unused.
 * @param[in] _ptr      the block to release; may be `NULL`.
 * @param[in] _bytes    the size it was allocated with; unused by this
 *                      source.
 * @param[in] _align    the alignment it was allocated with.
 */
static
void
d_internal_mem_system_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    D_MEM_UNUSED(_context);
    D_MEM_UNUSED(_bytes);

    if (!_ptr)
    {
        return;
    }

    if (!d_internal_mem_system_needs_aligned_path(_align))
    {
        free(_ptr);

        return;
    }

#if (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_WIN32)
    _aligned_free(_ptr);
#elif (D_INTERNAL_MEM_SOURCE_ALIGNED_API == D_CFG_MEM_SOURCE_ALIGN_MANUAL)
    d_internal_mem_manual_aligned_free(_ptr);
#else
    free(_ptr);
#endif

    return;
}

#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)

/**
 * @brief The system source's reallocate slot.
 *
 * @note Only the malloc path can grow in place; every over-aligned path must
 *       move, so this returns `NULL` there and lets the generic emulation in
 *       d_mem_source_reallocate do the copy.
 *
 * @param[in] _context    unused.
 * @param[in] _ptr        the block to resize; may be `NULL`, which means
 *                        allocate.
 * @param[in] _old_bytes  its current size; unused by this source.
 * @param[in] _new_bytes  the requested size.
 * @param[in] _align      the alignment it was allocated with.
 * @return a pointer to the resized block, or `NULL` when the resize failed or
 *         when this source cannot resize a block of that alignment in place. In
 *         the latter case the ORIGINAL BLOCK IS UNTOUCHED, which is what makes
 *         the fallback safe.
 */
static
void*
d_internal_mem_system_reallocate(
    void*       _context,
    void*       _ptr,
    dj_mem_size _old_bytes,
    dj_mem_size _new_bytes,
    dj_mem_size _align
)
{
    D_MEM_UNUSED(_context);
    D_MEM_UNUSED(_old_bytes);

    // an over-aligned block cannot be grown in place: realloc makes no
    // alignment promise about the block it returns
    if (d_internal_mem_system_needs_aligned_path(_align))
    {
        return NULL;
    }

    if (_new_bytes == 0)
    {
        return NULL;
    }

    return realloc(_ptr,
                   (size_t)_new_bytes);
}

#endif  // D_INTERNAL_MEM_SOURCE_REALLOC

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)

/**
 * @brief The system source's max_size slot.
 *
 * @param[in] _context  unused.
 * @return `D_MEM_SIZE_MAX`. The system heap's real ceiling is not knowable
 *         without asking it, and a guess would be worse than an honest
 *         "unbounded".
 */
static
dj_mem_size
d_internal_mem_system_max_size(
    const void* _context
)
{
    D_MEM_UNUSED(_context);

    return D_MEM_SIZE_MAX;
}

#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE

// dj_internal_mem_system_vtable
//   constant: the system source's operation table. One instance for the
// process, since the source is stateless.
static const struct dj_mem_source_vtable dj_internal_mem_system_vtable =
{
    d_internal_mem_system_allocate,
    d_internal_mem_system_release
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    , d_internal_mem_system_reallocate
#endif
#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    , d_internal_mem_system_max_size
#endif
#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    , "system"
#endif
};

/*
d_mem_source_system
  The system operation table, with no context: the heap is the only state, and
the C library keeps it.
*/
struct dj_mem_source
d_mem_source_system(void)
{
    struct dj_mem_source source;

    source.vtable  = &dj_internal_mem_system_vtable;
    source.context = NULL;

    return source;
}

#endif  // D_INTERNAL_MEM_SOURCE_SYSTEM


//==============================================================================
// 2.  THE NULL SOURCE
//==============================================================================

#if (D_INTERNAL_MEM_SOURCE_NULL == 1)

/**
 * @brief The null source's allocate slot: refuses everything.
 *
 * @param[in] _context  unused.
 * @param[in] _bytes    unused.
 * @param[in] _align    unused.
 * @return `NULL`, always.
 */
static
void*
d_internal_mem_null_allocate(
    void*       _context,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{
    D_MEM_UNUSED(_context);
    D_MEM_UNUSED(_bytes);
    D_MEM_UNUSED(_align);

    return NULL;
}

/**
 * @brief The null source's release slot: a no-op, since it never vended
 *        anything.
 *
 * @param[in] _context  unused.
 * @param[in] _ptr      unused.
 * @param[in] _bytes    unused.
 * @param[in] _align    unused.
 */
static
void
d_internal_mem_null_release(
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

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)

/**
 * @brief The null source's max_size slot.
 *
 * @param[in] _context  unused.
 * @return zero - which lets an allocator discover it can never grow BEFORE it
 *         tries, and is the reason this slot is worth a pointer.
 */
static
dj_mem_size
d_internal_mem_null_max_size(
    const void* _context
)
{
    D_MEM_UNUSED(_context);

    return 0;
}

#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE

// d_internal_mem_null_vtable
//   constant: the null source's operation table.
static const struct dj_mem_source_vtable d_internal_mem_null_vtable =
{
    d_internal_mem_null_allocate,
    d_internal_mem_null_release
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    , NULL
#endif
#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    , d_internal_mem_null_max_size
#endif
#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    , "null"
#endif
};

/*
d_mem_source_null
  The null operation table, with no context: refusing needs no state.
*/
struct dj_mem_source
d_mem_source_null(void)
{
    struct dj_mem_source source;

    source.vtable  = &d_internal_mem_null_vtable;
    source.context = NULL;

    return source;
}

#endif  // D_INTERNAL_MEM_SOURCE_NULL


//==============================================================================
// 3.  THE BUFFER SOURCE
//==============================================================================

#if (D_INTERNAL_MEM_SOURCE_BUFFER == 1)

/**
 * @brief The buffer source's allocate slot: a bump pointer over the caller's
 *        memory.
 *
 * @param[in,out] _context  the struct dj_mem_buffer_source; must not be `NULL`.
 * @param[in]     _bytes    the request size.
 * @param[in]     _align    the required alignment.
 * @return a pointer into the caller's buffer, or `NULL` when the buffer cannot
 *         satisfy the request.
 */
static
void*
d_internal_mem_buffer_allocate(
    void*       _context,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{

    if ( (!_context) ||
         (_bytes == 0) )
    {
        return NULL;
    }

    struct dj_mem_buffer_source* state = (struct dj_mem_buffer_source*)_context;

    // align relative to the real address, not to the offset: the caller's
    // buffer is not itself guaranteed to be aligned to _align
    uintptr_t   cursor  = (uintptr_t)(state->base + state->used);
    dj_mem_size padding = d_mem_align_padding((dj_mem_size)cursor,
                                              _align);

    if (d_mem_add_would_overflow(state->used,
                                 padding))
    {
        return NULL;
    }

    dj_mem_size start = (dj_mem_size)(state->used + padding);

    if (d_mem_add_would_overflow(start,
                                 _bytes))
    {
        return NULL;
    }

    dj_mem_size end = (dj_mem_size)(start + _bytes);

    // a fixed buffer reports exhaustion; it never grows
    if (end > state->capacity)
    {
        return NULL;
    }

    state->used        = end;
    state->last_offset = start;
    state->last_size   = _bytes;

    return (void*)(state->base + start);
}

/**
 * @brief The buffer source's release slot.
 *
 * @param[in,out] _context  the struct dj_mem_buffer_source; may be `NULL`.
 * @param[in]     _ptr      the block to release; may be `NULL`.
 * @param[in]     _bytes    the size it was allocated with.
 * @param[in]     _align    unused; the block's position already encodes its
 *                          alignment.
 *
 * Reclaims the block only when it is the most recent one, which is the case
 * that actually arises - an allocator that takes a region, finds it unusable,
 * and hands it straight back. Any earlier block is retained until reset,
 * because a free list for the handful of large regions this source vends would
 * cost more than it recovers.
 */
static
void
d_internal_mem_buffer_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{

    D_MEM_UNUSED(_align);

    if ( (!_context) ||
         (!_ptr) )
    {
        return;
    }

    struct dj_mem_buffer_source* state = (struct dj_mem_buffer_source*)_context;

    // pop only when this is exactly the block the bump pointer last vended
    if ( (state->last_size == _bytes)  &&
         (state->last_size != 0)       &&
         ((char*)_ptr == (state->base + state->last_offset)) )
    {
        state->used      = state->last_offset;
        state->last_size = 0;
    }

    return;
}

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)

/**
 * @brief The buffer source's max_size slot.
 *
 * @param[in] _context  the struct dj_mem_buffer_source; may be `NULL`.
 * @return the bytes still unused, ignoring alignment padding - an upper bound,
 *         which is what a growth policy wants when deciding how large a step to
 *         attempt.
 */
static
dj_mem_size
d_internal_mem_buffer_max_size(
    const void* _context
)
{

    if (!_context)
    {
        return 0;
    }

    const struct dj_mem_buffer_source* state =
        (const struct dj_mem_buffer_source*)_context;

    return (dj_mem_size)(state->capacity - state->used);
}

#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE

// d_internal_mem_buffer_vtable
//   constant: the buffer source's operation table. Its reallocate slot is
// deliberately null: growing in place would only ever succeed for the most
// recent block, and the emulation handles that case correctly anyway.
static const struct dj_mem_source_vtable d_internal_mem_buffer_vtable =
{
    d_internal_mem_buffer_allocate,
    d_internal_mem_buffer_release
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    , NULL
#endif
#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    , d_internal_mem_buffer_max_size
#endif
#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    , "buffer"
#endif
};

/*
d_mem_buffer_source_init
  The buffer is NOT copied and NOT owned. It must outlive every allocator that
draws from the resulting source, which is the caller's obligation and the whole
point: this is how a static array becomes an allocator.
*/
enum dj_mem_status
d_mem_buffer_source_init(
    struct dj_mem_buffer_source* _state,
    void*                        _buffer,
    dj_mem_size                  _bytes
)
{
    D_MEM_REQUIRE(_state != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_buffer != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_bytes != 0,
                  D_MEM_ERR_INVALID);

    _state->base        = (char*)_buffer;
    _state->capacity    = _bytes;
    _state->used        = 0;
    _state->last_offset = 0;
    _state->last_size   = 0;

    return D_MEM_OK;
}

/*
d_mem_source_buffer
  Starts from the unset source and takes the buffer table and the state only
when the state is there.
*/
struct dj_mem_source
d_mem_source_buffer(
    struct dj_mem_buffer_source* _state
)
{
    struct dj_mem_source source = d_mem_source_none();

    // a NULL state gives the unset source, not one that faults on first use
    if (_state)
    {
        source.vtable  = &d_internal_mem_buffer_vtable;
        source.context = (void*)_state;
    }

    return source;
}

/*
d_mem_buffer_source_used
  Reads the state's count; a NULL state has handed out nothing.
*/
dj_mem_size
d_mem_buffer_source_used(
    const struct dj_mem_buffer_source* _state
)
{
    if (!_state)
    {
        return 0;
    }

    return _state->used;
}

/*
d_mem_buffer_source_remaining
  The capacity less what is used, which never wraps: the allocate path keeps the
used count within the capacity.
*/
dj_mem_size
d_mem_buffer_source_remaining(
    const struct dj_mem_buffer_source* _state
)
{
    if (!_state)
    {
        return 0;
    }

    return (dj_mem_size)(_state->capacity - _state->used);
}

/*
d_mem_buffer_source_reset
  EVERY BLOCK IT EVER VENDED IS INVALIDATED. Reset it only when every allocator
drawing from it has itself been released.
*/
void
d_mem_buffer_source_reset(
    struct dj_mem_buffer_source* _state
)
{
    if (_state)
    {
        d_mem_poison_free((void*)_state->base,
                          _state->used);

        _state->used        = 0;
        _state->last_offset = 0;
        _state->last_size   = 0;
    }

    return;
}

#endif  // D_INTERNAL_MEM_SOURCE_BUFFER


//==============================================================================
// 4.  THE COUNTING SOURCE
//==============================================================================

#if (D_INTERNAL_MEM_SOURCE_COUNTER == 1)

/**
 * @brief The counting source's allocate slot: forwards, then records.
 *
 * @param[in,out] _context  the struct dj_mem_counting_source; must not be
 *                          `NULL`.
 * @param[in]     _bytes    the request size.
 * @param[in]     _align    the required alignment.
 * @return Whatever the wrapped source returned.
 */
static
void*
d_internal_mem_counting_allocate(
    void*       _context,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{

    if (!_context)
    {
        return NULL;
    }

    struct dj_mem_counting_source* state =
        (struct dj_mem_counting_source*)_context;
    void* result = d_mem_source_allocate(&state->upstream,
                                         _bytes,
                                         _align);

    // a refused request is not reserved memory, so only success is recorded
    if (result)
    {
        d_mem_stats_on_reserve(&state->stats,
                               _bytes);
        d_mem_stats_on_acquire(&state->stats,
                               _bytes);
    }

    return result;
}

/**
 * @brief The counting source's release slot: records, then forwards.
 *
 * @param[in,out] _context  the struct dj_mem_counting_source; must not be
 *                          `NULL`.
 * @param[in]     _ptr      the block to release; may be `NULL`.
 * @param[in]     _bytes    the size it was allocated with.
 * @param[in]     _align    the alignment it was allocated with.
 */
static
void
d_internal_mem_counting_release(
    void*       _context,
    void*       _ptr,
    dj_mem_size _bytes,
    dj_mem_size _align
)
{

    if ( (!_context) ||
         (!_ptr) )
    {
        return;
    }

    struct dj_mem_counting_source* state =
        (struct dj_mem_counting_source*)_context;

    d_mem_stats_on_release(&state->stats,
                           _bytes);
    d_mem_stats_on_unreserve(&state->stats,
                             _bytes);
    d_mem_source_release(&state->upstream,
                         _ptr,
                         _bytes,
                         _align);

    return;
}

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)

/**
 * @brief The counting source's max_size slot: forwards unchanged.
 *
 * @param[in] _context  the struct dj_mem_counting_source; may be `NULL`.
 * @return the wrapped source's ceiling, or 0 when `_context` is `NULL`.
 */
static
dj_mem_size
d_internal_mem_counting_max_size(
    const void* _context
)
{

    if (!_context)
    {
        return 0;
    }

    const struct dj_mem_counting_source* state =
        (const struct dj_mem_counting_source*)_context;

    return d_mem_source_max_size(&state->upstream);
}

#endif  // D_INTERNAL_MEM_SOURCE_MAX_SIZE

// d_internal_mem_counting_vtable
//   constant: the counting source's operation table. Its reallocate slot is
// null on purpose: the emulation routes through allocate and release, which
// are the two slots that count, so a forwarded reallocate would be invisible
// to the very accounting this source exists to provide.
static const struct dj_mem_source_vtable d_internal_mem_counting_vtable =
{
    d_internal_mem_counting_allocate,
    d_internal_mem_counting_release
#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    , NULL
#endif
#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    , d_internal_mem_counting_max_size
#endif
#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    , "counting"
#endif
};

/*
d_mem_counting_source_init
  Resolves the upstream once, here, so every request that passes through
forwards to a real source without asking again.
*/
enum dj_mem_status
d_mem_counting_source_init(
    struct dj_mem_counting_source* _state,
    struct dj_mem_source           _upstream
)
{
    D_MEM_REQUIRE(_state != NULL,
                  D_MEM_ERR_NULL);

    _state->upstream = d_mem_source_resolve(&_upstream);

    d_mem_stats_clear(&_state->stats);

    return D_MEM_OK;
}

/*
d_mem_source_counting
  Starts from the unset source and takes the counting table and the state only
when the state is there, as d_mem_source_buffer does.
*/
struct dj_mem_source
d_mem_source_counting(
    struct dj_mem_counting_source* _state
)
{
    struct dj_mem_source source = d_mem_source_none();

    // a NULL state gives the unset source, not one that faults on first use
    if (_state)
    {
        source.vtable  = &d_internal_mem_counting_vtable;
        source.context = (void*)_state;
    }

    return source;
}

/*
d_mem_counting_source_stats
  A copy of the block, so the caller holds a snapshot that later requests do not
change.
*/
enum dj_mem_status
d_mem_counting_source_stats(
    const struct dj_mem_counting_source* _state,
    struct dj_mem_stats*                 _out
)
{
    D_MEM_REQUIRE(_state != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);

    *_out = _state->stats;

    return D_MEM_OK;
}

#endif  // D_INTERNAL_MEM_SOURCE_COUNTER


//==============================================================================
// 5.  SOURCE OPERATIONS
//==============================================================================

/*
d_mem_source_none
  A zeroed dj_mem_source is not an error state; it is the one every
configuration struct starts in, and d_mem_source_resolve turns it into the
configured default. This function exists so a caller can say so explicitly.
*/
struct dj_mem_source
d_mem_source_none(void)
{
    struct dj_mem_source source;

    source.vtable  = NULL;
    source.context = NULL;

    return source;
}

/*
d_mem_source_default
  Which one that is comes from D_CFG_MEM_SOURCE_DEFAULT, and it is the null
source on a build with no system heap - so a freestanding build that forgets to
configure an allocator fails at that allocator's first request, with a status
that says exhausted, rather than at link time with an undefined malloc.
*/
struct dj_mem_source
d_mem_source_default(void)
{
#if (D_INTERNAL_MEM_SOURCE_DEFAULT == D_CFG_MEM_SOURCE_DEFAULT_SYSTEM)
    return d_mem_source_system();
#elif (D_INTERNAL_MEM_SOURCE_NULL == 1)
    return d_mem_source_null();
#else
    return d_mem_source_none();
#endif
}

/*
d_mem_source_is_valid
  A source needs its operation table and the two slots every source has; the
optional slots are judged where they are used.
*/
bool
d_mem_source_is_valid(
    const struct dj_mem_source* _source
)
{
    if ( (!_source) ||
         (!_source->vtable) )
    {
        return false;
    }

    return ( (_source->vtable->allocate != NULL) &&
             (_source->vtable->release != NULL) );
}

/*
d_mem_source_resolve
  Every allocator in the subframework calls this exactly once, at init, and
stores the result - so the "is it set" question is asked one time per allocator
rather than one time per allocation.
*/
struct dj_mem_source
d_mem_source_resolve(
    const struct dj_mem_source* _source
)
{
    if (d_mem_source_is_valid(_source))
    {
        return *_source;
    }

    return d_mem_source_default();
}

/*
d_mem_source_name
  The table's name where the build keeps names and the source gives one;
"unnamed" where it does not, and "unknown" for a source that is not valid.
*/
const char*
d_mem_source_name(
    const struct dj_mem_source* _source
)
{
    if (!d_mem_source_is_valid(_source))
    {
        return "unknown";
    }

#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    if (_source->vtable->name)
    {
        return _source->vtable->name;
    }
#endif

    return "unnamed";
}

/*
d_mem_source_allocate
  Normalizes and validates the alignment here, once, so that no source has to -
which is what keeps the obligation on a caller-written source down to "hand back
N bytes at that alignment".
*/
void*
d_mem_source_allocate(
    const struct dj_mem_source* _source,
    dj_mem_size                 _bytes,
    dj_mem_size                 _align
)
{

    if ( (!d_mem_source_is_valid(_source)) ||
         (_bytes == 0) )
    {
        return NULL;
    }

    // an inadmissible alignment is refused, never rounded: a silently
    // adjusted alignment is a corruption the caller gets blamed for
    dj_mem_size align = d_mem_align_accept(_align);

    if (align == 0)
    {
        return NULL;
    }

    return _source->vtable->allocate(_source->context,
                                     _bytes,
                                     align);
}

/*
d_mem_source_allocate_ex
  Empties the output block first, so a failure leaves a block a caller may
release without testing it. The alignment is accepted before the source is
asked, so no source sees one this subframework refuses.
*/
enum dj_mem_status
d_mem_source_allocate_ex(
    const struct dj_mem_source* _source,
    dj_mem_size                 _bytes,
    dj_mem_size                 _align,
    struct dj_mem_block*        _out
)
{

    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_source != NULL,
                  D_MEM_ERR_NULL);

    *_out = d_mem_block_empty();

    if (!d_mem_source_is_valid(_source))
    {
        return D_MEM_ERR_NULL;
    }

    if (_bytes == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    dj_mem_size align = d_mem_align_accept(_align);

    if (align == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    void* result = _source->vtable->allocate(_source->context,
                                             _bytes,
                                             align);

    if (!result)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    *_out = d_mem_block_make(result,
                             _bytes);

    return D_MEM_OK;
}

/*
d_mem_source_release
  _bytes and _align MUST be the values that produced the block; see the contract
in the header. This function does not and cannot check that.
*/
void
d_mem_source_release(
    const struct dj_mem_source* _source,
    void*                       _ptr,
    dj_mem_size                 _bytes,
    dj_mem_size                 _align
)
{

    if ( (!d_mem_source_is_valid(_source)) ||
         (!_ptr) )
    {
        return;
    }

    //   NORMALIZE, not accept. This must reproduce exactly the alignment that
    // allocate passed down, and allocate normalized - so normalizing again
    // is the only way to arrive at the same number. Validation would be
    // pointless here anyway: allocate already refused every inadmissible
    // value, so a block that exists was allocated at an admissible one.
    dj_mem_size align = d_mem_align_normalize(_align);

    _source->vtable->release(_source->context,
                             _ptr,
                             _bytes,
                             align);

    return;
}

/*
d_mem_source_release_block
  Emptying is the point: a released block whose view still names its former
address is the most direct route to a use-after-free this subframework has, so
the one function that releases a view also invalidates it.
*/
void
d_mem_source_release_block(
    const struct dj_mem_source* _source,
    struct dj_mem_block*        _block,
    dj_mem_size                 _align
)
{
    if ( (!_block) ||
         (d_mem_block_is_empty(_block)) )
    {
        return;
    }

    d_mem_source_release(_source,
                         _block->ptr,
                         _block->size,
                         _align);

    _block->ptr  = NULL;
    _block->size = 0;

    return;
}

/*
d_mem_source_reallocate
  THE EMULATION IS THE POINT. A source that leaves its reallocate slot null - or
a build that removed the slot entirely - still supports resizing, because
allocate, memcpy and release compose into it. That is what lets
D_CFG_MEM_SOURCE_REALLOC be a knob about a copy rather than about a capability,
and what keeps the obligation on a caller-written source to two functions.
*/
void*
d_mem_source_reallocate(
    const struct dj_mem_source* _source,
    void*                       _ptr,
    dj_mem_size                 _old_bytes,
    dj_mem_size                 _new_bytes,
    dj_mem_size                 _align
)
{

    if (!d_mem_source_is_valid(_source))
    {
        return NULL;
    }

    dj_mem_size align  = d_mem_align_accept(_align);
    void*       result = NULL;

    if (align == 0)
    {
        return NULL;
    }

    // a resize to nothing is a release
    if (_new_bytes == 0)
    {
        d_mem_source_release(_source,
                             _ptr,
                             _old_bytes,
                             align);

        return NULL;
    }

    // a resize from nothing is an allocation
    if (!_ptr)
    {
        return d_mem_source_allocate(_source,
                                     _new_bytes,
                                     align);
    }

#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    // give the source its chance to grow in place first
    if (_source->vtable->reallocate)
    {
        result = _source->vtable->reallocate(_source->context,
                                             _ptr,
                                             _old_bytes,
                                             _new_bytes,
                                             align);

        if (result)
        {
            return result;
        }
    }
#endif

    // the emulation: allocate, copy the overlap, release the original
    result = d_mem_source_allocate(_source,
                                   _new_bytes,
                                   align);

    if (!result)
    {
        return NULL;
    }

    dj_mem_size copy_bytes = (_old_bytes < _new_bytes)
                    ? _old_bytes
                    : _new_bytes;

    if (copy_bytes > 0)
    {
        memcpy(result,
               _ptr,
               (size_t)copy_bytes);
    }

    d_mem_source_release(_source,
                         _ptr,
                         _old_bytes,
                         align);

    return result;
}

/*
d_mem_source_reallocate_ex
  A new size of 0 releases the block, as realloc's callers expect; otherwise the
work is d_mem_source_reallocate's, and the block is updated only when it
succeeds, so a failed resize leaves the caller's block as it was.
*/
enum dj_mem_status
d_mem_source_reallocate_ex(
    const struct dj_mem_source* _source,
    dj_mem_size                 _new_bytes,
    dj_mem_size                 _align,
    struct dj_mem_block*        _block
)
{

    D_MEM_REQUIRE(_block != NULL,
                  D_MEM_ERR_NULL);
    D_MEM_REQUIRE(_source != NULL,
                  D_MEM_ERR_NULL);

    if (!d_mem_source_is_valid(_source))
    {
        return D_MEM_ERR_NULL;
    }

    if (_new_bytes == 0)
    {
        d_mem_source_release_block(_source,
                                   _block,
                                   _align);

        return D_MEM_OK;
    }

    void* result = d_mem_source_reallocate(_source,
                                           _block->ptr,
                                           _block->size,
                                           _new_bytes,
                                           _align);

    if (!result)
    {
        return D_MEM_ERR_EXHAUSTED;
    }

    _block->ptr  = result;
    _block->size = _new_bytes;

    return D_MEM_OK;
}

/*
d_mem_source_max_size
  Asks the table's max_size slot where the build has it and the source fills it;
otherwise the source is unbounded and the answer is D_MEM_SIZE_MAX.
*/
dj_mem_size
d_mem_source_max_size(
    const struct dj_mem_source* _source
)
{
    if (!d_mem_source_is_valid(_source))
    {
        return 0;
    }

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    if (_source->vtable->max_size)
    {
        return _source->vtable->max_size(_source->context);
    }
#endif

    return D_MEM_SIZE_MAX;
}
