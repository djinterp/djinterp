/*******************************************************************************
* djinterp [memory]                                                 mem_source.h
*
* The byte sources of the memory subframework: the protocol every allocator
* obtains its backing storage through, and the built-in sources. A source is
* two pointers, an operation table and a context, and answers one question:
* give me N bytes aligned to A, and take them back later.
*   It is the control point. An arena and a pool differ in how they divide
* memory, never in where it comes from, because each takes a dj_mem_source. A
* caller that wants every byte from a static array passes the buffer source;
* one that wants to prove a subsystem allocates nothing passes the null
* source; one that wants to know what a subsystem costs wraps its real source
* in the counting source and reads the numbers afterwards. No allocator needs
* to know which of these happened.
*   Every source keeps four rules, and each one matters:
*   1. A release is sized and aligned: the caller hands back the byte count
*      and the alignment it was given. The system source chooses between
*      malloc and its over-aligned path by the alignment, and the buffer
*      source recognizes its most recent block by the size, so a source may
*      corrupt itself when the caller lies.
*   2. Allocating 0 bytes returns NULL and is not an error: 0 bytes is a
*      degenerate request, not a malformed one, and every caller tests the
*      result.
*   3. An alignment is a power of two within [D_MEM_ALIGN_MIN,
*      D_MEM_ALIGN_MAX], or 0 for the configured default. Anything else is
*      refused rather than rounded, since an alignment rounded without a word
*      is a corruption the caller will be blamed for.
*   4. A source is stateless or owns its state. The operation table is shared
*      and the context is the instance, so copying a dj_mem_source copies a
*      reference to the context, never the context: two copies of a buffer
*      source share one buffer, which is the intent.
*   The header is C99, C11, C17 and C23, and C++11 through C++26.
*
* HOW TO USE
* ----------
*   Include it, or memory.h. Give an allocator a source: d_mem_source_system()
* for the C library's heap, a buffer source over memory of your own, or a
* counting source over another; d_mem_source_allocate and its kin draw from it.
*
* OPTIONS
* -------
*   The source itself: an allocator draws from whichever source it is given when
* it is prepared.
*
* CONFIGURATION
* -------------
*   The D_CFG_MEM_SOURCE_* knobs of config/c/memory/cfg_mem_source.h: which
* built-in sources exist, the default source, the operation table's optional
* slots, and whether the system source uses the platform's aligned allocation.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/memory/mem_source.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PROTOCOL
    --------
    1.  The operation table
    2.  The source
2.  BUILT-IN SOURCE STATE
    ---------------------
    1.  The buffer source
    2.  The counting source
3.  SOURCE CONSTRUCTION
    -------------------
    1.  The built-in sources
4.  SOURCE OPERATIONS
    -----------------
    1.  Validity and names
    2.  Allocation
    3.  Release
    4.  Reallocation
    5.  Limits
5.  BUFFER SOURCE QUERIES
    ---------------------
    1.  The buffer's fill
6.  COUNTING SOURCE QUERIES
    -----------------------
    1.  The counts
7.  LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_MEMORY_MEM_SOURCE_H
#define DJINTERP_C_MEMORY_MEM_SOURCE_H 1

// std
#include <stddef.h>  // offsetof
// djinterp
#include "../djinterp.h"                           // framework root
#include "./mem_common.h"                          // the vocabulary
#include "../../config/c/memory/cfg_mem_source.h"  // D_INTERNAL_MEM_SOURCE_*
#include "../../config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_ASSERT_*


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  PROTOCOL
//==============================================================================

// 1.1    The operation table
//------------------------------------------------------------------------------
// dj_mem_source_vtable
//   struct: the operation table of a byte source. One instance per source
// KIND, shared by every source of that kind; the per-instance state lives in
// the context pointer beside it.
//   Three of the five slots are optional, gated by cfg_mem_source.h. An
// absent slot is not a missing capability - d_mem_source_reallocate emulates
// reallocation with allocate/copy/release, and an absent max_size reports
// "unbounded" - so a narrower protocol costs a copy or a question, never a
// behaviour.
//   NOTE FOR C++ IMPLEMENTERS: this declaration sits inside an extern "C"
// block, so these pointer types carry C language linkage. A C++ source should
// give its slot functions extern "C" linkage too. Every mainstream compiler
// accepts the mismatch; the standard does not require it to.
struct dj_mem_source_vtable
{
    // allocate
    //   returns _bytes bytes aligned to _align, or NULL. A request of zero
    // bytes returns NULL and is not an error.
    void*      (*allocate)(void*      _context,
                           dj_mem_size _bytes,
                           dj_mem_size _align);

    // release
    //   returns a block previously produced by allocate. _bytes and _align
    // MUST match the values that produced it.
    void       (*release)(void*      _context,
                          void*      _ptr,
                          dj_mem_size _bytes,
                          dj_mem_size _align);

#if (D_INTERNAL_MEM_SOURCE_REALLOC == 1)
    // reallocate
    //   grows or shrinks a block in place where it can, moving it otherwise.
    // May be NULL even when the slot exists, in which case the emulation
    // applies - so a source opts in per instance, not per build.
    void*      (*reallocate)(void*      _context,
                             void*      _ptr,
                             dj_mem_size _old_bytes,
                             dj_mem_size _new_bytes,
                             dj_mem_size _align);
#endif

#if (D_INTERNAL_MEM_SOURCE_MAX_SIZE == 1)
    // max_size
    //   the largest single request this source could satisfy. May be NULL,
    // meaning unbounded.
    dj_mem_size (*max_size)(const void* _context);
#endif

#if (D_INTERNAL_MEM_SOURCE_NAMED == 1)
    // name
    //   a stable, static name for diagnostics. May be NULL.
    const char* name;
#endif
};

// 1.2    The source
//------------------------------------------------------------------------------
// dj_mem_source
//   struct: a byte source - an operation table plus the instance state it
// operates on. Two pointers, copied by value, referring to shared state.
//   A ZEROED dj_mem_source IS THE "UNSET" SOURCE, not a broken one. Every
// configuration struct in this subframework can therefore be zero-initialised
// and still mean something sensible: d_mem_source_resolve turns an unset
// source into the configured default.
struct dj_mem_source
{
    const struct dj_mem_source_vtable* vtable;
    void*                             context;
};


//==============================================================================
// 2.  BUILT-IN SOURCE STATE
//==============================================================================

// 2.1    The buffer source
//------------------------------------------------------------------------------
#if (D_INTERNAL_MEM_SOURCE_BUFFER == 1)

// dj_mem_buffer_source
//   struct: the state of a source that vends from memory the caller already
// owns. Monotonic by construction - it has no free list, because a source
// that hands whole regions to an arena or a pool is asked for a handful of
// large blocks over its lifetime, and a free list for a handful of blocks is
// a data structure that costs more than it saves.
//   It does honour a release of the MOST RECENT block, which is the case that
// actually arises: an allocator that asks for a region, finds it cannot use
// it, and hands it straight back. That is one comparison, not a data
// structure.
struct dj_mem_buffer_source
{
    char*      base;         // the caller's buffer
    dj_mem_size capacity;     // its length in bytes
    dj_mem_size used;         // bytes handed out so far
    dj_mem_size last_offset;  // offset of the most recent block, for pop-back
    dj_mem_size last_size;    // its size, or 0 when there is no popable block
};

#endif  // D_INTERNAL_MEM_SOURCE_BUFFER

// 2.2    The counting source
//------------------------------------------------------------------------------
#if (D_INTERNAL_MEM_SOURCE_COUNTER == 1)

// dj_mem_counting_source
//   struct: the state of a source that forwards to another and accounts for
// what passes through. A DECORATOR: it is a source, it holds a source, and
// anything that takes a source takes it without knowing.
//   This is how a caller answers "what does this subsystem cost" without
// instrumenting the subsystem: wrap the source it was going to be given,
// hand it the wrapper, read the block afterwards.
struct dj_mem_counting_source
{
    struct dj_mem_source upstream;
    struct dj_mem_stats  stats;
};

#endif  // D_INTERNAL_MEM_SOURCE_COUNTER


//==============================================================================
// 3.  SOURCE CONSTRUCTION
//==============================================================================

// 3.1    The built-in sources
//------------------------------------------------------------------------------
/**
 * @brief Builds the unset source.
 *
 * @return a source with a null vtable and a null context.
 */
