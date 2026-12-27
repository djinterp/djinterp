/*******************************************************************************
* djinterp [render]                                                palette2d.hpp
*
* The colours a picture of data is drawn in, as a value: c/palette2d.h's.
*   A DPalette2D is a dj_palette2d with nothing added; its fields are set to
* other colours as the C one's are.
*
* HOW TO USE
* ----------
*     DPalette2D look(paper);
*
*     look.quiet = grey;                       // one's own
*     bar.fill(look.hue(0u));
*     cell.fill(look.ramp(0.8));
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/palette2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PALETTES
    --------
    1.  The type
         1.  DPalette2D
*/

#ifndef DJINTERP_RENDER_PALETTE2D_HPP
#define DJINTERP_RENDER_PALETTE2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../c/palette2d.h"                   // dj_palette2d
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  PALETTES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DPalette2D
//   struct: a palette: the C one.
struct DPalette2D : public ::dj_palette2d
{
    /**
     * @brief The colours that go with a paper, its ink the one that is read on
     *        it.
     *
     * @param[in] _paper  the paper.
     */
    explicit
    DPalette2D(
        const ::dj_color_rgba_u8& _paper
    ) D_NOEXCEPT
        : ::dj_palette2d(::d_palette2d_of_paper(_paper))
    {}

    /**
     * @brief The colours that go with a paper and an ink.
     *
     * @param[in] _paper  the paper.
     * @param[in] _ink    the ink.
     */
    DPalette2D(
        const ::dj_color_rgba_u8& _paper,
        const ::dj_color_rgba_u8& _ink
    ) D_NOEXCEPT
        : ::dj_palette2d(::d_palette2d_make(_paper,
                                            _ink))
    {}

    /**
     * @brief Takes the C face's palette.
     *
     * @param[in] _of  the palette.
     */
    DPalette2D(
        const ::dj_palette2d& _of
    ) D_NOEXCEPT
        : ::dj_palette2d(_of)
    {}

    /**
     * @brief The colour of a series, or of a group.
     *
     * @param[in] _at  which, from 0, by its place in the data.
     * @return it.
     */
    D_NODISCARD
    ::dj_color_rgba_u8 hue(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_palette2d_series(this,
                                    _at);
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
        return ::d_palette2d_ramp(this,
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
        return ::d_palette2d_diverging(this,
                                       _t);
    }

    /**
     * @brief What is written on a colour, so that it can be read.
     *
     * @param[in] _color  what is behind the words.
     * @return white, or near black.
     */
    D_NODISCARD
    static ::dj_color_rgba_u8 ink_on(
        const ::dj_color_rgba_u8& _color
    ) D_NOEXCEPT
    {
        return ::d_palette2d_ink_on(_color);
    }
};

static_assert(sizeof(DPalette2D) == sizeof( ::dj_palette2d),
              "a DPalette2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PALETTE2D_HPP
