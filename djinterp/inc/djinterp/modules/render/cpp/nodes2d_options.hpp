/*******************************************************************************
* djinterp [render]                                          nodes2d_options.hpp
*
* How nodes with sockets are laid out and shown, and the sizes they are made in:
* nodes2d.hpp's options, in a header of their own.
*
* HOW TO USE
* ----------
*     DNodes2DOptions options;
*
*     options.layout    = D_NODES2D_LAYOUT_LAYERED;
*     options.sizes.row = 24.0;
*     DNodes2D graph(nodes, links, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/nodes2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/nodes2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How nodes are laid out and shown
         1.  DNodes2DOptions
*/

#ifndef DJINTERP_RENDER_NODES2D_OPTIONS_HPP
#define DJINTERP_RENDER_NODES2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/nodes2d_options.h"  // dj_nodes2d_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How nodes are laid out and shown
//------------------------------------------------------------------------------
// 1.1.1
// DNodes2DOptions
//   struct: how nodes are laid out and shown: the C one, begun with its
// defaults.
struct DNodes2DOptions : public ::dj_nodes2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DNodes2DOptions() D_NOEXCEPT
    {
        ::d_nodes2d_options_init(this);
    }
};

static_assert(sizeof(DNodes2DOptions) == sizeof( ::dj_nodes2d_options),
              "a DNodes2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_NODES2D_OPTIONS_HPP