struct dj_mem_source
d_mem_source_none(void);

/**
 * @brief Builds the source an allocator takes when its configuration names
 *        none.
 *
 * @return the configured default source.
 */
struct dj_mem_source
d_mem_source_default(void);

#if (D_INTERNAL_MEM_SOURCE_SYSTEM == 1)
/**
 * @brief Builds the malloc-backed source.
 *
 * @return a source that draws from the C library heap. Stateless, so every copy
 *         is interchangeable and none of them owns anything.
 */
struct dj_mem_source
d_mem_source_system(void);
#endif

#if (D_INTERNAL_MEM_SOURCE_NULL == 1)
/**
 * @brief Builds the source that refuses every request.
 *
 * @return a source whose allocate always fails. Pointing an allocator at it
 *         turns "this subsystem does not allocate" from a claim into a test.
 */
struct dj_mem_source
d_mem_source_null(void);
#endif

#if (D_INTERNAL_MEM_SOURCE_BUFFER == 1)
/**
 * @brief Prepares a buffer source over memory the caller owns.
 *
 * @param[out] _state   the state block to prepare; must not be `NULL`.
 * @param[in]  _buffer  the caller's memory; must not be `NULL`.
 * @param[in]  _bytes   its length; must be non-zero.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_NULL` when a pointer argument is
 *         `NULL`, or `D_MEM_ERR_INVALID` when the length is zero.
 */
