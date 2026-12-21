/*******************************************************************************
* djinterp [memory]                                             cfg_mem_source.h
*
*   Configuration for the upstream byte-source protocol - the layer every
* allocator in the memory subframework obtains its backing storage through.
* Selects which built-in sources are compiled, which platform API satisfies an
* over-aligned request, which source a caller gets when it asks for "the
* default", and which optional slots the vtable carries.
*
*   THE VTABLE IS A STRUCT, SO ITS SLOTS ARE BYTES. D_CFG_MEM_SOURCE_REALLOC
* and D_CFG_MEM_SOURCE_MAX_SIZE remove function pointers from
* dj_mem_source_vtable, not merely calls to them. One vtable is shared by every
* instance of a source, so the saving is small in absolute terms - but the
* protocol is the thing every other module is written against, and a narrower
* protocol is a narrower thing to implement when a caller supplies its own
* source. That, rather than the bytes, is why the slots are optional.
*
*   targets:  c/memory/mem_source.h  ->  D_INTERNAL_MEM_SOURCE_SYSTEM,
*             D_INTERNAL_MEM_SOURCE_BUFFER, D_INTERNAL_MEM_SOURCE_NULL,
*             D_INTERNAL_MEM_SOURCE_COUNTER, D_INTERNAL_MEM_SOURCE_REALLOC,
*             D_INTERNAL_MEM_SOURCE_MAX_SIZE, D_INTERNAL_MEM_SOURCE_NAMED,
*             D_INTERNAL_MEM_SOURCE_ALIGNED_API, D_INTERNAL_MEM_SOURCE_DEFAULT
*   requires: cfg_mem_common.h (vocabulary knobs, presets); cfg_common.h
*
* HOW TO USE
* ----------
*   Set a knob with -D, or in cfg_custom.h, before any djinterp header;
* mem_source.h includes this one. Each knob holds its default where it is not
* set, or the one cfg_mem_common.h's presets give it.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs below, in their sections; the D_INTERNAL_ values are derived from
* them and are not set from outside.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/memory/cfg_mem_source.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  WHICH BUILT-IN SOURCES EXIST
    ----------------------------
2.  OPTIONAL VTABLE SLOTS
    ---------------------
3.  OVER-ALIGNED ALLOCATION API
    ---------------------------
4.  THE DEFAULT SOURCE
    ------------------
5.  VALIDATION
    ----------
6.  DERIVED VALUES
    --------------
*/

#ifndef DJINTERP_CONFIG_C_MEMORY_CFG_MEM_SOURCE_H
#define DJINTERP_CONFIG_C_MEMORY_CFG_MEM_SOURCE_H 1

// (0) cfg_common.h first, as every config; then the subframework root: it
//     owns the aggregate, the presets, and the vocabulary knobs whose values
//     the defaults below read.
#include "../../cfg_common.h"  // D_CFG_* helpers, user overrides
#include "./cfg_mem_common.h"  // D_CFG_MEM_PRESET_MINIMAL, D_CFG_MEM_ALL


// ---------------------------------------------------------------------------
//  contents
// ---------------------------------------------------------------------------
//    1.  which built-in sources exist
//    2.  optional vtable slots
//    3.  over-aligned allocation API
//    4.  the default source
//    5.  validation
//    6.  derived values
// ---------------------------------------------------------------------------


//==============================================================================
// 1.  WHICH BUILT-IN SOURCES EXIST
//==============================================================================

// D_CFG_MEM_SOURCE_SYSTEM
//   brief: 1 compiles the malloc-backed source. Defaults ON, and off is a
// real configuration rather than a curiosity: a freestanding build has no
// malloc, and compiling a source that calls one it does not have is a link
// error at the end of a long build rather than a compile error at the top.
#ifndef D_CFG_MEM_SOURCE_SYSTEM
#   if D_CFG_IS_ON(D_CFG_MEM_PRESET_MINIMAL)
#       define D_CFG_MEM_SOURCE_SYSTEM 0
#   else
#       define D_CFG_MEM_SOURCE_SYSTEM 1
#   endif
#endif  // D_CFG_MEM_SOURCE_SYSTEM

