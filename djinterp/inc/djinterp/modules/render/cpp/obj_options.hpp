/*******************************************************************************
* djinterp [render]                                              obj_options.hpp
*
* The options of an OBJ file.
*   to_obj (obj.hpp) takes them. They live here, in a file of their own, as a
* header's options do when a caller fills them in.
*
* HOW TO USE
* ----------
*   Make a DObjOptions, change what differs from its defaults, and pass it to
* to_obj.
*
* OPTIONS
* -------
*   DObjOptions: a comment for the file's first line (none), the name of the
* material file (scene.mtl), and into how many steps each channel of a tint is
* cut (16), since every step in use is a material of its own.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/obj_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.23
*                                                            revised: 2026.12.23
*******************************************************************************/

#ifndef DJINTERP_RENDER_OBJ_OPTIONS_HPP
#define DJINTERP_RENDER_OBJ_OPTIONS_HPP 1

#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root


NS_DJINTERP
namespace render3d
{

// DObjOptions
//   struct: how an OBJ file is written. m_note is one line, without its #, and
// m_library the name the file calls its material file by; m_steps counts from
// black to white, so a tint is off by half a step at most.
struct DObjOptions
{
    std::string m_note;
    std::string m_library = "scene.mtl";
    std::size_t m_steps   = 16;
};

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_OBJ_OPTIONS_HPP
