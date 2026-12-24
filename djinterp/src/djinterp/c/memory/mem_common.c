/*******************************************************************************
* djinterp [memory]                                                 mem_common.c
*
* The out-of-line half of mem_common.h: block views, checked arithmetic, slot
* geometry, accounting, the hardening fills and the status names. It also
* declares the header's inline kernels again, so that the compiled C library
* holds exactly one external definition of each (none under
* D_CFG_MEM_HEADER_ONLY).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/c/memory/mem_common.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#include "../../../../inc/djinterp/c/memory/mem_common.h"  // corresponding header
// std
#include <stddef.h>  // ptrdiff_t, size_t
#include <string.h>  // memset
// djinterp
#include "../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../inc/djinterp/config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_*
// re_std
#include "../../../../inc/re_std/c/cstdint/dstdint.h"  // uintptr_t


//==============================================================================
// 1.  THE KERNELS, OUT OF LINE
//==============================================================================
// the kernels in mem_common.h are inline with their bodies in the header, so a
// C++ translation unit and a C caller that inlines them use them directly.
// Under C99's inline rules that emits no external definition, which a call
// the compiler does not inline (at -O0) or a taken address still needs, so
// exactly one translation unit declares each of them again with `extern
// inline`, and this is that unit. Under D_CFG_MEM_HEADER_ONLY the kernels are
// static inline, every translation unit has its own copy, and a declaration
// here would emit a second, unused one; hence the guard.

#if (D_INTERNAL_MEM_HEADER_ONLY == 0)

D_MEM_EXTERN_INLINE bool
d_mem_is_pow2(
    dj_mem_size _value
);

D_MEM_EXTERN_INLINE dj_mem_size
d_mem_align_normalize(
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE bool
d_mem_align_is_valid(
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE dj_mem_size
d_mem_align_accept(
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE dj_mem_size
d_mem_align_up(
    dj_mem_size _value,
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE dj_mem_size
d_mem_align_padding(
    dj_mem_size _value,
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE bool
d_mem_align_would_overflow(
    dj_mem_size _value,
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE bool
d_mem_is_aligned(
    const void* _ptr,
    dj_mem_size _align
);

D_MEM_EXTERN_INLINE bool
d_mem_add_would_overflow(
    dj_mem_size _a,
    dj_mem_size _b
);

D_MEM_EXTERN_INLINE bool
d_mem_mul_would_overflow(
    dj_mem_size _a,
    dj_mem_size _b
);

D_MEM_EXTERN_INLINE dj_mem_size
d_mem_redzone_lead(
    dj_mem_size _align
);

#endif  // D_INTERNAL_MEM_HEADER_ONLY


//==============================================================================
// 2.  THE BLOCK VIEW
//==============================================================================

/*
d_mem_block_make
  Starts from the empty block and takes the range only when its base is not
NULL, so a NULL base with a size claimed for it still gives the one empty block.
*/
struct dj_mem_block
d_mem_block_make(
    void*       _ptr,
    dj_mem_size _size
)
{
    struct dj_mem_block block = d_mem_block_empty();

    // a null base is the empty block whatever size was claimed for it
    if (_ptr)
    {
        block.ptr  = _ptr;
        block.size = _size;
    }

    return block;
}

/*
d_mem_block_empty
  Written field by field rather than as a compound literal, which C++ lacks, so
both faces build it the same way.
*/
struct dj_mem_block
d_mem_block_empty(void)
{
    struct dj_mem_block block;

    block.ptr  = NULL;
    block.size = 0;

    return block;
}

/*
d_mem_block_is_empty
  A NULL block is empty, so a caller may test a block it was never given.
*/
bool
d_mem_block_is_empty(
    const struct dj_mem_block* _block
)
{
    if (!_block)
    {
        return true;
    }

    return ( (!_block->ptr) ||
             (_block->size == 0) );
}

