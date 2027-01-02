/*******************************************************************************
* djinterp [container]                                  graph_layout_options.hpp
*
*   How a DGraph is laid out: graph_layout.hpp's options, in a header of their
* own. They are the C face's (c/container/graph/graph_layout_options.h), with
* its defaults in place from the start; every field, and every value one takes,
* is described there.
*
* HOW TO USE
* ----------
*     #include "djinterp/cpp/container/graph/graph_layout_options.hpp"
*
*     djinterp::DGraphLayoutOptions options(D_GRAPH_LAYOUT_RADIAL);
*
*     options.gap = 12.0;
*   then hand them to graph_layout.hpp's graph_layout, or, being the C options,
* to d_graph_layout_new.
*
* OPTIONS
* -------
*   DGraphLayoutOptions: dj_graph_layout_options' fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. It compiles from C++98; what uses it
* links the C layouts.
*
*
* requires:  C++98 <--> C++26
* path:      /inc/djinterp/cpp/container/graph/graph_layout_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.28
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  What a layout is made with
         1.  DGraphLayoutOptions
*/

#ifndef DJINTERP_CONTAINER_GRAPH_LAYOUT_OPTIONS_HPP
#define DJINTERP_CONTAINER_GRAPH_LAYOUT_OPTIONS_HPP 1

// djinterp
#include "../../djinterp.hpp"                                 // framework root
#include "../../../c/container/graph/graph_layout_options.h"  // the C options


NS_DJINTERP


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    What a layout is made with
//------------------------------------------------------------------------------
// 1.1.1
// DGraphLayoutOptions
//   struct: how a graph is laid out: the C options, with their defaults in
// place. It adds nothing to them, so one is the other.
struct DGraphLayoutOptions : public ::dj_graph_layout_options
{
    /**
     * @brief Takes the defaults, but for the kind and the direction given.
     *
     * @param[in] _kind       what decides where a node goes.
     * @param[in] _direction  the way links run.
     */
    explicit
    DGraphLayoutOptions(
        ::dj_graph_layout_kind      _kind      = D_GRAPH_LAYOUT_LAYERED,
        ::dj_graph_layout_direction _direction = D_GRAPH_LAYOUT_RIGHT
    )
    {
        ::d_graph_layout_options_init(this);
        kind      = _kind;
        direction = _direction;
    }
};

NS_END  // djinterp


#endif  // DJINTERP_CONTAINER_GRAPH_LAYOUT_OPTIONS_HPP
