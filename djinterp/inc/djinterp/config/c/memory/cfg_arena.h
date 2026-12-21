/*******************************************************************************
* djinterp [memory]                                                  cfg_arena.h
*
* Configuration for the monotonic bump arena (c/memory/arena.h): whether an
* arena may chain regions, how a chained arena sizes each next region,
* whether the growth policy is a field of each arena or a compile-time
* constant, whether marks and last-allocation tracking are built, and the
* geometry of the regions an arena requests from its source.
*   The knob that matters most is D_CFG_ARENA_CHAIN. Off, an arena is one
* region over one block: no cursor, tail, region count or growth policy, and a
* region header with no link, which is the shape an embedded caller with one
* fixed pool of memory wants. On, an arena grows by chaining regions, keeps
* the ones a reset or a rewind empties for the allocations that follow, and
* never moves a byte it handed out, which is the shape a compiler, a parser
* or any tree builder wants. Neither shape is a subset of the other in
* behaviour, only in cost: an arena that can chain pays for it whether or not
* it does.
*   targets:  c/memory/arena.h, arena.c ->
*                 D_INTERNAL_ARENA_CHAIN, D_INTERNAL_ARENA_GROWTH_RUNTIME,
*                 D_INTERNAL_ARENA_GROWTH, D_INTERNAL_ARENA_GROWTH_NUM,
*                 D_INTERNAL_ARENA_GROWTH_DEN, D_INTERNAL_ARENA_GROWTH_STEP,
*                 D_INTERNAL_ARENA_REGION_BYTES, D_INTERNAL_ARENA_MAX_REGION,
*                 D_INTERNAL_ARENA_REGION_ALIGN, D_INTERNAL_ARENA_MARKS,
*                 D_INTERNAL_ARENA_VALIDATE_MARKS,
*                 D_INTERNAL_ARENA_LAST_ALLOC, D_INTERNAL_ARENA_OWNS,
*                 D_INTERNAL_ARENA_AS_SOURCE
*   requires: cfg_common.h; cfg_mem_common.h (its presets and
*             D_CFG_MEM_ALL)
*
* HOW TO USE
* ----------
*   Set a knob with -D, or in cfg_custom.h, before any djinterp header;
* arena.h includes this one. Each knob holds its default where it is not set.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   The knobs below, in their sections; the derived values of section 7 are
* the arena's own, and are not set from outside.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/config/c/memory/cfg_arena.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CHAINING
    --------
    1.  The chain
         1.  D_CFG_ARENA_CHAIN
2.  GROWTH POLICY
    -------------
    1.  The policies
         1.  D_CFG_ARENA_GROWTH_FIXED
         2.  D_CFG_ARENA_GROWTH_LINEAR
         3.  D_CFG_ARENA_GROWTH_EXPONENTIAL
    2.  The policy in force
         1.  D_CFG_ARENA_GROWTH
         2.  D_CFG_ARENA_GROWTH_RUNTIME
    3.  The steps
         1.  D_CFG_ARENA_GROWTH_NUM
         2.  D_CFG_ARENA_GROWTH_DEN
         3.  D_CFG_ARENA_GROWTH_STEP
3.  REGION GEOMETRY
    ---------------
    1.  Sizes and alignment
         1.  D_CFG_ARENA_REGION_BYTES
         2.  D_CFG_ARENA_MAX_REGION_BYTES
         3.  D_CFG_ARENA_REGION_ALIGN
4.  MARKS AND REWIND
    ----------------
    1.  Marks
         1.  D_CFG_ARENA_MARKS
         2.  D_CFG_ARENA_VALIDATE_MARKS
5.  OPTIONAL CAPABILITIES
    ---------------------
    1.  Capabilities
         1.  D_CFG_ARENA_LAST_ALLOC
         2.  D_CFG_ARENA_OWNS
         3.  D_CFG_ARENA_AS_SOURCE
6.  VALIDATION
    ----------
    1.  Ranges
7.  DERIVED VALUES
    --------------
    1.  The chain and the policy
         1.  D_INTERNAL_ARENA_CHAIN
         2.  D_INTERNAL_ARENA_GROWTH_RUNTIME
         3.  D_INTERNAL_ARENA_GROWTH
    2.  The steps and the geometry
         1.  D_INTERNAL_ARENA_GROWTH_NUM
         2.  D_INTERNAL_ARENA_GROWTH_DEN
         3.  D_INTERNAL_ARENA_GROWTH_STEP
         4.  D_INTERNAL_ARENA_REGION_BYTES
         5.  D_INTERNAL_ARENA_MAX_REGION
         6.  D_INTERNAL_ARENA_REGION_ALIGN
    3.  The capabilities
         1.  D_INTERNAL_ARENA_MARKS
         2.  D_INTERNAL_ARENA_VALIDATE_MARKS
         3.  D_INTERNAL_ARENA_LAST_ALLOC
         4.  D_INTERNAL_ARENA_OWNS
         5.  D_INTERNAL_ARENA_AS_SOURCE
*/

