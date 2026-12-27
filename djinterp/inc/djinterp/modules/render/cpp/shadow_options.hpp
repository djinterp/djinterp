/*******************************************************************************
* djinterp [render]                                           shadow_options.hpp
*
* The options of a shadow map: how fine it is, and how it is read.
*   make_shadow_map and make_shadow_maps (shadow.hpp) take them; what draws a
* picture reads the maps they made and needs none. They live here, in a file of
* their own, as a header's options do when a caller fills them in.
*
* HOW TO USE
* ----------
*   Make a DShadowOptions, change what differs from its defaults, and pass it to
* make_shadow_map or make_shadow_maps.
*
* OPTIONS
* -------
*   DShadowOptions: the map's side in pixels (640), how far behind what a map
* holds a point must lie to be in its shadow (0, for a share of the scene's
* size), and how far apart, in pixels, the nine places lie that soften an edge
* (1.2).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/shadow_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_RENDER_SHADOW_OPTIONS_HPP
#define DJINTERP_RENDER_SHADOW_OPTIONS_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
namespace render3d
{

// DShadowOptions
//   struct: how shadow maps are made and read. m_bias is in the scene's units;
// 0 takes 1 / 280 of the radius of the ball around the scene.
template<typename Type = double>
struct DShadowOptions
{
    std::size_t m_size = 640;
    Type        m_bias = static_cast<Type>(0);
    Type        m_blur = static_cast<Type>(1.2);
};

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SHADOW_OPTIONS_HPP
