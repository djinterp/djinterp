/*******************************************************************************
* djinterp [render]                                                  parts2d.hpp
*
* What a whole is made of: a ring, a pie, or one bar in parts: c/parts2d.h's.
*
* HOW TO USE
* ----------
*     std::vector< ::dj_parts2d_part> parts;
*     DParts2D                        whole;
*
*     parts.push_back(DParts2DPart("Rent", 1200.0));
*     parts.push_back(DParts2DPart("Food", 640.0));
*     whole.lay(chart, parts).draw(scene);
*
* OPTIONS
* -------
*   DParts2DOptions, in parts2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/parts2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  PARTS
    -----
    1.  The types
         1.  DParts2DPart
         2.  DParts2D
*/

#ifndef DJINTERP_RENDER_PARTS2D_HPP
#define DJINTERP_RENDER_PARTS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/parts2d.h"             // dj_parts2d
#include "./parts2d_options.hpp"      // DParts2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // std::size_t
#include <string>  // std::string
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  PARTS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// DParts2DPart
//   struct: a part of a whole: the C one, in a hue of the look's.
struct DParts2DPart : public ::dj_parts2d_part
{
    /**
     * @brief Makes a part.
     *
     * @param[in] _label  what it is called, which outlives the parts.
     * @param[in] _value  how much it is.
     */
    DParts2DPart(
        const char* _label,
        double      _value
    ) D_NOEXCEPT
        : ::dj_parts2d_part(::d_parts2d_part_of(_label,
                                                _value))
    {}

    /**
     * @brief Gives it a colour of its own.
     *
     * @param[in] _paint  it.
     * @return this part.
     */
    DParts2DPart& fill(
        const ::dj_scene2d_paint& _paint
    ) D_NOEXCEPT
    {
        paint = _paint;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene.
     *
     * @param[in] _ref  it.
     * @return this part.
     */
    DParts2DPart& name(
        re_std::uint32_t _ref
    ) D_NOEXCEPT
    {
        ref = _ref;

        return *this;
    }
};

// 1.1.2
// DParts2D
//   struct: the parts of a whole: the C ones, which hold no memory.
struct DParts2D : public ::dj_parts2d
{
    /**
     * @brief Begins with no parts.
     */
    DParts2D() D_NOEXCEPT
        : ::dj_parts2d()
    {}

    /**
     * @brief Lays the parts of a whole out, the largest first and the least of
     *        many together.
     *
     * @param[in]     _chart    the chart, which outlives them.
     * @param[in,out] _parts    the parts, which do too; receives them in their
     *                          order.
     * @param[in]     _options  how they are drawn.
     * @return these parts.
     */
    DParts2D& lay(
        const ::dj_chart2d&              _chart,
        std::vector< ::dj_parts2d_part>& _parts,
        const ::dj_parts2d_options&      _options = DParts2DOptions()
    ) D_NOEXCEPT
    {
        ::d_parts2d_lay(this,
                        &_chart,
                        _parts.data(),
                        static_cast<re_std::uint32_t>(_parts.size()),
                        &_options);

        return *this;
    }

    /**
     * @brief Writes how many of a hundred a part of the whole is.
     *
     * @param[in] _value  the part.
     * @return the text.
     */
    D_NODISCARD
    std::string share(
        double _value
    ) const
    {
        char              text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_parts2d_write_share(this,
                                                         _value,
                                                         text);

        return std::string(text,
                           size);
    }

    /**
     * @brief Draws a whole in its parts.
     *
     * @param[in,out] _scene  the scene.
     * @return these parts.
     */
    const DParts2D& draw(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_parts2d_draw(this,
                         &_scene);

        return *this;
    }
};

static_assert(sizeof(DParts2DPart) == sizeof( ::dj_parts2d_part),
              "a DParts2DPart is the C struct and adds nothing to it");
static_assert(sizeof(DParts2D) == sizeof( ::dj_parts2d),
              "a DParts2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PARTS2D_HPP