// D_CFG_MEM_SOURCE_BUFFER
//   brief: 1 compiles the caller-supplied-buffer source, which vends from a
// block the caller already owns and never calls an upstream at all. This is
// the source that makes the whole subframework usable with no heap: an arena
// over a buffer source is a complete allocator whose every byte came from the
// caller's static array. Defaults ON in every profile, including MINIMAL.
#ifndef D_CFG_MEM_SOURCE_BUFFER
#   define D_CFG_MEM_SOURCE_BUFFER 1
#endif  // D_CFG_MEM_SOURCE_BUFFER

// D_CFG_MEM_SOURCE_NULL
//   brief: 1 compiles the source that always refuses. Its value is negative
// proof: point an allocator at it and any path that reaches for memory fails
// visibly, so a "this subsystem allocates nothing after startup" claim becomes
// a test rather than a comment.
#ifndef D_CFG_MEM_SOURCE_NULL
#   define D_CFG_MEM_SOURCE_NULL 1
#endif  // D_CFG_MEM_SOURCE_NULL

// D_CFG_MEM_SOURCE_COUNTER
//   brief: 1 compiles the counting decorator - a source that forwards to
// another and accounts for what passes through. Follows D_CFG_MEM_STATS,
// since it reports through the same struct and a build with no accounting has
// nothing to report into.
#ifndef D_CFG_MEM_SOURCE_COUNTER
#   ifdef D_CFG_MEM_ALL
#       define D_CFG_MEM_SOURCE_COUNTER D_CFG_MEM_ALL
#   elif D_CFG_IS_ON(D_CFG_MEM_STATS)
#       define D_CFG_MEM_SOURCE_COUNTER 1
#   else
#       define D_CFG_MEM_SOURCE_COUNTER 0
#   endif  // D_CFG_MEM_ALL
#endif  // D_CFG_MEM_SOURCE_COUNTER


//==============================================================================
// 2.  OPTIONAL VTABLE SLOTS
//==============================================================================

// D_CFG_MEM_SOURCE_REALLOC
//   brief: 1 gives dj_mem_source_vtable a reallocate slot. Defaults ON because
// the contiguous arena and the contiguous pool both grow by reallocation, and
// a source that can grow in place (system malloc's realloc can) saves a copy
// of everything already allocated.
//   Turning it OFF does not remove the capability - d_mem_source_reallocate
// emulates it as allocate + copy + release - so this trades a function
// pointer and an implementer's obligation for a copy. A caller writing its own
// source over a mapping that cannot grow in place should take that trade.
#ifndef D_CFG_MEM_SOURCE_REALLOC
#   define D_CFG_MEM_SOURCE_REALLOC 1
#endif  // D_CFG_MEM_SOURCE_REALLOC

// D_CFG_MEM_SOURCE_MAX_SIZE
//   brief: 1 gives dj_mem_source_vtable a max_size slot, so an allocator can
// ask what its upstream could possibly satisfy and cap a growth step instead
// of requesting something that will certainly fail. Defaults ON; a source
// that leaves the slot null reports "unbounded", so the slot's presence costs
// a pointer and its absence costs nothing but the question.
#ifndef D_CFG_MEM_SOURCE_MAX_SIZE
#   define D_CFG_MEM_SOURCE_MAX_SIZE 1
#endif  // D_CFG_MEM_SOURCE_MAX_SIZE

