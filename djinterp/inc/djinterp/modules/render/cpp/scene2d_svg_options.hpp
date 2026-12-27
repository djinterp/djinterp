/*******************************************************************************
* djinterp [render]                                      scene2d_svg_options.hpp
*
* How a scene is written as SVG: scene2d_svg.hpp's options, in a header of their
* own.
*
* HOW TO USE
* ----------
*     DScene2DSvgOptions options;
*
*     options.named_by(names);  // names(number) gives a const char*
*     options.themable = true;
*     std::string text = svg(scene, options);
*
* OPTIONS
* -------
*   What this is, described field by field in c/scene2d_svg_options.h.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/scene2d_svg_options.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  OPTIONS
    -------
    1.  How a scene is written
         1.  DScene2DSvgOptions
*/

#ifndef DJINTERP_RENDER_SCENE2D_SVG_OPTIONS_HPP
#define DJINTERP_RENDER_SCENE2D_SVG_OPTIONS_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/scene2d_svg_options.h"  // dj_scene2d_svg_options
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  OPTIONS
//==============================================================================

// 1.1    How a scene is written
//------------------------------------------------------------------------------
// 1.1.1
// DScene2DSvgOptions
//   struct: how a scene is written: the C one, begun with its defaults.
struct DScene2DSvgOptions : public ::dj_scene2d_svg_options
{
    /**
     * @brief Sets the options to their defaults.
     */
    DScene2DSvgOptions() D_NOEXCEPT
    {
        ::d_scene2d_svg_options_init(this);
    }

    /**
     * @brief Says what a scene's numbers are called.
     *
     * @tparam _Names  what gives a name: called as const
     *                 char*(re_std::uint32_t).
     * @param[in] _names  it, which outlives the options.
     * @return these options.
     */
    template<typename _Names>
    DScene2DSvgOptions& named_by(
        const _Names& _names
    ) D_NOEXCEPT
    {
        name  = &DScene2DSvgOptions::call<_Names>;
        names = &_names;

        return *this;
    }

private:
    /**
     * @brief Asks what gives a name for one.
     *
     * @tparam _Names  what gives it.
     * @param[in] _names   it.
     * @param[in] _number  the number.
     * @return the name.
     */
    template<typename _Names>
    static const char* call(
        const void*      _names,
        re_std::uint32_t _number
    )
    {
        return (*static_cast<const _Names*>(_names))(_number);
    }
};

static_assert(sizeof(DScene2DSvgOptions) == sizeof( ::dj_scene2d_svg_options),
              "a DScene2DSvgOptions is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_SCENE2D_SVG_OPTIONS_HPP