/*
d_mem_block_end
  Measured from a char pointer, since arithmetic on void* is an extension; an
empty block has no end to give.
*/
void*
d_mem_block_end(
    const struct dj_mem_block* _block
)
{
    if (d_mem_block_is_empty(_block))
    {
        return NULL;
    }

    return (void*)((char*)_block->ptr + _block->size);
}

/*
d_mem_block_contains
  Compares pointers that need not be part of one array object, which the
standard leaves unspecified. Every allocator of the subframework needs the
question answered anyway, so it is answered once, here, through uintptr_t,
whose ordering the implementation's address mapping defines rather than the
language.
*/
bool
d_mem_block_contains(
    const struct dj_mem_block* _block,
    const void*                _ptr
)
{

    if ( (d_mem_block_is_empty(_block)) ||
         (!_ptr) )
    {
        return false;
    }

    uintptr_t begin  = (uintptr_t)_block->ptr;
    uintptr_t end    = begin + (uintptr_t)_block->size;
    uintptr_t target = (uintptr_t)_ptr;

    return ( (target >= begin) &&
             (target < end) );
}


//==============================================================================
// 3.  CHECKED ARITHMETIC
//==============================================================================

/*
d_mem_align_up_checked
  This is the routine every module calls on a caller-supplied magnitude. The
unchecked d_mem_align_up exists for the internal cases where the magnitude is a
compile-time-bounded slot or header size and the comparison would be dead.
*/
enum dj_mem_status
d_mem_align_up_checked(
    dj_mem_size  _value,
    dj_mem_size  _align,
    dj_mem_size* _out
)
{

    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);

    dj_mem_size align = d_mem_align_accept(_align);

    // reject an alignment no allocator in this subframework will honour
    if (align == 0)
    {
        return D_MEM_ERR_INVALID;
    }

    // the rounded value must still be representable
    if (d_mem_align_would_overflow(_value,
                                   align))
    {
        return D_MEM_ERR_OVERFLOW;
    }

    *_out = d_mem_align_up(_value,
                           align);

    return D_MEM_OK;
}

/*
d_mem_add_checked
  d_mem_add_would_overflow answers first, so the sum is never formed when it
would wrap.
*/
enum dj_mem_status
d_mem_add_checked(
    dj_mem_size  _a,
    dj_mem_size  _b,
    dj_mem_size* _out
)
{
    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);

    if (d_mem_add_would_overflow(_a,
                                 _b))
    {
        return D_MEM_ERR_OVERFLOW;
    }

    *_out = (dj_mem_size)(_a + _b);

    return D_MEM_OK;
}

/*
d_mem_mul_checked
  d_mem_mul_would_overflow answers first, dividing rather than multiplying, so
the product is never formed when it would wrap.
*/
enum dj_mem_status
d_mem_mul_checked(
    dj_mem_size  _a,
    dj_mem_size  _b,
    dj_mem_size* _out
)
{
    D_MEM_REQUIRE(_out != NULL,
                  D_MEM_ERR_NULL);

    if (d_mem_mul_would_overflow(_a,
                                 _b))
    {
        return D_MEM_ERR_OVERFLOW;
    }

    *_out = (dj_mem_size)(_a * _b);

    return D_MEM_OK;
}


//==============================================================================
// 4.  SLOT GEOMETRY
//==============================================================================

/*
d_mem_slot_align
  When the slot will hold an intrusive link while unused, it must also satisfy
that link's alignment, which is why slot geometry is a computation rather than
a copy of the caller's request.
  The link's alignment is a parameter rather than a flag, because the link is
not always a pointer: a pool threading its free list by 32-bit index needs
four-byte alignment where one threading it by pointer needs eight, and the
difference is the pool's minimum slot size. Pass D_MEM_LINK_ALIGN for a pointer
link, or 0 for no link at all.
*/
dj_mem_size
d_mem_slot_align(
    dj_mem_size _align,
    dj_mem_size _link_align
)
{

    dj_mem_size align = d_mem_align_accept(_align);

    if (align == 0)
    {
        return 0;
    }

    // a slot that stores a link while free must satisfy the link's alignment
    if (align < _link_align)
    {
        align = _link_align;
    }

    return align;
}

