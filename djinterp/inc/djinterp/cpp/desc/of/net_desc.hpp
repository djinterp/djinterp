/*******************************************************************************
* djinterp [desc]                                                   net_desc.hpp
*
*   The C++ face of desc's describers of net's common types
* (desc/of/net_desc.h): units<T> and type_name<T> for an endpoint, an I/O
* result, a parsed URL and a pipe's byte ring, so describe(endpoint) is the
* endpoint's description. What it shows of a URL's password and query is the
* C describers' to say (D_CFG_DESC_OF_NET_SECRETS). Built where the C
* describers are (D_CFG_DESC_OF_NET); from C++98.
*
* HOW TO USE
* ----------
*   djinterp::desc::describe(endpoint) is an endpoint at desc.ring;
* describe(url, D_DESC_RING_DETAILED) is a URL in detail.
*
* OPTIONS
* -------
*   desc's own, as for the C describers.
*
* CONFIGURATION
* -------------
*   D_CFG_DESC_OF, D_CFG_DESC_OF_NET and D_CFG_DESC_OF_NET_SECRETS
* (cfg_desc_of.h).
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/desc/of/net_desc.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.22
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  UNITS
    -----
    1.  net's common types
         1.  units<dj_net_endpoint>
         2.  units<dj_net_io_result>
         3.  units<dj_net_url>
         4.  units<dj_net_ring>
*/

#ifndef DJINTERP_DESC_OF_NET_DESC_HPP
#define DJINTERP_DESC_OF_NET_DESC_HPP 1

// djinterp
#include "./desc_of.hpp"                  // D_DESC_OF_UNITS
#include "../../../c/desc/of/net_desc.h"  // the describers

#if D_INTERNAL_DESC_OF_NET


NS_DJINTERP
D_NAMESPACE(desc)


//==============================================================================
// 1.  UNITS
//==============================================================================

// 1.1    net's common types
//------------------------------------------------------------------------------
// 1.1.1
// units<dj_net_endpoint>
//   trait: a network endpoint's units and name, from its C description.
D_DESC_OF_UNITS(dj_net_endpoint);

// 1.1.2
// units<dj_net_io_result>
//   trait: an I/O result's units and name, from its C description.
D_DESC_OF_UNITS(dj_net_io_result);

// 1.1.3
// units<dj_net_url>
//   trait: a URL's units and name, from its C description.
D_DESC_OF_UNITS(dj_net_url);

// 1.1.4
// units<dj_net_ring>
//   trait: a byte ring's units and name, from its C description.
D_DESC_OF_UNITS(dj_net_ring);

NS_END  // desc
NS_END  // djinterp

#endif  // D_INTERNAL_DESC_OF_NET


#endif  // DJINTERP_DESC_OF_NET_DESC_HPP
