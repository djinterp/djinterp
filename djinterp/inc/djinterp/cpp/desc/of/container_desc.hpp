/*******************************************************************************
* djinterp [desc]                                             container_desc.hpp
*
*   The C++ face of desc's describers of the containers' types
* (desc/of/container_desc.h): units<T> and type_name<T> for a registry, an
* enum map and a pointer vector, so describe(registry) is the registry's
* description. Built where the C describers are (D_CFG_DESC_OF_CONTAINER);
* from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(registry) is a registry at desc.ring;
* describe(map, D_DESC_RING_SENTENCE) is an enum map in a sentence.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF and D_CFG_DESC_OF_CONTAINER (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/container_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.28
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  The containers' types
         1.  units<dj_registry>
         2.  units<dj_min_enum_map>
         3.  units<dj_ptr_vector>
*/

#ifndef DJINTERP_DESC_OF_CONTAINER_DESC_HPP
#define DJINTERP_DESC_OF_CONTAINER_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                        // D_DESC_OF_UNITS
#include "../../../c/desc/of/container_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_CONTAINER


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    The containers' types
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_registry>
//   trait: a registry's units and name, from its C description.
D_DESC_OF_UNITS(dj_registry);

// 1.1.2
// units<dj_min_enum_map>
//   trait: an enum map's units and name, from its C description.
D_DESC_OF_UNITS(dj_min_enum_map);

// 1.1.3
// units<dj_ptr_vector>
//   trait: a pointer vector's units and name, from its C description.
D_DESC_OF_UNITS(dj_ptr_vector);

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_CONTAINER


#endif  // DJINTERP_DESC_OF_CONTAINER_DESC_HPP
