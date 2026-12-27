/*******************************************************************************
* djinterp [render]                                             bake_options.hpp
*
* The options of a bake: how many rays, how far they count, and how the result
* is smoothed.
*   bake_seen (bake.hpp) takes them. They live here, in a file of their own, as
* a header's options do when a caller fills them in.
*
* HOW TO USE
* ----------
*   Make a DBakeOptions, change what differs from its defaults, and pass it to
* bake_seen.
*
* OPTIONS
* -------
*   DBakeOptions: the rays into the room (128) and to each lamp (10); a crease's
* strength (0, for none) and how near something must be to make one; the least
* distances that count (0, for shares of the scene's size); the light the
* darkest direction still gives (0.02); and how often the result is smoothed
* (2).
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/bake_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_RENDER_BAKE_OPTIONS_HPP
#define DJINTERP_RENDER_BAKE_OPTIONS_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
namespace render3d
{

// DBakeOptions
//   struct: how a mesh's view of the light is worked out. m_lift is how far off
// the surface rays start, and m_detail how near a hit may lie at most without
// counting, for what is finer than the mesh can show; both are in the scene's
// units, and 0 takes 1 / 3500 and 1 / 175 of the scene's size.
template<typename Type = double>
struct DBakeOptions
{
    std::size_t m_room_rays    = 128;
    std::size_t m_lamp_rays    = 10;
    std::size_t m_smooth       = 2;
    Type        m_crease       = static_cast<Type>(0);
    Type        m_crease_reach = static_cast<Type>(0);
    Type        m_lift         = static_cast<Type>(0);
    Type        m_detail       = static_cast<Type>(0);
    Type        m_dark         = static_cast<Type>(0.02);
};

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_BAKE_OPTIONS_HPP