// D_CFG_MEM_SOURCE_NAMED
//   brief: 1 gives dj_mem_source_vtable a name slot, so a diagnostic can say
// WHICH source refused. Defaults to D_CFG_MEM_STATS's setting: a build that
// is not accounting is not reporting either.
#ifndef D_CFG_MEM_SOURCE_NAMED
#   ifdef D_CFG_MEM_ALL
#       define D_CFG_MEM_SOURCE_NAMED D_CFG_MEM_ALL
#   elif D_CFG_IS_ON(D_CFG_MEM_STATS)
#       define D_CFG_MEM_SOURCE_NAMED 1
#   else
#       define D_CFG_MEM_SOURCE_NAMED 0
#   endif  // D_CFG_MEM_ALL
#endif  // D_CFG_MEM_SOURCE_NAMED


//==============================================================================
// 3.  OVER-ALIGNED ALLOCATION API
//==============================================================================
//   malloc guarantees alignment suitable for any fundamental type and nothing
// more. A request above that has four possible answers, and which one is
// available is a property of the platform's library rather than of its
// language level - so this resolves by DETECTION and the knob exists to force
// a path for a bisect, not because a user is expected to choose.

// D_CFG_MEM_SOURCE_ALIGN_AUTO
//   constant: D_CFG_MEM_SOURCE_ALIGNED_API's first value: detect, taking
// _aligned_malloc on Windows and elsewhere preferring C11's aligned_alloc,
// then posix_memalign, then the manual path.
#define D_CFG_MEM_SOURCE_ALIGN_AUTO     0

// D_CFG_MEM_SOURCE_ALIGN_C11
//   constant: aligned_alloc, released with free.
#define D_CFG_MEM_SOURCE_ALIGN_C11      1

// D_CFG_MEM_SOURCE_ALIGN_POSIX
//   constant: posix_memalign, released with free.
#define D_CFG_MEM_SOURCE_ALIGN_POSIX    2

// D_CFG_MEM_SOURCE_ALIGN_WIN32
//   constant: _aligned_malloc, released with _aligned_free.
#define D_CFG_MEM_SOURCE_ALIGN_WIN32    3

// D_CFG_MEM_SOURCE_ALIGN_MANUAL
//   constant: over-allocate and store the raw pointer behind the payload.
// Works everywhere, and costs one pointer plus up to align - 1 bytes for each
// over-aligned block.
#define D_CFG_MEM_SOURCE_ALIGN_MANUAL   4

// D_CFG_MEM_SOURCE_ALIGNED_API
//   brief: which of the five paths satisfies an over-aligned request. Note
// that NONE of them is used for a request at or below the platform's
// fundamental alignment: that takes plain malloc, because the manual path's
// header and the C11 path's size-rounding are both pure cost when malloc
// already answers correctly.
#ifndef D_CFG_MEM_SOURCE_ALIGNED_API
#   define D_CFG_MEM_SOURCE_ALIGNED_API D_CFG_MEM_SOURCE_ALIGN_AUTO
#endif  // D_CFG_MEM_SOURCE_ALIGNED_API

#if !D_CFG_IS_INT_LITERAL(D_CFG_MEM_SOURCE_ALIGNED_API)
    #error "D_CFG_MEM_SOURCE_ALIGNED_API must name one of its values; a "      \
           "misspelled name would read as 0"
#endif


//==============================================================================
// 4.  THE DEFAULT SOURCE
//==============================================================================

// D_CFG_MEM_SOURCE_DEFAULT_SYSTEM
//   constant: D_CFG_MEM_SOURCE_DEFAULT's value for the system source.
#define D_CFG_MEM_SOURCE_DEFAULT_SYSTEM 0

// D_CFG_MEM_SOURCE_DEFAULT_NULL
//   constant: D_CFG_MEM_SOURCE_DEFAULT's value for the null source.
#define D_CFG_MEM_SOURCE_DEFAULT_NULL   1

