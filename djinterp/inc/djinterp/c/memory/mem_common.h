/*******************************************************************************
* djinterp [memory]                                                 mem_common.h
*
* The memory subframework's vocabulary, the shared C core that both languages
* compile: the counter type every allocator counts in, the status set every
* fallible operation reports through, the byte-block view every allocator hands
* back, the alignment arithmetic every allocator rounds with, the accounting
* block an allocator may embed, and the hardening that turns a corrupt access
* into a recognizable one (poison and guard bands).
*   Nothing here allocates. This header owns no storage and calls no upstream:
* it is the alphabet mem_source.h, arena.h and pool.h are written in, and it is
* a _common because without it the arena and the pool would each grow a private
* copy of the same rounding and the same overflow guard. It depends on neither
* the C++ face nor an allocator, compiles at the C99 floor, and needs nothing
* of a freestanding build but <string.h>, for the poison and zero fills, which
* their knobs can turn off.
*   The arithmetic is shared rather than written out where it is needed,
* because alignment rounding is three tokens and goes wrong in one particular
* way often enough to be worth naming: (n + a - 1) & ~(a - 1) wraps without a
* sound when n is within a - 1 of the maximum, and the wrapped result is a
* smaller number, so the caller allocates less than it asked for and the bug
* surfaces as corruption somewhere else. d_mem_align_up_checked is the same
* expression with the one comparison that makes the failure reportable, and
* every module of the subframework rounds through it.
*   The header is C99, C11, C17 and C23, and C++11 through C++26.
*
* HOW TO USE
* ----------
*   Include memory.h, or an allocator's header (arena.h, pool.h, mem_source.h):
* each includes this one. Include it alone for the vocabulary: dj_mem_size, enum
* dj_mem_status, struct dj_mem_block, and the alignment and overflow helpers.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The D_CFG_MEM_* knobs of config/c/memory/cfg_mem_common.h: the counter's
* width, the alignments, accounting and its peak, poisoning, zeroing and guard
* bands, how a malformed call is met, where the kernels are emitted, and the
* layout assertions.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/memory/mem_common.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PORTABILITY LAYER
    -----------------
    1.  Kernel qualifiers
    2.  Aggregate construction
2.  COUNTER TYPE
    ------------
    1.  The counter
    2.  Alignment constants
3.  STATUS
    ------
    1.  The status set
4.  BLOCK VIEW
    ----------
    1.  The block
5.  ALIGNMENT AND OVERFLOW ARITHMETIC
    ---------------------------------
    1.  Alignment
    2.  Rounding
    3.  Overflow guards
6.  ACCOUNTING
    ----------
    1.  The accounting block
7.  HARDENING
    ---------
    1.  Fill bytes and guard bands
8.  ARGUMENT POLICY
    ---------------
    1.  Guards
9.  OPERATIONS
    ----------
    1.  The block view
    2.  Checked arithmetic
    3.  Slot geometry
    4.  Accounting
    5.  Hardening
    6.  Diagnostics
10. LAYOUT ASSERTIONS
    -----------------
*/

#ifndef DJINTERP_C_MEMORY_MEM_COMMON_H
#define DJINTERP_C_MEMORY_MEM_COMMON_H 1

// std
#include <stddef.h>  // size_t, offsetof
// djinterp
#include "../djinterp.h"                           // framework root
#include "../../config/c/memory/cfg_mem_common.h"  // D_INTERNAL_MEM_*
#include "../../env/env.h"                         // D_ENV_PP_*
// re_std
#include "../../../re_std/c/cstdint/dstdint.h"  // uint32_t, uint64_t,
                                                // uintptr_t, UINT32_MAX,
                                                // UINT64_MAX, SIZE_MAX
#ifdef __cplusplus
#   include "../djinterp_cpp.h"               // D_CONSTEXPR_INLINE
#endif  // __cplusplus


//==============================================================================
// 1.  PORTABILITY LAYER
//==============================================================================
// the macros that let one body serve both languages: each kernel is written
// once and takes the qualifiers its language wants. D_MEM_FN marks arithmetic
// that is valid in a constant expression, so the C++ face can fold at
// translation time a slot geometry that C computes at run time: the same
// function, evaluated earlier. Every D_MEM_FN body is therefore a single
// return statement, as C++11's constexpr requires, which is why these bodies
// are terser than the guide would otherwise ask. D_MEM_FN_HOT marks a body
// that touches memory (poison fills, guard-band checks, accounting), so it can
// never be constexpr, but is small enough that a call would cost more than the
// body.
//   D_CFG_MEM_HEADER_ONLY (cfg_mem_common.h, section 7) chooses how C links
// them. At 0, the default, the kernels are inline: their bodies live here, and
// mem_common.c emits each one out of line through D_MEM_EXTERN_INLINE, so a
// call the compiler does not inline and a taken address both resolve; build
// and link the memory .c files. At 1, the kernels are static inline: every
// translation unit has its own copy, and no .c file is needed for them. The
// arena's and the pool's own operations live in their .c files either way;
// the knob governs the header's kernels alone.

