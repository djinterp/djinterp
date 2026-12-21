/*******************************************************************************
* djinterp [desc]                                                   mem_desc.hpp
*
*   The C++ face of desc's describers of memory's types (desc/of/mem_desc.h):
* units<T> and type_name<T> for the arena, the pool, a memory source, a
* memory block and an allocation tally, so describe(arena) is the arena's
* description. Built where the C describers are (D_CFG_DESC_OF_MEMORY);
* from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(arena) is the arena's description at desc.ring;
* describe(pool, D_DESC_RING_DETAILED) is a pool's at the detailed ring.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_MEMORY (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/mem_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.11.23
*                                                            revised: 2026.12.21
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  Memory's types
         1.  units<dj_arena>
         2.  units<dj_pool>
         3.  units<dj_mem_source>
         4.  units<dj_mem_block>
         5.  units<dj_mem_stats>
*/

#ifndef DJINTERP_DESC_OF_MEM_DESC_HPP
#define DJINTERP_DESC_OF_MEM_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                   // D_DESC_OF_UNITS
#include "../../../c/desc/of/mem_desc.h"   // the describers

#if D_INTERNAL_DESC_OF_MEMORY


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    Memory's types
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_arena>
//   trait: an arena's units and name, from its C description.
D_DESC_OF_UNITS(dj_arena);

// 1.1.2
// units<dj_pool>
//   trait: a pool's units and name, from its C description.
D_DESC_OF_UNITS(dj_pool);

// 1.1.3
// units<dj_mem_source>
//   trait: a memory source's units and name, from its C description.
D_DESC_OF_UNITS(dj_mem_source);

// 1.1.4
// units<dj_mem_block>
//   trait: a block's units and name, from its C description.
D_DESC_OF_UNITS(dj_mem_block);

// 1.1.5
// units<dj_mem_stats>
//   trait: an allocator tally's units and name, from its C description.
D_DESC_OF_UNITS(dj_mem_stats);

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_MEMORY


#endif  // DJINTERP_DESC_OF_MEM_DESC_HPP