// D_CFG_MEM_SOURCE_DEFAULT
//   brief: what d_mem_source_default() returns - the source an allocator
// takes when its configuration names none. SYSTEM where malloc is compiled in,
// NULL otherwise, which is what makes a freestanding build fail loudly at the
// first unconfigured allocator rather than quietly at link time.
#ifndef D_CFG_MEM_SOURCE_DEFAULT
#   if D_CFG_IS_ON(D_CFG_MEM_SOURCE_SYSTEM)
#       define D_CFG_MEM_SOURCE_DEFAULT D_CFG_MEM_SOURCE_DEFAULT_SYSTEM
#   else
#       define D_CFG_MEM_SOURCE_DEFAULT D_CFG_MEM_SOURCE_DEFAULT_NULL
#   endif
#endif  // D_CFG_MEM_SOURCE_DEFAULT

#if !D_CFG_IS_INT_LITERAL(D_CFG_MEM_SOURCE_DEFAULT)
    #error "D_CFG_MEM_SOURCE_DEFAULT must name one of its values; a "          \
           "misspelled name would read as 0"
#endif


//==============================================================================
// 5.  VALIDATION
//==============================================================================

#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_SYSTEM) &&                                  \
    !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_SYSTEM)
#   error "D_CFG_MEM_SOURCE_SYSTEM must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_BUFFER) &&                                  \
    !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_BUFFER)
#   error "D_CFG_MEM_SOURCE_BUFFER must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_NULL) && !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_NULL)
#   error "D_CFG_MEM_SOURCE_NULL must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_COUNTER) &&                                 \
    !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_COUNTER)
#   error "D_CFG_MEM_SOURCE_COUNTER must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_REALLOC) &&                                 \
    !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_REALLOC)
#   error "D_CFG_MEM_SOURCE_REALLOC must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_MAX_SIZE) &&                                \
    !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_MAX_SIZE)
#   error "D_CFG_MEM_SOURCE_MAX_SIZE must be 0 or 1"
#endif
#if !D_CFG_IS_ON(D_CFG_MEM_SOURCE_NAMED) &&                                   \
    !D_CFG_IS_OFF(D_CFG_MEM_SOURCE_NAMED)
#   error "D_CFG_MEM_SOURCE_NAMED must be 0 or 1"
#endif
#if ( (D_CFG_NORM(D_CFG_MEM_SOURCE_ALIGNED_API) <                             \
       D_CFG_MEM_SOURCE_ALIGN_AUTO) ||                                        \
      (D_CFG_NORM(D_CFG_MEM_SOURCE_ALIGNED_API) >                             \
       D_CFG_MEM_SOURCE_ALIGN_MANUAL) )
#   error "D_CFG_MEM_SOURCE_ALIGNED_API must be one of the five ALIGN_ values"
#endif
#if ( (D_CFG_NORM(D_CFG_MEM_SOURCE_DEFAULT) !=                                \
       D_CFG_MEM_SOURCE_DEFAULT_SYSTEM) &&                                    \
      (D_CFG_NORM(D_CFG_MEM_SOURCE_DEFAULT) !=                                \
       D_CFG_MEM_SOURCE_DEFAULT_NULL) )
#   error "D_CFG_MEM_SOURCE_DEFAULT must be _DEFAULT_SYSTEM or _DEFAULT_NULL"
#endif
#if ( (D_CFG_NORM(D_CFG_MEM_SOURCE_DEFAULT) ==                                \
       D_CFG_MEM_SOURCE_DEFAULT_SYSTEM) &&                                    \
      D_CFG_IS_OFF(D_CFG_MEM_SOURCE_SYSTEM) )
#   error "D_CFG_MEM_SOURCE_DEFAULT names the system source, which is off"
#endif


//==============================================================================
// 6.  DERIVED VALUES
//==============================================================================

// D_INTERNAL_MEM_SOURCE_SYSTEM
//   brief: 1 when the system source is compiled. Read by mem_source.h and
// mem_source.c, as the three below are.
#define D_INTERNAL_MEM_SOURCE_SYSTEM   D_CFG_NORM(D_CFG_MEM_SOURCE_SYSTEM)