// 1.1    Kernel qualifiers
//------------------------------------------------------------------------------
// D_INTERNAL_MEM_INLINE_KW
//   macro (internal): the C spelling of `inline`. MSVC's C front-end accepts
// `__inline` in every mode it supports, where bare `inline` was a C++-only
// keyword there until recently; GCC and Clang accept `inline` under -std=c99
// with no diagnostic.
#ifndef D_INTERNAL_MEM_INLINE_KW
#   if defined(D_ENV_COMPILER_MSVC) && !defined(__cplusplus)
#       define D_INTERNAL_MEM_INLINE_KW __inline
#   else
#       define D_INTERNAL_MEM_INLINE_KW inline
#   endif
#endif  // D_INTERNAL_MEM_INLINE_KW

// D_MEM_FN
//   macro: the qualifiers of a kernel valid in a constant expression:
// D_CONSTEXPR_INLINE in C++, and in C `inline`, or `static inline` when the
// kernels are header-only.
#if defined(__cplusplus)
#   define D_MEM_FN                 D_CONSTEXPR_INLINE
#elif (D_INTERNAL_MEM_HEADER_ONLY == 1)
#   define D_MEM_FN                 static D_INTERNAL_MEM_INLINE_KW
#else
#   define D_MEM_FN                 D_INTERNAL_MEM_INLINE_KW
#endif

// D_MEM_FN_HOT
//   macro: the qualifiers of a kernel that touches memory: `inline` in C++,
// and in C `inline`, or `static inline` when the kernels are header-only.
#if defined(__cplusplus)
#   define D_MEM_FN_HOT             inline
#elif (D_INTERNAL_MEM_HEADER_ONLY == 1)
#   define D_MEM_FN_HOT             static D_INTERNAL_MEM_INLINE_KW
#else
#   define D_MEM_FN_HOT             D_INTERNAL_MEM_INLINE_KW
#endif

// D_MEM_EXTERN_INLINE
//   macro: the qualifiers mem_common.c gives a kernel's one out-of-line
// definition: `extern inline` in C, which emits it; `inline` in C++, and
// `static inline` when the kernels are header-only, which emit nothing more.
#if defined(__cplusplus)
#   define D_MEM_EXTERN_INLINE      inline
#elif (D_INTERNAL_MEM_HEADER_ONLY == 1)
#   define D_MEM_EXTERN_INLINE      static D_INTERNAL_MEM_INLINE_KW
#else
#   define D_MEM_EXTERN_INLINE      extern D_INTERNAL_MEM_INLINE_KW
#endif

// 1.2    Aggregate construction
//------------------------------------------------------------------------------
// D_MEM_LITERAL
//   macro: an aggregate of type T from its members: T{ ... } in C++, and a
// C99 compound literal, (struct T){ ... }, in C. Defined only where the
// preprocessor has variadic macros.
#if D_ENV_PP_HAS_VARIADIC_MACROS
D_ENV_PP_VARIADIC_QUIET_BEGIN
#   if defined(__cplusplus)
#       define D_MEM_LITERAL(T, ...)  T{ __VA_ARGS__ }
#   else
#       define D_MEM_LITERAL(T, ...)  (struct T){ __VA_ARGS__ }
#   endif
D_ENV_PP_VARIADIC_QUIET_END
#endif  // D_ENV_PP_HAS_VARIADIC_MACROS

D_EXTERN_C_BEGIN


//==============================================================================
// 2.  COUNTER TYPE
//==============================================================================

// 2.1    The counter
//------------------------------------------------------------------------------
// D_INTERNAL_MEM_SIZE_TYPE
//   macro (internal): the unsigned type dj_mem_size names, of the width
// D_CFG_MEM_SIZE_BITS chooses.
#if (D_INTERNAL_MEM_SIZE_BITS == 32)
#   define D_INTERNAL_MEM_SIZE_TYPE uint32_t
#elif (D_INTERNAL_MEM_SIZE_BITS == 64)
#   define D_INTERNAL_MEM_SIZE_TYPE uint64_t
#else
#   define D_INTERNAL_MEM_SIZE_TYPE size_t
#endif

// dj_mem_size
//   type: the one unsigned counter every allocator in this subframework
// counts bytes, slots and capacities in. Its width is chosen by
// D_CFG_MEM_SIZE_BITS, because it appears five to seven times per allocator
// struct and is therefore the largest single lever on how much an allocator
// costs to carry. Native, the default, tracks size_t and can address whatever
// the platform can; 32 halves every counter on LP64 at the cost of capping one
// allocator at 4 GiB.
//   The type is part of the layout: two translation units compiled with
// different D_CFG_MEM_SIZE_BITS may not share an allocator, and the layout
// assertions of section 10 turn that into a compile error rather than a
// silent disagreement about where a field lives.
typedef D_INTERNAL_MEM_SIZE_TYPE dj_mem_size;

// D_MEM_SIZE_MAX
//   constant: the largest value a dj_mem_size holds.
#if (D_INTERNAL_MEM_SIZE_BITS == 32)
#   define D_MEM_SIZE_MAX           ((dj_mem_size)UINT32_MAX)
#elif (D_INTERNAL_MEM_SIZE_BITS == 64)
#   define D_MEM_SIZE_MAX           ((dj_mem_size)UINT64_MAX)
#else
#   define D_MEM_SIZE_MAX           ((dj_mem_size)SIZE_MAX)
#endif