/*
d_mem_slot_size
  The object, then its guard bands, then room for the free list's link, then the
rounding to the slot alignment; each addition is checked before it is made, and
any that would wrap gives 0.
*/
dj_mem_size
d_mem_slot_size(
    dj_mem_size _object_size,
    dj_mem_size _slot_align,
    dj_mem_size _link_size
)
{

    if ( (_object_size == 0) ||
         (!d_mem_align_is_valid(_slot_align)) )
    {
        return 0;
    }

    dj_mem_size size = _object_size;

    // guard bands sit on both sides of the payload, but not at one width:
    // the leading one is rounded up to the slot alignment, so the payload
    // after it stays aligned. That is why this is d_mem_redzone_lead plus
    // D_MEM_REDZONE_BYTES rather than D_MEM_REDZONE_TOTAL; getting it wrong
    // once put the leading band on top of the preceding block's header
    if (D_MEM_REDZONE_BYTES != 0)
    {
        dj_mem_size guards = (dj_mem_size)(d_mem_redzone_lead(_slot_align) +
                                           D_MEM_REDZONE_BYTES);

        if (d_mem_add_would_overflow(size,
                                     guards))
        {
            return 0;
        }

        size = (dj_mem_size)(size + guards);
    }

    // a slot that stores a link while free must be wide enough to hold one
    if (size < _link_size)
    {
        size = _link_size;
    }

    // the stride must keep every slot after the first correctly aligned
    if (d_mem_align_would_overflow(size,
                                   _slot_align))
    {
        return 0;
    }

    return d_mem_align_up(size,
                          _slot_align);
}


//==============================================================================
// 5.  ACCOUNTING
//==============================================================================

/*
d_mem_stats_clear
  One memset, so a field added to the block later is cleared without a change
here.
*/
void
d_mem_stats_clear(
    struct dj_mem_stats* _stats
)
{
    if (_stats)
    {
        memset(_stats,
               0,
               sizeof(struct dj_mem_stats));
    }

    return;
}

/*
d_mem_stats_on_reserve
  Counts the bytes and the request: each reserve is one call on the upstream
source.
*/
void
d_mem_stats_on_reserve(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
)
{
    if (_stats)
    {
        _stats->bytes_reserved =
            (dj_mem_size)(_stats->bytes_reserved + _bytes);
        _stats->upstream_count =
            (dj_mem_size)(_stats->upstream_count + 1);
    }

    return;
}

/*
d_mem_stats_on_unreserve
  Clamps at 0 rather than wrapping: an under-count is a wrong number, but a
count that wrapped is a wrong number that looks like a leak.
*/
void
d_mem_stats_on_unreserve(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
)
{
    if (_stats)
    {
        // clamp rather than wrap: an under-count is a wrong number, an
        // under-flowed count is a wrong number that looks like a leak
        if (_stats->bytes_reserved >= _bytes)
        {
            _stats->bytes_reserved =
                (dj_mem_size)(_stats->bytes_reserved - _bytes);
        }
        else
        {
            _stats->bytes_reserved = 0;
        }
    }

    return;
}

/*
d_mem_stats_on_acquire
  The running totals always; the high-water marks only under
D_CFG_MEM_STATS_PEAK, since they cost a compare and a store on every allocation.
*/
void
d_mem_stats_on_acquire(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
)
{
    if (_stats)
    {
        _stats->bytes_committed =
            (dj_mem_size)(_stats->bytes_committed + _bytes);
        _stats->bytes_live =
            (dj_mem_size)(_stats->bytes_live + _bytes);
        _stats->acquire_count =
            (dj_mem_size)(_stats->acquire_count + 1);

#if (D_INTERNAL_MEM_STATS_PEAK == 1)
        // high-water marks: a compare and a conditional store, which is why
        // they are gated separately from the running totals above
        if (_stats->bytes_live > _stats->peak_bytes_live)
        {
            _stats->peak_bytes_live = _stats->bytes_live;
        }

        if ((_stats->acquire_count - _stats->release_count) >
            _stats->peak_live_count)
        {
            _stats->peak_live_count =
                (dj_mem_size)(_stats->acquire_count - _stats->release_count);
        }
#endif
    }

    return;
}

