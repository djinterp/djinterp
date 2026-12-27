/*******************************************************************************
* djinterp [render]                                        diagram2d_options.hpp
*
* How a diagram is laid out: diagram2d.hpp's options, in a header of their own.
*
* HOW TO USE
* ----------
*     DDiagram2DOptions options(D_GRAPH_LAYOUT_TREE, D_GRAPH_LAYOUT_DOWN);
*
*     options.arrows = false;
*     DDiagram2D diagram(nodes, links, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/diagram2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/diagram2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a diagram is laid out
         1.  DDiagram2DOptions
*/

#ifndef DJINTERP_RENDER_DIAGRAM2D_OPTIONS_HPP
#define DJINTERP_RENDER_DIAGRAM2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/diagram2d_options.h"  // dj_diagram2d_options
#include "../../../c/container/graph/graph_layout_options.h"  // dj_graph_layout_kind


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a diagram is laid out
//------------------------------------------------------------------------------
// 1.1.1
// DDiagram2DOptions
//   struct: how a diagram is laid out: the C one, begun with its defaults.
struct DDiagram2DOptions : public ::dj_diagram2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DDiagram2DOptions() D_NOEXCEPT
    {
        ::d_diagram2d_options_init(this);
    }

    /**
     * @brief Sets the options to those that go well with a layout.
     *
     * @param[in] _kind       what places the nodes.
     * @param[in] _direction  the way it runs, where it runs one way.
     */
    explicit
    DDiagram2DOptions(
        ::dj_graph_layout_kind      _kind,
        ::dj_graph_layout_direction _direction = ::D_GRAPH_LAYOUT_RIGHT
    ) D_NOEXCEPT
    {
        ::d_diagram2d_options_init(this);
        ::d_diagram2d_options_of_layout(this,
                                        _kind,
                                        _direction);
    }
};

static_assert(sizeof(DDiagram2DOptions) == sizeof( ::dj_diagram2d_options),
              "a DDiagram2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_DIAGRAM2D_OPTIONS_HPP