// 2.2    Alignment constants
//------------------------------------------------------------------------------
// dj_mem_max_align
//   union: the widest-aligned set of fundamental types. Exists so that
// D_MEM_MAX_ALIGN can be computed at the C99 floor, where _Alignof does not
// exist and <stddef.h> is not required to define max_align_t.
union dj_mem_max_align
{
    long double         ld;
    void*               ptr;
    void              (*fn)(void);
    long                l;
    dj_mem_size          sz;
};

// dj_mem_align_probe
//   struct: the offsetof vehicle for D_MEM_MAX_ALIGN. A named struct rather
// than an anonymous one inside offsetof, because that spelling is a GNU
// extension in C and ill-formed in C++, and this header is compiled by both.
struct dj_mem_align_probe
{
    char                  pad;
    union dj_mem_max_align value;
};

// D_MEM_MAX_ALIGN
//   constant: the platform's strictest fundamental alignment. Derived by
// offsetof rather than alignof so that the value is identical at every
// language level this framework supports.
#define D_MEM_MAX_ALIGN                                                       \
    ((dj_mem_size)offsetof(struct dj_mem_align_probe, value))

// D_MEM_ALIGN_DEFAULT
//   constant: the alignment applied when a caller passes 0. Resolves the
// configured default, whose 0 means "whatever the platform demands of an
// allocation of unknown type" - the only safe answer, and the reason 0 is
// what D_CFG_MEM_DEFAULT_ALIGN ships as.
#if (D_INTERNAL_MEM_DEFAULT_ALIGN_CFG == 0)
#   define D_MEM_ALIGN_DEFAULT      D_MEM_MAX_ALIGN
#else
#   define D_MEM_ALIGN_DEFAULT                                                \
        ((dj_mem_size)D_INTERNAL_MEM_DEFAULT_ALIGN_CFG)
#endif

// D_MEM_ALIGN_MIN
//   constant: the configured alignment floor, republished in the module's own
// vocabulary so no consumer reads a D_INTERNAL_ symbol.
#define D_MEM_ALIGN_MIN             D_INTERNAL_MEM_MIN_ALIGN

// D_MEM_ALIGN_MAX
//   constant: the configured alignment ceiling, republished as D_MEM_ALIGN_MIN
// is.
#define D_MEM_ALIGN_MAX             D_INTERNAL_MEM_MAX_ALIGN

// dj_mem_link_probe
//   struct: the offsetof vehicle for D_MEM_LINK_ALIGN, for the same reason
// dj_mem_align_probe exists.
struct dj_mem_link_probe
{
    char  pad;
    void* value;
};

// D_MEM_LINK_SIZE
//   constant: the size of an intrusive link stored inside a free slot. pool.h
// raises its slot geometry to it, and to D_MEM_LINK_ALIGN, when its release
// policy threads a free list through unused slots, which is the one place a
// slot must be big enough to hold something other than the caller's object.
#define D_MEM_LINK_SIZE             ((dj_mem_size)sizeof(void*))

// D_MEM_LINK_ALIGN
//   constant: the alignment of that intrusive link.
#define D_MEM_LINK_ALIGN                                                      \
    ((dj_mem_size)offsetof(struct dj_mem_link_probe, value))


//==============================================================================
// 3.  STATUS
//==============================================================================

// 3.1    The status set
//------------------------------------------------------------------------------
// dj_mem_status
//   enum: the outcome of a fallible memory operation. Every _ex form in this
// subframework returns one of these; the plain forms collapse them to a null
// pointer or a bool, which is the ergonomic spelling for a caller that will
// only ever branch on success.
//   THE DISTINCTION THAT MATTERS: D_MEM_ERR_EXHAUSTED means the allocator did
// what it was asked and there was no memory; D_MEM_ERR_INVALID means the
// request was malformed and no allocator could have satisfied it. Reporting
// them identically is the conformance bug that reads as correct behaviour, so
// they are separate values and stay separate through every layer.
enum dj_mem_status
{
    // the operation completed
    D_MEM_OK              = 0,

    // a required pointer argument was null
    D_MEM_ERR_NULL        = 1,

    // an argument was malformed: a zero size where one is required, an
    // alignment that is not a power of two, or one outside
    // [D_MEM_ALIGN_MIN, D_MEM_ALIGN_MAX]
    D_MEM_ERR_INVALID     = 2,

    // size arithmetic would exceed D_MEM_SIZE_MAX. Distinct from EXHAUSTED
    // because it is a property of the request, not of the machine
    D_MEM_ERR_OVERFLOW    = 3,

    // the upstream source refused, or a fixed-capacity allocator is full
    D_MEM_ERR_EXHAUSTED   = 4,

    // the allocator's configuration forbids this operation - releasing an
    // individual block from a monotonic arena, or sweeping a generation in a
    // pool whose release policy carries no generations
    D_MEM_ERR_UNSUPPORTED = 5,

    // the pointer does not belong to this allocator
    D_MEM_ERR_FOREIGN     = 6,

    // a generational handle names a slot that has since been reused
    D_MEM_ERR_STALE       = 7,

    // a guard band was overwritten, or an allocator's own bookkeeping no
    // longer holds together (a free list that loops)
    D_MEM_ERR_CORRUPT     = 8,