/*
d_mem_stats_on_release
  Clamps at 0, as d_mem_stats_on_unreserve does, and counts the release.
*/
void
d_mem_stats_on_release(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
)
{
    if (_stats)
    {
        // clamp rather than wrap, for the reason given in on_unreserve
        if (_stats->bytes_live >= _bytes)
        {
            _stats->bytes_live =
                (dj_mem_size)(_stats->bytes_live - _bytes);
        }
        else
        {
            _stats->bytes_live = 0;
        }

        _stats->release_count =
            (dj_mem_size)(_stats->release_count + 1);
    }

    return;
}

/*
d_mem_stats_on_reset
  Every acquire counts as released, so the live count, acquires less releases,
is 0 as well as the live bytes, and the reserved bytes stay.
*/
void
d_mem_stats_on_reset(
    struct dj_mem_stats* _stats
)
{
    if (_stats)
    {
        _stats->bytes_live    = 0;
        _stats->release_count = _stats->acquire_count;
    }

    return;
}

/*
d_mem_stats_utilization
  Computed in double, and clamped at 1.0, so a count that drifted cannot give a
ratio above one.
*/
double
d_mem_stats_utilization(
    const struct dj_mem_stats* _stats
)
{

    if ( (!_stats) ||
         (_stats->bytes_reserved == 0) )
    {
        return 0.0;
    }

    double live     = (double)_stats->bytes_live;
    double reserved = (double)_stats->bytes_reserved;

    if (live >= reserved)
    {
        return 1.0;
    }

    return (live / reserved);
}


//==============================================================================
// 6.  HARDENING
//==============================================================================

/*
d_mem_poison
  A memset under D_CFG_MEM_POISON_ALLOC; with it off, the body names its
parameters and does nothing.
*/
void
d_mem_poison(
    void*       _ptr,
    dj_mem_size _size
)
{
#if (D_INTERNAL_MEM_POISON_ALLOC == 1)
    if ( (_ptr) &&
         (_size > 0) )
    {
        memset(_ptr,
               D_MEM_POISON_ALLOC,
               (size_t)_size);
    }
#else
    D_MEM_UNUSED(_ptr);
    D_MEM_UNUSED(_size);
#endif

    return;
}

/*
d_mem_poison_free
  A memset under the release poison knob; with it off, the body names its
parameters and does nothing.
*/
void
d_mem_poison_free(
    void*       _ptr,
    dj_mem_size _size
)
{
#if (D_INTERNAL_MEM_POISON_FREE == 1)
    if ( (_ptr) &&
         (_size > 0) )
    {
        memset(_ptr,
               D_MEM_POISON_FREE,
               (size_t)_size);
    }
#else
    D_MEM_UNUSED(_ptr);
    D_MEM_UNUSED(_size);
#endif

    return;
}

/*
d_mem_zero
  A memset; a NULL range or an empty one is left alone.
*/
void
d_mem_zero(
    void*       _ptr,
    dj_mem_size _size
)
{
    if ( (_ptr) &&
         (_size > 0) )
    {
        memset(_ptr,
               0,
               (size_t)_size);
    }

    return;
}