#ifndef DJINTERP_CONFIG_C_MEMORY_CFG_ARENA_H
#define DJINTERP_CONFIG_C_MEMORY_CFG_ARENA_H 1

// djinterp
#include "../../cfg_common.h"    // D_CFG_IS_ON, D_CFG_NORM, D_CFG_TESTING,
                                 // user overrides
#include "./cfg_mem_common.h"    // D_CFG_MEM_PRESET_MINIMAL, D_CFG_MEM_ALL


//==============================================================================
// 1.  CHAINING
//==============================================================================

// 1.1    The chain
//------------------------------------------------------------------------------
// 1.1.1
// D_CFG_ARENA_CHAIN
//   configuration: 1 lets an arena obtain further regions from its source
// when the cursor's is full, linking them so that every pointer it handed out
// stays valid, and keeping the ones a reset or a rewind empties for reuse. 0
// confines an arena to one region: exhaustion is permanent, and the arena
// loses its cursor, tail and region count while every region header loses
// its link. 1 by default, because an arena that cannot grow surprises a
// caller who did not read this file; MINIMAL turns it off.
#ifndef D_CFG_ARENA_CHAIN
    #if D_CFG_IS_ON(D_CFG_MEM_PRESET_MINIMAL)
        #define D_CFG_ARENA_CHAIN 0
    #else
        #define D_CFG_ARENA_CHAIN 1
    #endif
#endif  // D_CFG_ARENA_CHAIN


//==============================================================================
// 2.  GROWTH POLICY
//==============================================================================

// 2.1    The policies
//------------------------------------------------------------------------------
// 2.1.1
// D_CFG_ARENA_GROWTH_FIXED
//   constant: every region is the configured size, or the size of a request
// larger than that: bounded waste, and a linear number of upstream calls.
#define D_CFG_ARENA_GROWTH_FIXED 0

// 2.1.2
// D_CFG_ARENA_GROWTH_LINEAR
//   constant: each region is D_CFG_ARENA_GROWTH_STEP bytes larger than the
// last; the compromise for a source whose calls are cheap but whose large
// blocks are not.
#define D_CFG_ARENA_GROWTH_LINEAR 1

// 2.1.3
// D_CFG_ARENA_GROWTH_EXPONENTIAL
//   constant: each region is NUM/DEN times the last: a logarithmic number of
// upstream calls, at the cost of a last region that may be much larger than
// what was needed.
#define D_CFG_ARENA_GROWTH_EXPONENTIAL 2

// 2.2    The policy in force
//------------------------------------------------------------------------------
// 2.2.1
// D_CFG_ARENA_GROWTH
//   configuration: the default growth policy, one of the three above, and,
// where D_CFG_ARENA_GROWTH_RUNTIME is 0, the only one. EXPONENTIAL by
// default, because upstream calls are the cost an arena exists to avoid.
#ifndef D_CFG_ARENA_GROWTH
    #define D_CFG_ARENA_GROWTH D_CFG_ARENA_GROWTH_EXPONENTIAL
#endif  // D_CFG_ARENA_GROWTH

// 2.2.2
// D_CFG_ARENA_GROWTH_RUNTIME
//   configuration: 1 carries the growth policy as a field of each arena, so
// two arenas of one program may grow differently; 0 pins it to
// D_CFG_ARENA_GROWTH, which removes the field. 1 by default: the field is
// one enum, and a program with an arena for per-frame scratch and another
// for a parse tree wants two policies. MINIMAL turns it off.
#ifndef D_CFG_ARENA_GROWTH_RUNTIME
    #if D_CFG_IS_ON(D_CFG_MEM_PRESET_MINIMAL)
        #define D_CFG_ARENA_GROWTH_RUNTIME 0
    #else
        #define D_CFG_ARENA_GROWTH_RUNTIME 1
    #endif
