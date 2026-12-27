/*******************************************************************************
* djinterp [render]                                                   look2d.hpp
*
* What the words and the lines of a picture look like, as a value: c/look2d.h's.
*   A DLook2D is a dj_look2d with nothing added; its fields are set to something
* else as the C one's are.
*
* HOW TO USE
* ----------
*     DLook2D look(white);
*
*     look.text = 13.0;
*     look.open(scene, "Sales");
*     scene.text({ 0.0, 20.0 }, "by region", look.text).fill(look.quiet);
*     bar.fill(look.series(0u));
*
* OPTIONS
* -------
*   A DLook2D's fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/look2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LOOKS
    -----
    1.  The type
         1.  DLook2D
*/

#ifndef DJINTERP_RENDER_LOOK2D_HPP
#define DJINTERP_RENDER_LOOK2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../c/look2d.h"                      // dj_look2d
#include "../c/palette2d.h"                   // dj_palette2d
#include "../c/scene2d.h"                     // dj_scene2d
#include "./scene2d.hpp"                      // DScene2DPaint
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <string>  // std::string


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  LOOKS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DLook2D
//   struct: a look: the C one.
struct DLook2D : public ::dj_look2d
{
    /**
     * @brief The look of a palette.
     *
     * @param[in] _palette  the palette.
     */
    explicit
    DLook2D(
        const ::dj_palette2d& _palette
    ) D_NOEXCEPT
        : ::dj_look2d(::d_look2d_of(&_palette))
    {}

    /**
     * @brief The look that goes with a paper.
     *
     * @param[in] _paper  the paper.
     */
    explicit
    DLook2D(
        const ::dj_color_rgba_u8& _paper
    ) D_NOEXCEPT
        : ::dj_look2d(of_paper(_paper))
    {}

    /**
     * @brief Takes the C face's look.
     *
     * @param[in] _of  the look.
     */
    DLook2D(
        const ::dj_look2d& _of
    ) D_NOEXCEPT
        : ::dj_look2d(_of)
    {}

    /**
     * @brief The paint of a series, or of a group.
     *
     * @param[in] _at  which, from 0, by its place in the data.
     * @return it.
     */
    D_NODISCARD
    DScene2DPaint hue(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return DScene2DPaint(::d_look2d_series(this,
                                               _at));
    }

    /**
     * @brief The colour of an amount.
     *
     * @param[in] _t  how much of the most there is, 0 to 1.
     * @return it.
     */
    D_NODISCARD
    ::dj_color_rgba_u8 ramp(
        double _t
    ) const D_NOEXCEPT
    {
        return ::d_palette2d_ramp(&palette,
                                  _t);
    }

    /**
     * @brief The colour of an amount above or below something.
     *
     * @param[in] _t  how far, -1 for the most below to 1 for the most above.
     * @return it.
     */
    D_NODISCARD
    ::dj_color_rgba_u8 diverging(
        double _t
    ) const D_NOEXCEPT
    {
        return ::d_palette2d_diverging(&palette,
                                       _t);
    }

    /**
     * @brief The paint of a series, or of a group.
     *
     * @param[in] _at  which, from 0, by its place in the data.
     * @return it.
     */
    D_NODISCARD
    ::dj_scene2d_paint series(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_scene2d_paint_solid(::d_palette2d_series(&palette,
                                                            _at),
                                       0u);
    }

    /**
     * @brief What is written on a colour, so that it can be read.
     *
     * @param[in] _color  what is behind the words.
     * @return its paint: white or near black.
     */
    D_NODISCARD
    static ::dj_scene2d_paint on(
        const ::dj_color_rgba_u8& _color
    ) D_NOEXCEPT
    {
        return ::d_look2d_on(_color);
    }

    /**
     * @brief Begins a picture: its title, its font and its paper.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _title  what the picture is called; "" for nothing.
     */
    void open(
        ::dj_scene2d&      _scene,
        const std::string& _title = std::string()
    ) const
    {
        ::d_look2d_open(this,
                        _title.c_str(),
                        &_scene);

        return;
    }

private:
    /**
     * @brief The look that goes with a paper.
     *
     * @param[in] _paper  the paper.
     * @return it.
     */
    D_NODISCARD
    static ::dj_look2d of_paper(
        const ::dj_color_rgba_u8& _paper
    ) D_NOEXCEPT
    {
        const ::dj_palette2d colors = ::d_palette2d_of_paper(_paper);

        return ::d_look2d_of(&colors);
    }
};

static_assert(sizeof(DLook2D) == sizeof( ::dj_look2d),
              "a DLook2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LOOK2D_HPP