    // the block was already released: a second release of one slot, caught
    // where D_CFG_POOL_DOUBLE_FREE_CHECK compiles the check. Distinct from
    // CORRUPT because nothing is broken yet - the release is refused before
    // it can thread the free list through itself
    D_MEM_ERR_RELEASED    = 9
};

// D_MEM_STATUS_COUNT
//   constant: the number of status values, so a caller may size a table.
#define D_MEM_STATUS_COUNT          10


//==============================================================================
// 4.  BLOCK VIEW
//==============================================================================

// 4.1    The block
//------------------------------------------------------------------------------
// dj_mem_block
//   struct: a borrowed view of a contiguous byte range. The universal currency
// of this subframework: every source hands one back, every arena region is
// one, and every bulk operation takes one. It owns nothing: the allocator
// that produced it owns the bytes, and the view is valid only as long as that
// allocator says it is.
struct dj_mem_block
{
    void*      ptr;     // first byte, or NULL when the block is empty
    dj_mem_size size;    // length in bytes
};


//==============================================================================
// 5.  ALIGNMENT AND OVERFLOW ARITHMETIC
//==============================================================================

// 5.1    Alignment
//------------------------------------------------------------------------------
/**
 * @brief Says whether a value is a power of two.
 *
 * @param[in] _value  the value to test.
 * @return `true` when `_value` is a power of two; `false` otherwise, and for 0.
 *
 * Zero is NOT a power of two here, which is the useful answer: zero is the
 * "unspecified" alignment and must take the default rather than pass
 * validation.
 */
D_MEM_FN
bool
d_mem_is_pow2(
    dj_mem_size _value
)
{
    return ( (_value != 0) &&
             ((_value & (_value - 1)) == 0) );
}

/**
 * @brief Gives the alignment a request will be given.
 *
 * @param[in] _align  the requested alignment; 0 for the configured default.
 * @return `_align`, or the default when it is 0, raised to `D_MEM_ALIGN_MIN`.
 *
 * Every module normalizes before validating, so that a caller passing 0 is
 * always correct and never merely tolerated.
 */
D_MEM_FN
dj_mem_size
d_mem_align_normalize(
    dj_mem_size _align
)
{
    return ( (_align == 0)
                 ? ( (D_MEM_ALIGN_DEFAULT > D_MEM_ALIGN_MIN)
                         ? D_MEM_ALIGN_DEFAULT
                         : D_MEM_ALIGN_MIN )
                 : ( (_align > D_MEM_ALIGN_MIN)
                         ? _align
                         : D_MEM_ALIGN_MIN ) );
}

/**
 * @brief Says whether a normalized alignment is one this subframework honours.
 *
 * @param[in] _align  the alignment, already normalized.
 * @return `true` when `_align` is a power of two within [`D_MEM_ALIGN_MIN`,
 *         `D_MEM_ALIGN_MAX`]; `false` otherwise.
 */
D_MEM_FN
bool
d_mem_align_is_valid(
    dj_mem_size _align
)
{
    return ( d_mem_is_pow2(_align)        &&
             (_align >= D_MEM_ALIGN_MIN)  &&
             (_align <= D_MEM_ALIGN_MAX) );
}

/**
 * @brief Gives the alignment a request resolves to, or refuses it.
 *
 * @param[in] _align  the requested alignment; 0 for the configured default.
 * @return the normalized alignment, or 0 when the request is inadmissible: a
 *         value that is not a power of two, or one outside the configured range
 *         once normalized.
 *
 * Every allocator here validates its alignment through this function. It
 * refuses a non-zero value that is not a power of two before the floor is
 * applied, and the order matters: with D_CFG_MEM_MIN_ALIGN raised to 16, a
 * caller asking for an alignment of 3 would otherwise be given 16 and never
 * learn that 3 was meaningless. A stronger alignment than asked for is a fine
 * thing for a floor to give a valid request, but not an invalid one, whose
 * mistake it would hide behind a result that looks correct. 0 still means the
 * configured default, which is a request rather than a mistake, so it is
 * resolved rather than refused.
 */
D_MEM_FN
dj_mem_size
d_mem_align_accept(
    dj_mem_size _align
)
{
    return ( ( (_align != 0) &&
               (!d_mem_is_pow2(_align)) )
                 ? (dj_mem_size)0
                 : ( d_mem_align_is_valid(d_mem_align_normalize(_align))
                         ? d_mem_align_normalize(_align)
                         : (dj_mem_size)0 ) );
}

// 5.2    Rounding
//------------------------------------------------------------------------------
/**
 * @brief Rounds a value up to a multiple of an alignment, unchecked.
 *
 * @warning Wraps when `_value` is within `_align` - 1 of `D_MEM_SIZE_MAX`, and
 *          the result is then smaller than `_value`. Use it only where the
 *          magnitude is known to be bounded, a slot size or a header size, and
 *          d_mem_align_up_checked wherever a caller's number is involved.
 *
 * @param[in] _value  the value to round.
 * @param[in] _align  the alignment; a power of two.
 * @return `_value` rounded up to the next multiple of `_align`.
 */
D_MEM_FN
dj_mem_size
d_mem_align_up(
    dj_mem_size _value,
    dj_mem_size _align
)
{
    return ( (_value + (_align - 1)) & ~(_align - 1) );
}