#endif  // D_CFG_ARENA_GROWTH_RUNTIME

// 2.3    The steps
//------------------------------------------------------------------------------
// 2.3.1
// D_CFG_ARENA_GROWTH_NUM
//   configuration: the exponential ratio's numerator. The ratio is an exact
// integer fraction rather than a float, so two builds, two languages and two
// architectures compute the same region sizes, which the parity law
// requires. 2 by default, for a ratio of 2/1: the often-cited 1.5 lets freed
// blocks coalesce for a later request, which is reasoning about a heap; an
// arena gives its regions back to its source only on trim or release, so the
// argument does not apply and fewer upstream calls win.
#ifndef D_CFG_ARENA_GROWTH_NUM
    #define D_CFG_ARENA_GROWTH_NUM 2
#endif  // D_CFG_ARENA_GROWTH_NUM

// 2.3.2
// D_CFG_ARENA_GROWTH_DEN
//   configuration: the exponential ratio's denominator; 1 by default.
#ifndef D_CFG_ARENA_GROWTH_DEN
    #define D_CFG_ARENA_GROWTH_DEN 1
#endif  // D_CFG_ARENA_GROWTH_DEN

// 2.3.3
// D_CFG_ARENA_GROWTH_STEP
//   configuration: the linear increment, in bytes; 0, the default, means
// D_CFG_ARENA_REGION_BYTES, so LINEAR growth gives regions of one, two,
// three ... times the base.
#ifndef D_CFG_ARENA_GROWTH_STEP
    #define D_CFG_ARENA_GROWTH_STEP 0
#endif  // D_CFG_ARENA_GROWTH_STEP


//==============================================================================
// 3.  REGION GEOMETRY
//==============================================================================

// 3.1    Sizes and alignment
//------------------------------------------------------------------------------
// 3.1.1
// D_CFG_ARENA_REGION_BYTES
//   configuration: the payload size of an arena's first region when its
// configuration names none, in bytes. 65536 by default: large enough that an
// upstream call is spread over thousands of small allocations, small enough
// that an arena made and never used costs about a page rather than a
// megabyte.
#ifndef D_CFG_ARENA_REGION_BYTES
    #define D_CFG_ARENA_REGION_BYTES 65536
#endif  // D_CFG_ARENA_REGION_BYTES

// 3.1.2
// D_CFG_ARENA_MAX_REGION_BYTES
//   configuration: the ceiling on a region's proposed payload, in bytes; 0
// for none. It keeps exponential growth safe on a long-lived arena: without
// it, a doubling arena's twentieth region is 32 GiB. 16 MiB by default,
// about where one upstream request stops being cheap on the allocators an
// arena sits on. A request larger than the ceiling is still served by a
// region sized to it: the ceiling bounds speculation, not need.
#ifndef D_CFG_ARENA_MAX_REGION_BYTES
    #define D_CFG_ARENA_MAX_REGION_BYTES (16 * 1024 * 1024)
#endif  // D_CFG_ARENA_MAX_REGION_BYTES

// 3.1.3
// D_CFG_ARENA_REGION_ALIGN
//   configuration: the alignment an arena requests its regions at; 0, the
// default, for the configured default alignment. A page or a cache line buys
// an arena whose every region is page-aligned, for a mapping-backed source,
// or keeps two arenas off each other's cache lines.
#ifndef D_CFG_ARENA_REGION_ALIGN
    #define D_CFG_ARENA_REGION_ALIGN 0
#endif  // D_CFG_ARENA_REGION_ALIGN


//==============================================================================
// 4.  MARKS AND REWIND
//==============================================================================

// 4.1    Marks
//------------------------------------------------------------------------------
// 4.1.1
// D_CFG_ARENA_MARKS
//   configuration: 1 builds mark and rewind, which make an arena a stack:
// take a mark, allocate freely, rewind, and every byte since the mark is the
// arena's again, with no record kept per allocation. The caller holds a
// mark, so this adds no field, only the two functions. 1 by default, or
// D_CFG_MEM_ALL's value where that is set.
#ifndef D_CFG_ARENA_MARKS
    #ifdef D_CFG_MEM_ALL
        #define D_CFG_ARENA_MARKS D_CFG_MEM_ALL
    #else
        #define D_CFG_ARENA_MARKS 1
    #endif  // D_CFG_MEM_ALL
#endif  // D_CFG_ARENA_MARKS