enum dj_mem_status
d_mem_buffer_source_init(
    struct dj_mem_buffer_source* _state,
    void*                        _buffer,
    dj_mem_size                  _bytes
);

/**
 * @brief Builds a source over a prepared buffer state.
 *
 * @param[in,out] _state  a state block prepared by d_mem_buffer_source_init;
 *                        may be `NULL`, in which case the unset source is
 *                        returned rather than a source that would fault on
 *                        first use.
 * @return a source that vends from the caller's buffer.
 */
struct dj_mem_source
d_mem_source_buffer(
    struct dj_mem_buffer_source* _state
);
#endif

#if (D_INTERNAL_MEM_SOURCE_COUNTER == 1)
/**
 * @brief Prepares a counting decorator over another source.
 *
 * @param[out] _state     the state block to prepare; must not be `NULL`.
 * @param[in]  _upstream  the source to wrap. An unset source is resolved to
 *                        the configured default here, so wrapping "whatever
 *                        the default is" needs no special spelling at the
 *                        call site.
 * @return `D_MEM_OK` on success, or `D_MEM_ERR_NULL` when `_state` is `NULL`.
 */
enum dj_mem_status
d_mem_counting_source_init(
    struct dj_mem_counting_source* _state,
    struct dj_mem_source           _upstream
);

/**
 * @brief Builds a source over a prepared counting state.
 *
 * @param[in,out] _state  a state block prepared by d_mem_counting_source_init;
 *                        may be `NULL`, in which case the unset source is
 *                        returned.
 * @return a source that forwards to the wrapped one and accounts for what
 *         passes.
 */
struct dj_mem_source
d_mem_source_counting(
    struct dj_mem_counting_source* _state
);
#endif


//==============================================================================
// 4.  SOURCE OPERATIONS
//==============================================================================

// 4.1    Validity and names
//------------------------------------------------------------------------------
/**
 * @brief Reports whether a source can be used.
 *
 * @param[in] _source  the source to test; may be `NULL`.
 * @return `true` if the source has a vtable with both mandatory slots filled;
 *         `false` otherwise.
 */
bool
d_mem_source_is_valid(
    const struct dj_mem_source* _source
);

/**
 * @brief Turns an unset source into the configured default and leaves any other
 *        source alone.
 *
 * @param[in] _source  the source to resolve; may be `NULL`, which is treated as
 *                     unset.
 * @return `_source` when it is usable, or the configured default when it is
 *         not.
 */
struct dj_mem_source
d_mem_source_resolve(
    const struct dj_mem_source* _source
);