/**
 * @brief Gives the bytes that take a value up to the next multiple of an
 *        alignment.
 *
 * @param[in] _value  the value.
 * @param[in] _align  the alignment; a power of two.
 * @return the padding, less than `_align`; it cannot overflow.
 */
D_MEM_FN
dj_mem_size
d_mem_align_padding(
    dj_mem_size _value,
    dj_mem_size _align
)
{
    return ( (_align - (_value & (_align - 1))) & (_align - 1) );
}

/**
 * @brief Says whether rounding a value up to an alignment would wrap.
 *
 * @param[in] _value  the value to round.
 * @param[in] _align  the alignment; a power of two.
 * @return `true` when d_mem_align_up(`_value`, `_align`) would wrap; `false`
 *         otherwise.
 */
D_MEM_FN
bool
d_mem_align_would_overflow(
    dj_mem_size _value,
    dj_mem_size _align
)
{
    return (_value > (D_MEM_SIZE_MAX - (_align - 1)));
}

/**
 * @brief Says whether an address is a multiple of an alignment.
 *
 * @param[in] _ptr    the address.
 * @param[in] _align  the alignment; a power of two.
 * @return `true` when the address `_ptr` holds is a multiple of `_align`;
 *         `false` otherwise.
 */
D_MEM_FN_HOT
bool
d_mem_is_aligned(
    const void* _ptr,
    dj_mem_size _align
)
{
    return ( ((uintptr_t)_ptr & (uintptr_t)(_align - 1)) == 0 );
}

// 5.3    Overflow guards
//------------------------------------------------------------------------------
/**
 * @brief Says whether a sum would exceed `D_MEM_SIZE_MAX`.
 *
 * @param[in] _a  the first addend.
 * @param[in] _b  the second addend.
 * @return `true` when `_a` + `_b` would exceed `D_MEM_SIZE_MAX`; `false`
 *         otherwise.
 */
D_MEM_FN
bool
d_mem_add_would_overflow(
    dj_mem_size _a,
    dj_mem_size _b
)
{
    return (_a > (D_MEM_SIZE_MAX - _b));
}

/**
 * @brief Says whether a product would exceed `D_MEM_SIZE_MAX`.
 *
 * @param[in] _a  the first factor.
 * @param[in] _b  the second factor.
 * @return `true` when `_a` * `_b` would exceed `D_MEM_SIZE_MAX`; `false`
 *         otherwise.
 *
 * The guard divides rather than multiplies, so it never computes the wrapped
 * value it tests for.
 */
D_MEM_FN
bool
d_mem_mul_would_overflow(
    dj_mem_size _a,
    dj_mem_size _b
)
{
    return ( (_a != 0) &&
             (_b > (D_MEM_SIZE_MAX / _a)) );
}


//==============================================================================
// 6.  ACCOUNTING
//==============================================================================

// 6.1    The accounting block
//------------------------------------------------------------------------------
// dj_mem_stats
//   struct: byte and call accounting for one allocator. Whether an allocator
// EMBEDS one is D_CFG_MEM_STATS; the type itself is always declared, because a
// caller may want to ask for one and receive a zeroed answer rather than fail
// to compile against a build that turned accounting off.
//   The peak fields are separately gated: a running total costs an add on the
// allocate path, a high-water mark costs a compare and a conditional store,
// and a caller that samples the totals periodically has no use for the second.
struct dj_mem_stats
{
    dj_mem_size bytes_reserved;      // obtained from the upstream source
    dj_mem_size bytes_committed;     // handed out, including padding and guards
    dj_mem_size bytes_live;          // committed and not yet released
    dj_mem_size acquire_count;       // successful allocate calls
    dj_mem_size release_count;       // successful release calls
    dj_mem_size upstream_count;      // requests made of the upstream source
#if (D_INTERNAL_MEM_STATS_PEAK == 1)
    dj_mem_size peak_bytes_live;     // high-water of bytes_live
    dj_mem_size peak_live_count;     // high-water of (acquire - release)
#endif
};


//==============================================================================
// 7.  HARDENING
//==============================================================================

// 7.1    Fill bytes and guard bands
//------------------------------------------------------------------------------
// D_MEM_POISON_ALLOC
//   constant: the byte a block is filled with when it is handed out,
// republished in the module's vocabulary.
#define D_MEM_POISON_ALLOC          ((int)(D_CFG_MEM_POISON_ALLOC_BYTE))

// D_MEM_POISON_FREE
//   constant: the byte a block is filled with when it is given back.
#define D_MEM_POISON_FREE           ((int)(D_CFG_MEM_POISON_FREE_BYTE))

// D_MEM_REDZONE_FILL
//   constant: the byte a guard band is filled with.
#define D_MEM_REDZONE_FILL          ((int)(D_CFG_MEM_REDZONE_BYTE))

// D_MEM_REDZONE_BYTES
//   constant: the width of ONE guard band, or 0 when redzones are off, so a
// module can add it unconditionally instead of branching on the knob.
#define D_MEM_REDZONE_BYTES         D_INTERNAL_MEM_REDZONE_BYTES

// D_MEM_REDZONE_TOTAL
//   constant: what a guarded block costs over an unguarded one - two bands.
#define D_MEM_REDZONE_TOTAL         (D_MEM_REDZONE_BYTES * (dj_mem_size)2)