// 4.1.2
// D_CFG_ARENA_VALIDATE_MARKS
//   configuration: 1 makes rewind check that a mark names a region of the
// arena being rewound, a walk of the chain that refuses the mistake which
// otherwise corrupts two arenas without a sign: rewinding one with
// another's mark. Follows D_CFG_TESTING.
#ifndef D_CFG_ARENA_VALIDATE_MARKS
    #if D_CFG_IS_ON(D_CFG_TESTING)
        #define D_CFG_ARENA_VALIDATE_MARKS 1
    #else
        #define D_CFG_ARENA_VALIDATE_MARKS 0
    #endif
#endif  // D_CFG_ARENA_VALIDATE_MARKS


//==============================================================================
// 5.  OPTIONAL CAPABILITIES
//==============================================================================

// 5.1    Capabilities
//------------------------------------------------------------------------------
// 5.1.1
// D_CFG_ARENA_LAST_ALLOC
//   configuration: 1 remembers the most recent allocation, which builds
// d_arena_extend (grow it in place while it is still at the top of its
// region) and d_arena_pop_last (give it back). It adds two fields, and is
// worth them for a growable buffer built on an arena, whose appends then
// grow in place. 0 by default, or D_CFG_MEM_ALL's value where that is set.
#ifndef D_CFG_ARENA_LAST_ALLOC
    #ifdef D_CFG_MEM_ALL
        #define D_CFG_ARENA_LAST_ALLOC D_CFG_MEM_ALL
    #else
        #define D_CFG_ARENA_LAST_ALLOC 0
    #endif  // D_CFG_MEM_ALL
#endif  // D_CFG_ARENA_LAST_ALLOC

// 5.1.2
// D_CFG_ARENA_OWNS
//   configuration: 1 builds d_arena_owns, which says whether a pointer came
// from an arena by walking its regions: a diagnostic, never on the
// allocation path. 1 by default, or D_CFG_MEM_ALL's value where that is set.
#ifndef D_CFG_ARENA_OWNS
    #ifdef D_CFG_MEM_ALL
        #define D_CFG_ARENA_OWNS D_CFG_MEM_ALL
    #else
        #define D_CFG_ARENA_OWNS 1
    #endif  // D_CFG_MEM_ALL
#endif  // D_CFG_ARENA_OWNS

// 5.1.3
// D_CFG_ARENA_AS_SOURCE
//   configuration: 1 builds d_arena_as_source, which presents an arena as a
// dj_mem_source, so that a pool or a slab can draw its blocks from it: one
// upstream call, and a pool and three arenas carved from it, become a
// configuration rather than a design. It costs one static table and three
// small functions. 1 by default, or D_CFG_MEM_ALL's value where that is set.
#ifndef D_CFG_ARENA_AS_SOURCE
    #ifdef D_CFG_MEM_ALL
        #define D_CFG_ARENA_AS_SOURCE D_CFG_MEM_ALL
    #else
        #define D_CFG_ARENA_AS_SOURCE 1
    #endif  // D_CFG_MEM_ALL
#endif  // D_CFG_ARENA_AS_SOURCE


//==============================================================================
// 6.  VALIDATION
//==============================================================================

// 6.1    Ranges
//------------------------------------------------------------------------------
// each knob is checked once it holds its value: a flag is 0 or 1, the
// policy names one of its three values, and the geometry is consistent.
#if ( (!D_CFG_IS_ON(D_CFG_ARENA_CHAIN)) &&                                    \
      (!D_CFG_IS_OFF(D_CFG_ARENA_CHAIN)) )
    #error "D_CFG_ARENA_CHAIN must be 0 or 1"
#endif

#if !D_CFG_IS_INT_LITERAL(D_CFG_ARENA_GROWTH)
    #error "D_CFG_ARENA_GROWTH must name one of its values; a misspelled "     \
           "name would read as 0"
#endif

#if ( (D_CFG_NORM(D_CFG_ARENA_GROWTH) < D_CFG_ARENA_GROWTH_FIXED) ||          \
      (D_CFG_NORM(D_CFG_ARENA_GROWTH) > D_CFG_ARENA_GROWTH_EXPONENTIAL) )
    #error "D_CFG_ARENA_GROWTH must be _FIXED, _LINEAR or _EXPONENTIAL"
#endif

