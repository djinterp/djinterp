/*******************************************************************************
* djinterp [memory]                                                     memory.h
*
* The memory subframework's C face in one header: the shared vocabulary and
* every allocator, in the order they depend on each other. Include it when a
* translation unit wants the whole subframework, or one allocator's header when
* it wants that one: each is self-contained and includes only what it needs.
*   The headers build on each other:
*
*   mem_common      the alphabet: the counter type, the status set, the block
*                   view, alignment arithmetic, accounting, poison and guard
*                   bands. Allocates nothing.
*        |
*   mem_source      where bytes come from: two pointers and four contract
*                   clauses. Built in: system (malloc), buffer (the caller's
*                   own memory, no heap at all), null (refuses, so "this
*                   subsystem does not allocate" becomes a test) and counting
*                   (a decorator that measures what passes through).
*        |
*        +---- arena     a pointer that moves forward. Mark and rewind make it
*        |               a stack allocator; chaining keeps every pointer it
*        |               ever handed out valid across growth.
*        |
*        +---- pool      one slot size, three release policies. Generational
*                        handles turn use-after-free from silent corruption
*                        into a checked failure.
*
*   d_arena_as_source closes the loop: an arena is a source, so a pool can be
* carved out of one, and the whole graph freed by one d_arena_release.
*   A program that includes this header compiles and links mem_common.c,
* mem_source.c, arena.c and pool.c. The face is C99, C11, C17 and C23, and
* C++11 through C++26.
*
* HOW TO USE
* ----------
*   Include it when a translation unit wants the whole memory subframework;
* include one allocator's header (arena.h, pool.h, mem_source.h) when it wants
* one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Every module's: cfg_mem_common.h's presets and shared knobs, and the
* allocators' own (cfg_mem_source.h, cfg_pool.h, cfg_arena.h). Set a knob with
* -D, or in cfg_custom.h, before any djinterp header.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/c/memory/memory.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_C_MEMORY_H
#define DJINTERP_C_MEMORY_H 1

// djinterp, in the order they depend on each other
#include "./mem_common.h"  // the vocabulary
#include "./mem_source.h"  // the supply
#include "./arena.h"       // the bump arena
#include "./pool.h"        // the fixed-size pool


#endif  // DJINTERP_C_MEMORY_H