/**
 * @brief Gives the bytes reserved before a payload for its leading guard band.
 *
 * @param[in] _align  the payload's alignment.
 * @return the guard band's width rounded up to `_align`, or 0 when guard bands
 *         are off.
 *
 * The rounding is the point. Every allocator here aligns a cursor and then
 * skips the lead to reach the payload; a lead that was not a multiple of the
 * alignment would land the payload off its boundary, and each allocator would
 * need its own correction. Rounded, the guard band meets alignment in this one
 * function and nowhere else. It is 0 when guard bands are off, so a caller adds
 * it without branching on the knob.
 */
D_MEM_FN
dj_mem_size
d_mem_redzone_lead(
    dj_mem_size _align
)
{
    return ( (D_MEM_REDZONE_BYTES == 0)
                 ? (dj_mem_size)0
                 : d_mem_align_up(D_MEM_REDZONE_BYTES,
                                  _align) );
}


//==============================================================================
// 8.  ARGUMENT POLICY
//==============================================================================

// 8.1    Guards
//------------------------------------------------------------------------------
#if (D_INTERNAL_MEM_STRICT_ARGS == 1)
#   include <assert.h>  // assert
#endif

// D_MEM_REQUIRE
//   macro: the guard every entry point opens with. Under
// D_CFG_MEM_STRICT_ARGS it asserts, so a malformed call stops at the caller;
// otherwise it returns `fail`, so the same call is reported rather than fatal:
// one spelling, two policies, and no #if in any function.
#if (D_INTERNAL_MEM_STRICT_ARGS == 1)
#   define D_MEM_REQUIRE(cond, fail)                                          \
        do                                                                    \
        {                                                                     \
            assert(cond);                                                     \
            if (!(cond))                                                      \
            {                                                                 \
                return (fail);                                                \
            }                                                                 \
        } while (0)
#else
#   define D_MEM_REQUIRE(cond, fail)                                          \
        do                                                                    \
        {                                                                     \
            if (!(cond))                                                      \
            {                                                                 \
                return (fail);                                                \
            }                                                                 \
        } while (0)
#endif

// D_MEM_UNUSED
//   macro: marks a parameter that a given configuration does not read, so the
// "unused parameter" diagnostic stays on for the ones that are a real mistake.
#define D_MEM_UNUSED(x)             ((void)(x))


//==============================================================================
// 9.  OPERATIONS
//==============================================================================
// the functions out of line: their definitions are in mem_common.c.

// 9.1    The block view
//------------------------------------------------------------------------------
/**
 * @brief Builds a block view over an existing byte range.
 *
 * @note The view borrows: it does not copy, own, or validate the bytes, and it
 *       is valid only for as long as the allocator that produced them says it
 *       is.
 *
 * @param[in] _ptr   the first byte, or `NULL`.
 * @param[in] _size  the length in bytes.
 * @return a block view of (`_ptr`, `_size`). A null `_ptr` yields the empty
 *         block regardless of `_size`, so that "empty" has one representation
 *         rather than two.
 */
struct dj_mem_block
d_mem_block_make(
    void*       _ptr,
    dj_mem_size _size
);

/**
 * @brief Builds the canonical empty block.
 *
 * @return a block view whose pointer is `NULL` and whose size is zero.
 */
struct dj_mem_block
d_mem_block_empty(void);

/**
 * @brief Reports whether a block names any bytes.
 *
 * @param[in] _block  the block to test; may be `NULL`.
 * @return `true` when `_block` is `NULL`, the block's pointer is `NULL` or the
 *         block's size is zero; `false` otherwise.
 */
bool
d_mem_block_is_empty(
    const struct dj_mem_block* _block
);

/**
 * @brief Computes the one-past-the-end address of a block.
 *
 * @param[in] _block  the block to measure; may be `NULL`.
 * @return a pointer one past the block's last byte, or `NULL` when the block is
 *         empty. The result is a valid comparison operand but must not be
 *         dereferenced.
 */
void*
d_mem_block_end(
    const struct dj_mem_block* _block
);

/**
 * @brief Reports whether an address falls inside a block.
 *
 * @param[in] _block  the block to test against; may be `NULL`.
 * @param[in] _ptr    the address to locate; may be `NULL`.
 * @return `true` if the block is non-empty and `_ptr` lies within [begin, end);
 *         `false` otherwise.
 */
bool
d_mem_block_contains(
    const struct dj_mem_block* _block,
    const void*                _ptr
);

// 9.2    Checked arithmetic
//------------------------------------------------------------------------------
/**
 * @brief Rounds a value up to the next multiple of an alignment, reporting
 *        rather than wrapping when the rounded value would exceed
 *        `D_MEM_SIZE_MAX`.
 *
 * @param[in]  _value  the magnitude to round.
 * @param[in]  _align  the alignment; normalized and validated here, so 0 is
 *                     accepted and means "the configured default".
 * @param[out] _out    receives the rounded value on success; untouched on
 *                     failure.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_NULL` when `_out` is `NULL`,
 *         `D_MEM_ERR_INVALID` when the normalized alignment is not an
 *         admissible power of two, or `D_MEM_ERR_OVERFLOW` when the rounded
 *         value would not fit.
 */
enum dj_mem_status
d_mem_align_up_checked(
    dj_mem_size  _value,
    dj_mem_size  _align,
    dj_mem_size* _out
);