#if ( (!D_CFG_IS_ON(D_CFG_ARENA_GROWTH_RUNTIME)) &&                           \
      (!D_CFG_IS_OFF(D_CFG_ARENA_GROWTH_RUNTIME)) )
    #error "D_CFG_ARENA_GROWTH_RUNTIME must be 0 or 1"
#endif

#if (D_CFG_NORM(D_CFG_ARENA_GROWTH_DEN) < 1)
    #error "D_CFG_ARENA_GROWTH_DEN must be >= 1"
#endif

#if (D_CFG_NORM(D_CFG_ARENA_GROWTH_NUM) < D_CFG_NORM(D_CFG_ARENA_GROWTH_DEN))
    #error "D_CFG_ARENA_GROWTH_NUM/_DEN must be a ratio of 1 or more"
#endif

#if (D_CFG_NORM(D_CFG_ARENA_REGION_BYTES) < 1)
    #error "D_CFG_ARENA_REGION_BYTES must be >= 1"
#endif

#if ( (D_CFG_NORM(D_CFG_ARENA_MAX_REGION_BYTES) != 0) &&                      \
      (D_CFG_NORM(D_CFG_ARENA_MAX_REGION_BYTES) <                             \
           D_CFG_NORM(D_CFG_ARENA_REGION_BYTES)) )
    #error "D_CFG_ARENA_MAX_REGION_BYTES must be 0 or >= _REGION_BYTES"
#endif

#if ( (D_CFG_NORM(D_CFG_ARENA_REGION_ALIGN) != 0) &&                          \
      ( (D_CFG_NORM(D_CFG_ARENA_REGION_ALIGN) &                               \
         (D_CFG_NORM(D_CFG_ARENA_REGION_ALIGN) - 1)) != 0 ) )
    #error "D_CFG_ARENA_REGION_ALIGN must be 0 or a power of two"
#endif

#if ( (!D_CFG_IS_ON(D_CFG_ARENA_MARKS)) &&                                    \
      (!D_CFG_IS_OFF(D_CFG_ARENA_MARKS)) )
    #error "D_CFG_ARENA_MARKS must be 0 or 1"
#endif

#if ( (!D_CFG_IS_ON(D_CFG_ARENA_VALIDATE_MARKS)) &&                           \
      (!D_CFG_IS_OFF(D_CFG_ARENA_VALIDATE_MARKS)) )
    #error "D_CFG_ARENA_VALIDATE_MARKS must be 0 or 1"
#endif

#if ( (!D_CFG_IS_ON(D_CFG_ARENA_LAST_ALLOC)) &&                               \
      (!D_CFG_IS_OFF(D_CFG_ARENA_LAST_ALLOC)) )
    #error "D_CFG_ARENA_LAST_ALLOC must be 0 or 1"
#endif

#if ( (!D_CFG_IS_ON(D_CFG_ARENA_OWNS)) &&                                     \
      (!D_CFG_IS_OFF(D_CFG_ARENA_OWNS)) )
    #error "D_CFG_ARENA_OWNS must be 0 or 1"
#endif

#if ( (!D_CFG_IS_ON(D_CFG_ARENA_AS_SOURCE)) &&                                \
      (!D_CFG_IS_OFF(D_CFG_ARENA_AS_SOURCE)) )
    #error "D_CFG_ARENA_AS_SOURCE must be 0 or 1"
#endif


//==============================================================================
// 7.  DERIVED VALUES
//==============================================================================
// what arena.h and arena.c read: each knob normalized, the geometry as
// dj_mem_size values, and the two knobs that depend on others forced off with
// them, so that arena.c never tests two knobs at once.

// 7.1    The chain and the policy
//------------------------------------------------------------------------------
// 7.1.1
// D_INTERNAL_ARENA_CHAIN
//   macro: 1 when an arena may hold more than one region; read by arena.h for
// the structs' shape and by arena.c for the chain.
#define D_INTERNAL_ARENA_CHAIN D_CFG_NORM(D_CFG_ARENA_CHAIN)

// 7.1.2
// D_INTERNAL_ARENA_GROWTH_RUNTIME
//   macro: 1 when the growth policy is a field of each arena. Forced off
// without chaining, since an arena that never grows has no policy to carry.
#if ( (D_CFG_IS_ON(D_CFG_ARENA_CHAIN)) &&                                     \
      (D_CFG_IS_ON(D_CFG_ARENA_GROWTH_RUNTIME)) )
    #define D_INTERNAL_ARENA_GROWTH_RUNTIME 1