// D_INTERNAL_MEM_SOURCE_BUFFER
//   brief: 1 when the buffer source is compiled.
#define D_INTERNAL_MEM_SOURCE_BUFFER   D_CFG_NORM(D_CFG_MEM_SOURCE_BUFFER)

// D_INTERNAL_MEM_SOURCE_NULL
//   brief: 1 when the null source is compiled.
#define D_INTERNAL_MEM_SOURCE_NULL     D_CFG_NORM(D_CFG_MEM_SOURCE_NULL)

// D_INTERNAL_MEM_SOURCE_COUNTER
//   brief: 1 when the counting source is compiled.
#define D_INTERNAL_MEM_SOURCE_COUNTER  D_CFG_NORM(D_CFG_MEM_SOURCE_COUNTER)

// D_INTERNAL_MEM_SOURCE_REALLOC
//   brief: 1 when dj_mem_source_vtable carries the reallocate slot. It and
// the two below are this file's field knobs: they change the protocol's
// shape, so every source in the process must agree on them.
#define D_INTERNAL_MEM_SOURCE_REALLOC  D_CFG_NORM(D_CFG_MEM_SOURCE_REALLOC)

// D_INTERNAL_MEM_SOURCE_MAX_SIZE
//   brief: 1 when the table carries the max_size slot.
#define D_INTERNAL_MEM_SOURCE_MAX_SIZE D_CFG_NORM(D_CFG_MEM_SOURCE_MAX_SIZE)

// D_INTERNAL_MEM_SOURCE_NAMED
//   brief: 1 when the table carries a name.
#define D_INTERNAL_MEM_SOURCE_NAMED    D_CFG_NORM(D_CFG_MEM_SOURCE_NAMED)

// D_INTERNAL_MEM_SOURCE_ALIGNED_API
//   brief: the resolved over-alignment path, never AUTO. Windows comes
// first: its C runtimes have no aligned_alloc, whatever the C level, so
// every Windows build, MSVC's or MinGW's, takes the Microsoft spelling.
// Elsewhere the order prefers the standard spelling, then the POSIX one,
// and falls back to the portable manual path - which is always correct, so
// the cascade can end without an #error and the tier law holds.
//   posix_memalign is probed through _POSIX_C_SOURCE rather than __unix__: the
// question is whether the LIBRARY has the function, and a version macro is the
// only portable statement of that (goals section 5, detect features).
#if (D_CFG_NORM(D_CFG_MEM_SOURCE_ALIGNED_API) != D_CFG_MEM_SOURCE_ALIGN_AUTO)
#   define D_INTERNAL_MEM_SOURCE_ALIGNED_API                                  \
        D_CFG_NORM(D_CFG_MEM_SOURCE_ALIGNED_API)
#elif defined(_WIN32)
#   define D_INTERNAL_MEM_SOURCE_ALIGNED_API D_CFG_MEM_SOURCE_ALIGN_WIN32
#elif defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 201112L) &&           \
      !defined(__APPLE__)
#   define D_INTERNAL_MEM_SOURCE_ALIGNED_API D_CFG_MEM_SOURCE_ALIGN_C11
#elif defined(_POSIX_C_SOURCE) && (_POSIX_C_SOURCE >= 200112L)
#   define D_INTERNAL_MEM_SOURCE_ALIGNED_API D_CFG_MEM_SOURCE_ALIGN_POSIX
#else
#   define D_INTERNAL_MEM_SOURCE_ALIGNED_API D_CFG_MEM_SOURCE_ALIGN_MANUAL
#endif

// D_INTERNAL_MEM_SOURCE_DEFAULT
//   brief: which source d_mem_source_default() returns.
#define D_INTERNAL_MEM_SOURCE_DEFAULT  D_CFG_NORM(D_CFG_MEM_SOURCE_DEFAULT)


#endif  // DJINTERP_CONFIG_C_MEMORY_CFG_MEM_SOURCE_H