/*
d_mem_prepare
  The two are resolved against each other in cfg_mem_common.h rather than here,
so this function has one branch per configuration and every allocator in the
subframework calls exactly one routine on its vend path.
*/
void
d_mem_prepare(
    void*       _ptr,
    dj_mem_size _size
)
{
#if (D_INTERNAL_MEM_ZERO == 1)
    d_mem_zero(_ptr,
               _size);
#elif (D_INTERNAL_MEM_POISON_ALLOC == 1)
    d_mem_poison(_ptr,
                 _size);
#else
    D_MEM_UNUSED(_ptr);
    D_MEM_UNUSED(_size);
#endif

    return;
}

/*
d_mem_redzone_write
  Compiles to nothing when redzones are off.
*/
void
d_mem_redzone_write(
    void*       _payload,
    dj_mem_size _payload_size
)
{
#if (D_INTERNAL_MEM_REDZONE == 1)

    if (!_payload)
    {
        return;
    }

    char* base = (char*)_payload;

    memset(base - (size_t)D_MEM_REDZONE_BYTES,
           D_MEM_REDZONE_FILL,
           (size_t)D_MEM_REDZONE_BYTES);
    memset(base + (size_t)_payload_size,
           D_MEM_REDZONE_FILL,
           (size_t)D_MEM_REDZONE_BYTES);
#else
    D_MEM_UNUSED(_payload);
    D_MEM_UNUSED(_payload_size);
#endif

    return;
}

/*
d_mem_redzone_verify
  Reads the leading band backwards from the payload and the trailing band
forwards from its end, a byte at a time, and stops at the first byte that is not
the fill. With guard bands off there is nothing to check, so it answers true.
*/
bool
d_mem_redzone_verify(
    const void* _payload,
    dj_mem_size _payload_size
)
{
#if (D_INTERNAL_MEM_REDZONE == 1)
    const unsigned char* base  = (const unsigned char*)_payload;
    dj_mem_size          index = 0;

    if (!_payload)
    {
        return true;
    }

    // the band that precedes the payload catches an under-run
    for (index = 0; index < D_MEM_REDZONE_BYTES; ++index)
    {
        if (base[-(ptrdiff_t)(index + 1)] !=
            (unsigned char)D_MEM_REDZONE_FILL)
        {
            return false;
        }
    }

    // the band that follows it catches the far more common over-run
    for (index = 0; index < D_MEM_REDZONE_BYTES; ++index)
    {
        if (base[(size_t)_payload_size + (size_t)index] !=
            (unsigned char)D_MEM_REDZONE_FILL)
        {
            return false;
        }
    }

    return true;
#else
    D_MEM_UNUSED(_payload);
    D_MEM_UNUSED(_payload_size);

    return true;
#endif
}


//==============================================================================
// 7.  DIAGNOSTICS
//==============================================================================

/*
d_mem_status_string
  The strings are stable and are part of the reporting contract: a differential
test that diffs two text streams compares these, so changing one is a wire-
format change and not a cosmetic edit.
*/
const char*
d_mem_status_string(
    enum dj_mem_status _status
)
{
    switch (_status)
    {
        case D_MEM_OK:              return "ok";
        case D_MEM_ERR_NULL:        return "null-argument";
        case D_MEM_ERR_INVALID:     return "invalid-argument";
        case D_MEM_ERR_OVERFLOW:    return "size-overflow";
        case D_MEM_ERR_EXHAUSTED:   return "exhausted";
        case D_MEM_ERR_UNSUPPORTED: return "unsupported";
        case D_MEM_ERR_FOREIGN:     return "foreign-pointer";
        case D_MEM_ERR_STALE:       return "stale-handle";
        case D_MEM_ERR_CORRUPT:     return "corrupt";
        case D_MEM_ERR_RELEASED:    return "already-released";
        default:                    break;
    }

    return "unknown";
}

/*
d_mem_status_is_ok
  A function rather than a comparison at the caller, so the C++ face and the
tests have one name for success.
*/
bool
d_mem_status_is_ok(
    enum dj_mem_status _status
)
{
    return (_status == D_MEM_OK);
}