#else
    #define D_INTERNAL_ARENA_GROWTH_RUNTIME 0
#endif

// 7.1.3
// D_INTERNAL_ARENA_GROWTH
//   macro: the compile-time growth policy: the default where the policy is a
// field, and the only one where it is not.
#define D_INTERNAL_ARENA_GROWTH D_CFG_NORM(D_CFG_ARENA_GROWTH)

// 7.2    The steps and the geometry
//------------------------------------------------------------------------------
// 7.2.1
// D_INTERNAL_ARENA_GROWTH_NUM
//   macro: the exponential ratio's numerator, as a dj_mem_size.
#define D_INTERNAL_ARENA_GROWTH_NUM ((dj_mem_size)(D_CFG_ARENA_GROWTH_NUM))

// 7.2.2
// D_INTERNAL_ARENA_GROWTH_DEN
//   macro: the exponential ratio's denominator, as a dj_mem_size.
#define D_INTERNAL_ARENA_GROWTH_DEN ((dj_mem_size)(D_CFG_ARENA_GROWTH_DEN))

// 7.2.3
// D_INTERNAL_ARENA_GROWTH_STEP
//   macro: the linear increment, as a dj_mem_size, with its 0 resolved to
// the default region size, so arena.c reads a number.
#if (D_CFG_NORM(D_CFG_ARENA_GROWTH_STEP) == 0)
    #define D_INTERNAL_ARENA_GROWTH_STEP                                      \
        ((dj_mem_size)(D_CFG_ARENA_REGION_BYTES))
#else
    #define D_INTERNAL_ARENA_GROWTH_STEP                                      \
        ((dj_mem_size)(D_CFG_ARENA_GROWTH_STEP))
#endif

// 7.2.4
// D_INTERNAL_ARENA_REGION_BYTES
//   macro: the default first-region payload, as a dj_mem_size.
#define D_INTERNAL_ARENA_REGION_BYTES ((dj_mem_size)(D_CFG_ARENA_REGION_BYTES))

// 7.2.5
// D_INTERNAL_ARENA_MAX_REGION
//   macro: the ceiling on a proposed region, as a dj_mem_size; 0 for none.
#define D_INTERNAL_ARENA_MAX_REGION                                           \
    ((dj_mem_size)(D_CFG_ARENA_MAX_REGION_BYTES))

// 7.2.6
// D_INTERNAL_ARENA_REGION_ALIGN
//   macro: the region alignment, as a dj_mem_size; 0 for the default.
#define D_INTERNAL_ARENA_REGION_ALIGN ((dj_mem_size)(D_CFG_ARENA_REGION_ALIGN))

// 7.3    The capabilities
//------------------------------------------------------------------------------
// 7.3.1
// D_INTERNAL_ARENA_MARKS
//   macro: 1 when mark and rewind are built.
#define D_INTERNAL_ARENA_MARKS D_CFG_NORM(D_CFG_ARENA_MARKS)

// 7.3.2
// D_INTERNAL_ARENA_VALIDATE_MARKS
//   macro: 1 when rewind checks that a mark names a region of its arena;
// forced off without marks.
#if ( (D_CFG_IS_ON(D_CFG_ARENA_MARKS)) &&                                     \
      (D_CFG_IS_ON(D_CFG_ARENA_VALIDATE_MARKS)) )
    #define D_INTERNAL_ARENA_VALIDATE_MARKS 1
#else
    #define D_INTERNAL_ARENA_VALIDATE_MARKS 0
#endif

// 7.3.3
// D_INTERNAL_ARENA_LAST_ALLOC
//   macro: 1 when the most recent allocation is remembered.
#define D_INTERNAL_ARENA_LAST_ALLOC D_CFG_NORM(D_CFG_ARENA_LAST_ALLOC)

// 7.3.4
// D_INTERNAL_ARENA_OWNS
//   macro: 1 when d_arena_owns is built.
#define D_INTERNAL_ARENA_OWNS D_CFG_NORM(D_CFG_ARENA_OWNS)

// 7.3.5
// D_INTERNAL_ARENA_AS_SOURCE
//   macro: 1 when d_arena_as_source is built.
#define D_INTERNAL_ARENA_AS_SOURCE D_CFG_NORM(D_CFG_ARENA_AS_SOURCE)


#endif  // DJINTERP_CONFIG_C_MEMORY_CFG_ARENA_H
