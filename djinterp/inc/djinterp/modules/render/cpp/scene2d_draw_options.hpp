/*******************************************************************************
* djinterp [render]                                     scene2d_draw_options.hpp
*
* How a scene is drawn as pixels: scene2d_draw.hpp's options, in a header of
* their own.
*
* HOW TO USE
* ----------
*     DScene2DDrawOptions options;
*
*     options.scale = 2.0;
*     std::vector<std::uint8_t> file = png(scene, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/scene2d_draw_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/scene2d_draw_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a scene is drawn
         1.  DScene2DDrawOptions
*/

#ifndef DJINTERP_RENDER_SCENE2D_DRAW_OPTIONS_HPP
#define DJINTERP_RENDER_SCENE2D_DRAW_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/scene2d_draw_options.h"  // dj_scene2d_draw_options


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a scene is drawn
//------------------------------------------------------------------------------
// 1.1.1
// DScene2DDrawOptions
//   struct: how a scene is drawn: the C one, begun with its defaults.
struct DScene2DDrawOptions : public ::dj_scene2d_draw_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DScene2DDrawOptions() D_NOEXCEPT
    {
        ::d_scene2d_draw_options_init(this);
    }
};

static_assert(sizeof(DScene2DDrawOptions) == sizeof( ::dj_scene2d_draw_options),
              "a DScene2DDrawOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SCENE2D_DRAW_OPTIONS_HPP