/**
 * @brief Adds two magnitudes, reporting rather than wrapping on overflow.
 *
 * @param[in]  _a    the first addend.
 * @param[in]  _b    the second addend.
 * @param[out] _out  receives the sum on success; untouched on failure.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_NULL` when `_out` is `NULL`, or
 *         `D_MEM_ERR_OVERFLOW` when the sum would exceed `D_MEM_SIZE_MAX`.
 */
enum dj_mem_status
d_mem_add_checked(
    dj_mem_size  _a,
    dj_mem_size  _b,
    dj_mem_size* _out
);

/**
 * @brief Multiplies two magnitudes, reporting rather than wrapping on overflow.
 *
 * @note This is the guard on every "count times element size" computation in
 *       the subframework, which is the classic place an attacker-supplied count
 *       turns into an under-sized allocation.
 *
 * @param[in]  _a    the first factor.
 * @param[in]  _b    the second factor.
 * @param[out] _out  receives the product on success; untouched on failure.
 * @return `D_MEM_OK` on success, `D_MEM_ERR_NULL` when `_out` is `NULL`, or
 *         `D_MEM_ERR_OVERFLOW` when the product would exceed `D_MEM_SIZE_MAX`.
 */
enum dj_mem_status
d_mem_mul_checked(
    dj_mem_size  _a,
    dj_mem_size  _b,
    dj_mem_size* _out
);

// 9.3    Slot geometry
//------------------------------------------------------------------------------
/**
 * @brief Computes the alignment a fixed-size slot must carry.
 *
 * @param[in] _align       the caller's required alignment; 0 means the
 *                         configured default.
 * @param[in] _link_align  the alignment of the link stored in an unused slot; 0
 *                         when unused slots hold nothing.
 * @return the normalized alignment, raised to the link's alignment where a link
 *         shares the storage. The result is a power of two, or 0 when the
 *         normalized alignment was inadmissible.
 */
dj_mem_size
d_mem_slot_align(
    dj_mem_size _align,
    dj_mem_size _link_align
);

/**
 * @brief Computes the byte stride of a fixed-size slot: the object widened to
 *        hold an intrusive link when one will share the storage, widened by the
 *        guard bands when redzones are configured, and rounded up to the slot
 *        alignment.
 *
 * @param[in] _object_size  the caller's object size in bytes; must be non-zero.
 * @param[in] _slot_align   the slot alignment, as returned by d_mem_slot_align.
 * @param[in] _link_size    the size of the link stored in an unused slot; 0
 *                          when unused slots hold nothing.
 * @return the slot stride in bytes, or 0 when the arguments are inadmissible or
 *         the computation would overflow.
 */
dj_mem_size
d_mem_slot_size(
    dj_mem_size _object_size,
    dj_mem_size _slot_align,
    dj_mem_size _link_size
);

// 9.4    Accounting
//------------------------------------------------------------------------------
/**
 * @brief Returns an accounting block to its zero state.
 *
 * @param[in,out] _stats  the block to clear; may be `NULL`, in which case
 *                        nothing happens.
 */
void
d_mem_stats_clear(
    struct dj_mem_stats* _stats
);

/**
 * @brief Records bytes obtained from the upstream source.
 *
 * @param[in,out] _stats  the block to update; may be `NULL`.
 * @param[in]     _bytes  the number of bytes obtained.
 */
void
d_mem_stats_on_reserve(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
);

/**
 * @brief Records bytes returned to the upstream source.
 *
 * @param[in,out] _stats  the block to update; may be `NULL`.
 * @param[in]     _bytes  the number of bytes returned.
 */
void
d_mem_stats_on_unreserve(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
);

/**
 * @brief Records bytes handed to a caller, updating the running and (when
 *        configured) high-water totals.
 *
 * @param[in,out] _stats  the block to update; may be `NULL`.
 * @param[in]     _bytes  the number of bytes handed out, including padding and
 *                        guard bands.
 */
void
d_mem_stats_on_acquire(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
);

/**
 * @brief Records bytes returned by a caller.
 *
 * @param[in,out] _stats  the block to update; may be `NULL`.
 * @param[in]     _bytes  the number of bytes returned.
 */
void
d_mem_stats_on_release(
    struct dj_mem_stats* _stats,
    dj_mem_size          _bytes
);

/**
 * @brief Records a bulk reclamation: every live byte becomes free at once, but
 *        the backing storage is retained, so the reserved total survives and
 *        the live total does not.
 *
 * @param[in,out] _stats  the block to update; may be `NULL`.
 */
void
d_mem_stats_on_reset(
    struct dj_mem_stats* _stats
);

/**
 * @brief Computes the fraction of reserved bytes that are currently live.
 *
 * @param[in] _stats  the block to read; may be `NULL`.
 * @return a value in [0.0, 1.0], or 0.0 when the block is `NULL` or nothing has
 *         been reserved. Values above 1.0 are impossible by construction and
 *         are clamped, so a caller may use the result as a ratio without
 *         checking it.
 */
double
d_mem_stats_utilization(
    const struct dj_mem_stats* _stats
);

