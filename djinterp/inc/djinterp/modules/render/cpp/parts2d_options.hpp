/*******************************************************************************
* djinterp [render]                                          parts2d_options.hpp
*
* How the parts of a whole are drawn: parts2d.hpp's options, in a header of
* their own.
*
* HOW TO USE
* ----------
*     DParts2DOptions options;
*
*     options.way = D_PARTS2D_WAY_BAR;
*     whole.lay(chart, parts, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/parts2d_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/parts2d_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How parts are drawn
         1.  DParts2DOptions
*/

#ifndef DJINTERP_RENDER_PARTS2D_OPTIONS_HPP
#define DJINTERP_RENDER_PARTS2D_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/parts2d_options.h"  // dj_parts2d_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How parts are drawn
//------------------------------------------------------------------------------
// 1.1.1
// DParts2DOptions
//   struct: how parts are drawn: the C one, begun with its defaults.
struct DParts2DOptions : public ::dj_parts2d_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DParts2DOptions() D_NOEXCEPT
    {
        ::d_parts2d_options_init(this);
    }
};

static_assert(sizeof(DParts2DOptions) == sizeof( ::dj_parts2d_options),
              "a DParts2DOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PARTS2D_OPTIONS_HPP