/**
 * @brief Names a source, for diagnostics.
 *
 * @param[in] _source  the source to name; may be `NULL`.
 * @return a pointer to a static, null-terminated name. Never `NULL`: an unnamed
 *         or invalid source yields "unknown", so the result may be printed
 *         unchecked. When D_CFG_MEM_SOURCE_NAMED is off, every source reports
 *         "unnamed" - the slot is absent, not the function.
 */
const char*
d_mem_source_name(
    const struct dj_mem_source* _source
);

// 4.2    Allocation
//------------------------------------------------------------------------------
/**
 * @brief Requests bytes from a source.
 *
 * @param[in] _source  the source to draw from; must be valid.
 * @param[in] _bytes   the request size. Zero returns `NULL` and is not an
 *                     error.
 * @param[in] _align   the required alignment; 0 means the configured default.
 * @return a pointer to `_bytes` bytes aligned to the normalized alignment, or
 *         `NULL`.
 */
void*
d_mem_source_allocate(
    const struct dj_mem_source* _source,
    dj_mem_size                 _bytes,
    dj_mem_size                 _align
);

/**
 * @brief Requests bytes from a source, reporting why a failure failed.
 *
 * @param[in]  _source  the source to draw from; must be valid.
 * @param[in]  _bytes   the request size; must be non-zero for this form, since
 *                      a caller asking for a status wants a zero request called
 *                      out rather than silently answered with an empty block.
 * @param[in]  _align   the required alignment; 0 means the configured default.
 * @param[out] _out     receives the block on success, or the empty block on
 *                      failure; must not be `NULL`.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, `D_MEM_ERR_INVALID` when the size is
 *         zero or the alignment inadmissible, or `D_MEM_ERR_EXHAUSTED` when the
 *         source refused.
 */
enum dj_mem_status
d_mem_source_allocate_ex(
    const struct dj_mem_source* _source,
    dj_mem_size                 _bytes,
    dj_mem_size                 _align,
    struct dj_mem_block*        _out
);

// 4.3    Release
//------------------------------------------------------------------------------
/**
 * @brief Returns bytes to the source that vended them.
 *
 * @param[in] _source  the source that vended the block; must be valid.
 * @param[in] _ptr     the block; may be `NULL`, in which case nothing
 *                     happens.
 * @param[in] _bytes   the size the block was allocated with.
 * @param[in] _align   the alignment the block was allocated with.
 */
void
d_mem_source_release(
    const struct dj_mem_source* _source,
    void*                       _ptr,
    dj_mem_size                 _bytes,
    dj_mem_size                 _align
);

/**
 * @brief Returns a block view to the source that vended it, and empties the
 *        view.
 *
 * @param[in]     _source  the source that vended the block; must be valid.
 * @param[in,out] _block   the view to release and empty; may be `NULL`.
 * @param[in]     _align   the alignment the block was allocated with.
 */
void
d_mem_source_release_block(
    const struct dj_mem_source* _source,
    struct dj_mem_block*        _block,
    dj_mem_size                 _align
);

// 4.4    Reallocation
//------------------------------------------------------------------------------
/**
 * @brief Resizes a block, in place where the source can and by copying where it
 *        cannot.
 *
 * @param[in] _source     the source that vended the block; must be valid.
 * @param[in] _ptr        the block to resize; `NULL` means allocate.
 * @param[in] _old_bytes  its current size.
 * @param[in] _new_bytes  the requested size; zero releases and returns
 *                        `NULL`.
 * @param[in] _align      the alignment the block was allocated with.
 * @return a pointer to the resized block, or `NULL` on failure. ON FAILURE THE
 *         ORIGINAL BLOCK IS UNTOUCHED and remains the caller's to release.
 */
void*
d_mem_source_reallocate(
    const struct dj_mem_source* _source,
    void*                       _ptr,
    dj_mem_size                 _old_bytes,
    dj_mem_size                 _new_bytes,
    dj_mem_size                 _align
);

/**
 * @brief Resizes a block view in place, reporting why a failure failed and
 *        leaving the view untouched when it does.
 *
 * @param[in]     _source     the source that vended the block; must be valid.
 * @param[in]     _new_bytes  the requested size; zero releases the block and
 *                            empties the view.
 * @param[in]     _align      the alignment the block was allocated with.
 * @param[in,out] _block      the view to resize; must not be `NULL`. Updated
 *                            only on success.
 * @return `D_MEM_OK`, `D_MEM_ERR_NULL`, `D_MEM_ERR_INVALID`, or
 *         `D_MEM_ERR_EXHAUSTED`.
 */
