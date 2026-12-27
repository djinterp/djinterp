/*******************************************************************************
* djinterp [render]                                             draw_options.hpp
*
* The options of a picture.
*   draw (draw.hpp) takes them. They live here, in a file of their own, as a
* header's options do when a caller fills them in.
*
* HOW TO USE
* ----------
*   Make a DDrawOptions, change what differs from its defaults, and pass it to
* draw.
*
* OPTIONS
* -------
*   DDrawOptions: whether surfaces shine (they do), and how far a place is
* lifted off its surface before it is looked up in a shadow map (0, for twice
* the map's bias: with that a surface that a lamp grazes does not shade itself).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/draw_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_RENDER_DRAW_OPTIONS_HPP
#define DJINTERP_RENDER_DRAW_OPTIONS_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
namespace render3d
{

// DDrawOptions
//   struct: how a picture is drawn. m_lift is in the scene's units.
template<typename Type = double>
struct DDrawOptions
{
    bool m_gloss = true;
    Type m_lift  = static_cast<Type>(0);
};

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_DRAW_OPTIONS_HPP
