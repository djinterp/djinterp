/*******************************************************************************
* djinterp [memory]                                                   memory.hpp
*
* The memory subframework's C++ face in one header: the C core (through
* memory.h) and every C++ face over it. See memory.h for the shape of the
* subframework; this header adds only the wrappers, which add only lifetime
* and notation. The faces add this, and nothing more:
*
*   DArena, DRawPool, DPool<T>   lifetime. Construction initializes,
*                                destruction releases. Every other member
*                                forwards to the kernel.
*
*   DPool<T>::create, destroy    OBJECT lifetime. The one genuine capability
*                                the kernel cannot have: it deals in raw slots
*                                and cannot know one holds an object, so it
*                                can never run a constructor or a destructor.
*
*   DArenaScope                  a mark and rewind that cannot be skipped by
*                                an early return or an exception.
*
*   DPoolAllocator<T>            Allocator conformance, which has no C
*   DArenaAllocator<T>           counterpart because C has no Allocator.
*
*   Every wrapper's size is asserted equal to its kernel's. See
* AGENT_README.md section 6 for why that is a test rather than a convention.
*   It compiles at C++11, C++14, C++17, C++20, C++23 and C++26.
*
* HOW TO USE
* ----------
*   Include it when a translation unit wants the whole memory subframework in
* C++; include one face's header (pool.hpp, arena.hpp, mem_source.hpp) when it
* wants one.
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   Every C module's (cfg_mem_common.h, cfg_mem_source.h, cfg_pool.h,
* cfg_arena.h), as memory.h reads them.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/cpp/memory/memory.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.08.13
*                                                            revised: 2026.12.21
*******************************************************************************/

#ifndef DJINTERP_MEMORY_HPP
#define DJINTERP_MEMORY_HPP 1

// floor, for now: below C++11 this file is empty, rather than an error (round
// 2's rule). The owner's ruling: compile at every level first; port down only
// where something needs it.
#include "../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp - the C core first, then the faces over it
#include "../../c/memory/memory.h"      // the C core
#include "./mem_common.hpp"              // DMemSize, DMemStatus, DMemBlock
#include "./mem_source.hpp"              // DMemorySource and the sources
#include "./arena.hpp"                   // DArena
#include "./pool.hpp"                    // DRawPool, DPool, DPoolHandle
#include "./pool_allocator.hpp"          // DPoolAllocator, DArenaAllocator
#include "./memory_strategy_common.hpp"  // is_memory_strategy and kin
#include "./memory_strategy.hpp"         // the four strategies

#endif  // floor, for now


#endif  // DJINTERP_MEMORY_HPP