enum dj_mem_status
d_mem_source_reallocate_ex(
    const struct dj_mem_source* _source,
    dj_mem_size                 _new_bytes,
    dj_mem_size                 _align,
    struct dj_mem_block*        _block
);

// 4.5    Limits
//------------------------------------------------------------------------------
/**
 * @brief Reports the largest single request a source could satisfy.
 *
 * @param[in] _source  the source to ask; may be `NULL`.
 * @return the source's ceiling, or `D_MEM_SIZE_MAX` when it declares none. An
 *         invalid source reports 0, which is honest: it can satisfy nothing.
 */
dj_mem_size
d_mem_source_max_size(
    const struct dj_mem_source* _source
);


//==============================================================================
// 5.  BUFFER SOURCE QUERIES
//==============================================================================

// 5.1    The buffer's fill
//------------------------------------------------------------------------------
#if (D_INTERNAL_MEM_SOURCE_BUFFER == 1)
/**
 * @brief Reports how many bytes of a buffer source have been handed out.
 *
 * @param[in] _state  the state block to read; may be `NULL`.
 * @return the bytes consumed, including alignment padding, or 0 when `_state`
 *         is `NULL`.
 */
dj_mem_size
d_mem_buffer_source_used(
    const struct dj_mem_buffer_source* _state
);

/**
 * @brief Reports how many bytes of a buffer source are still unclaimed.
 *
 * @param[in] _state  the state block to read; may be `NULL`.
 * @return the bytes remaining, ignoring the alignment padding a future request
 *         may need, or 0 when `_state` is `NULL`.
 */
dj_mem_size
d_mem_buffer_source_remaining(
    const struct dj_mem_buffer_source* _state
);

/**
 * @brief Reclaims every byte of a buffer source at once.
 *
 * @param[in,out] _state  the state block to reset; may be `NULL`.
 */
void
d_mem_buffer_source_reset(
    struct dj_mem_buffer_source* _state
);
#endif


//==============================================================================
// 6.  COUNTING SOURCE QUERIES
//==============================================================================

// 6.1    The counts
//------------------------------------------------------------------------------
#if (D_INTERNAL_MEM_SOURCE_COUNTER == 1)
/**
 * @brief Copies out a counting source's accounting block.
 *
 * @param[in]  _state  the state block to read; must not be `NULL`.
 * @param[out] _out    receives a copy of the accounting block; must not be
 *                     `NULL`.
 * @return `D_MEM_OK` on success, or `D_MEM_ERR_NULL` when either pointer is
 *         `NULL`.
 */
enum dj_mem_status
d_mem_counting_source_stats(
    const struct dj_mem_counting_source* _state,
    struct dj_mem_stats*                 _out
);
#endif


//==============================================================================
// 7.  LAYOUT ASSERTIONS
//==============================================================================

#if (D_INTERNAL_MEM_ASSERT_LAYOUT == 1)

D_STATIC_ASSERT(offsetof(struct dj_mem_source, vtable) == 0,
                "dj_mem_source.vtable must lead the struct");

D_STATIC_ASSERT(sizeof(struct dj_mem_source) ==
                    (2 * sizeof(void*)),
                "dj_mem_source must be exactly two pointers");

D_STATIC_ASSERT(offsetof(struct dj_mem_source_vtable, allocate) == 0,
                "dj_mem_source_vtable.allocate must lead the vtable");

#endif  // D_INTERNAL_MEM_ASSERT_LAYOUT

#if (D_INTERNAL_MEM_ASSERT_SIZES == 1) && (D_INTERNAL_MEM_SOURCE_BUFFER == 1)

D_STATIC_ASSERT(sizeof(struct dj_mem_buffer_source) == 40,
                "dj_mem_buffer_source layout drift (LP64, native counter)");

#endif  // D_INTERNAL_MEM_ASSERT_SIZES

D_EXTERN_C_END


#endif  // DJINTERP_C_MEMORY_MEM_SOURCE_H