// 9.5    Hardening
//------------------------------------------------------------------------------
/**
 * @brief Fills a range with the allocation poison byte, so that a read of
 *        memory that was never written produces a recognisable value rather
 *        than a plausible one.
 *
 * @note Compiles to nothing when poisoning is off.
 *
 * @param[out] _ptr   the first byte; may be `NULL`.
 * @param[in]  _size  the number of bytes to fill.
 */
void
d_mem_poison(
    void*       _ptr,
    dj_mem_size _size
);

/**
 * @brief Fills a range with the release poison byte.
 *
 * @note Distinct from d_mem_poison so that a dump distinguishes "never written"
 *       from "written, then freed" - which is the difference between an
 *       initialisation bug and a use-after-free.
 *
 * @param[out] _ptr   the first byte; may be `NULL`.
 * @param[in]  _size  the number of bytes to fill.
 */
void
d_mem_poison_free(
    void*       _ptr,
    dj_mem_size _size
);

/**
 * @brief Fills a range with zero.
 *
 * @note Unconditional - this is the routine a caller asks for explicitly, as
 *       distinct from d_mem_prepare, which honours the configured policy.
 *
 * @param[out] _ptr   the first byte; may be `NULL`.
 * @param[in]  _size  the number of bytes to fill.
 */
void
d_mem_zero(
    void*       _ptr,
    dj_mem_size _size
);

/**
 * @brief Applies the configured allocate-edge treatment to a freshly vended
 *        range: zeroing when D_CFG_MEM_ZERO_ON_ALLOC is on, poisoning when it
 *        is off and D_CFG_MEM_POISON is on, and nothing otherwise.
 *
 * @param[out] _ptr   the first byte; may be `NULL`.
 * @param[in]  _size  the number of bytes to treat.
 */
void
d_mem_prepare(
    void*       _ptr,
    dj_mem_size _size
);

/**
 * @brief Stamps the guard bands around a payload.
 *
 * @note `_payload` points at the first byte the caller will see; the bands sit
 *       immediately before and after it, which is why the pointer handed to the
 *       caller is always `D_MEM_REDZONE_BYTES` past the start of the underlying
 *       block.
 *
 * @param[in,out] _payload       the first byte of the caller-visible range; may
 *                               be `NULL`.
 * @param[in]     _payload_size  the length of the caller-visible range.
 */
void
d_mem_redzone_write(
    void*       _payload,
    dj_mem_size _payload_size
);

/**
 * @brief Checks that the guard bands around a payload are intact.
 *
 * @param[in] _payload       the first byte of the caller-visible range; may be
 *                           `NULL`.
 * @param[in] _payload_size  the length of the caller-visible range.
 * @return a boolean value corresponding to either: - `true`, if any of the
 *         following were `true`: - redzones are disabled (there is nothing to
 *         violate), - both guard bands still hold the fill byte, or - `false`,
 *         if either band has been overwritten.
 */
bool
d_mem_redzone_verify(
    const void* _payload,
    dj_mem_size _payload_size
);

// 9.6    Diagnostics
//------------------------------------------------------------------------------
/**
 * @brief Names a status value.
 *
 * @param[in] _status  the status to name.
 * @return a pointer to a static, null-terminated name. Never `NULL` - an
 *         unrecognized value yields "unknown", so a caller may print the result
 *         without checking it.
 */
const char*
d_mem_status_string(
    enum dj_mem_status _status
);

/**
 * @brief Reports whether a status names success.
 *
 * @param[in] _status  the status to test.
 * @return `true` if `_status` is `D_MEM_OK`; `false` otherwise.
 */
bool
d_mem_status_is_ok(
    enum dj_mem_status _status
);


//==============================================================================
// 10. LAYOUT ASSERTIONS
//==============================================================================
// one declaration, its size and offsets asserted in both dialects. Offsets are
// asserted whenever assertions are on, since they do not depend on the data
// model; sizes only where the data model and the counter width are the ones
// the numbers were written for.

#if (D_INTERNAL_MEM_ASSERT_LAYOUT == 1)

D_STATIC_ASSERT(offsetof(struct dj_mem_block, ptr) == 0,
                "dj_mem_block.ptr must lead the struct");

D_STATIC_ASSERT(offsetof(struct dj_mem_stats, bytes_reserved) == 0,
                "dj_mem_stats.bytes_reserved must lead the struct");

D_STATIC_ASSERT(sizeof(struct dj_mem_stats) >= (6 * sizeof(dj_mem_size)),
                "dj_mem_stats must carry its six running counters");

#endif  // D_INTERNAL_MEM_ASSERT_LAYOUT

#if (D_INTERNAL_MEM_ASSERT_SIZES == 1)

D_STATIC_ASSERT(sizeof(struct dj_mem_block) == 16,
                "dj_mem_block layout drift (LP64, native counter)");

#   if (D_INTERNAL_MEM_STATS_PEAK == 1)
D_STATIC_ASSERT(sizeof(struct dj_mem_stats) == 64,
                "dj_mem_stats layout drift (LP64, native counter, peaks on)");
#   else
D_STATIC_ASSERT(sizeof(struct dj_mem_stats) == 48,
                "dj_mem_stats layout drift (LP64, native counter, peaks off)");
#   endif

#endif  // D_INTERNAL_MEM_ASSERT_SIZES

D_EXTERN_C_END


#endif  // DJINTERP_C_MEMORY_MEM_COMMON_H
