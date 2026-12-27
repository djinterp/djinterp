/*******************************************************************************
* djinterp [render]                                                   axes2d.hpp
*
* The two axes about a picture of numbers, as a value: c/axes2d.h's.
*   A DAxes2D is a dj_axes2d with nothing added. What is along an axis is set by
* naming it: axes.names(axes.x, months).
*
* HOW TO USE
* ----------
*     DAxes2D axes(look, { 0.0, 0.0, 640.0, 400.0 });
*
*     axes.names(axes.x, months)
*         .numbers(axes.y, DScale2D::linear(0.0, most, 6u, true));
*     axes.y.label = "Sales";
*     axes.lay().draw_behind(scene);
*
*     for (std::uint32_t at = 0u; at < months.size(); ++at)
*     {
*         const double x = axes.x_of(at);
*         const double y = axes.y_of(sales[at]);
*
*         scene.rect({ x - 9.0, y }, { 18.0, axes.plot.y1 - y }, 3.0)
*              .fill(look.series(0u));
*     }
*
*     axes.draw_before(scene);
*
* OPTIONS
* -------
*   The fields of axes.x and axes.y, once their scales are set.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/axes2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AXES
    ----
    1.  The type
         1.  DAxes2D
*/

#ifndef DJINTERP_RENDER_AXES2D_HPP
#define DJINTERP_RENDER_AXES2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_rect2d
#include "../c/axes2d.h"              // dj_axes2d
#include "../c/look2d.h"              // dj_look2d
#include "../c/scale2d.h"             // dj_scale2d
#include "../c/scene2d.h"             // dj_scene2d
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // std::size_t
#include <string>   // std::string
#include <vector>   // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  AXES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DAxes2D
//   struct: two axes about a plot: the C one.
struct DAxes2D : public ::dj_axes2d
{
    /**
     * @brief Begins with two axes that have nothing along them.
     *
     * @param[in] _look   what they look like, which is copied.
     * @param[in] _whole  all the room there is for the picture.
     */
    DAxes2D(
        const ::dj_look2d& _look,
        const ::dj_rect2d& _whole
    ) D_NOEXCEPT
    {
        ::d_axes2d_init(this,
                        &_look,
                        _whole);
    }

    /**
     * @brief Gives an axis numbers to stand along it.
     *
     * @param[in,out] _axis   x or y.
     * @param[in]     _scale  where they are.
     * @return these axes.
     */
    DAxes2D& numbers(
        ::dj_axis2d&        _axis,
        const ::dj_scale2d& _scale
    ) D_NOEXCEPT
    {
        ::d_axis2d_numbers(&_axis,
                           _scale,
                           this);

        return *this;
    }

    /**
     * @brief Writes the numbers of an axis as parts of a hundred.
     *
     * @param[in,out] _axis  x or y, its numbers set.
     * @return these axes.
     */
    DAxes2D& percent(
        ::dj_axis2d& _axis
    ) D_NOEXCEPT
    {
        ::d_axis2d_percent(&_axis,
                           this);

        return *this;
    }

    /**
     * @brief Writes the numbers of an axis in full, for years and the like.
     *
     * @param[in,out] _axis  x or y, its numbers set.
     * @return these axes.
     */
    DAxes2D& in_full(
        ::dj_axis2d& _axis
    ) D_NOEXCEPT
    {
        ::d_axis2d_in_full(&_axis,
                           this);

        return *this;
    }

    /**
     * @brief Gives an axis a row of names.
     *
     * @param[in,out] _axis   x or y.
     * @param[in]     _names  the names, which outlive the axes.
     * @param[in]     _skips  whether some may be left out, as for days.
     * @return these axes.
     */
    DAxes2D& names(
        ::dj_axis2d&                    _axis,
        const std::vector<const char*>& _names,
        bool                            _skips = false
    ) D_NOEXCEPT
    {
        ::d_axis2d_names(&_axis,
                         _names.data(),
                         static_cast<re_std::uint32_t>(_names.size()),
                         _skips,
                         this);

        return *this;
    }

    /**
     * @brief Gives an axis ticks where a program says, and what is written at
     *        each. A value of the axis is then a part of its way, from 0 to 1.
     *
     * @param[in,out] _axis    x or y.
     * @param[in]     _parts   where they are, the least first, which outlive
     *                         the axes.
     * @param[in]     _words   what is written at each, as many, which outlive
     *                         the axes.
     * @param[in]     _ground  which part of the way the marks stand at.
     * @return these axes.
     */
    DAxes2D& ticks(
        ::dj_axis2d&                    _axis,
        const std::vector<double>&      _parts,
        const std::vector<const char*>& _words,
        double                          _ground = 0.0
    ) D_NOEXCEPT
    {
        ::d_axis2d_ticks(&_axis,
                         _parts.data(),
                         _words.data(),
                         static_cast<re_std::uint32_t>(_parts.size()),
                         _ground,
                         this);

        return *this;
    }

    /**
     * @brief Says where the plot is, between the words about it, and where each
     *        scale is in it.
     *
     * @param[in] _head   how high what is over it is.
     * @param[in] _right  what is kept free at the right.
     * @return these axes.
     */
    DAxes2D& lay(
        double _head  = 0.0,
        double _right = 0.0
    ) D_NOEXCEPT
    {
        ::d_axes2d_lay(this,
                       _head,
                       _right);

        return *this;
    }

    /**
     * @brief Where a value is across the plot.
     *
     * @param[in] _value  the value; a name's number, from 0.
     * @return the place.
     */
    D_NODISCARD
    double x_of(
        double _value
    ) const D_NOEXCEPT
    {
        return ::d_scale2d_place(&x.scale,
                                 _value);
    }

    /**
     * @brief Where a value is up the plot, or down it for names.
     *
     * @param[in] _value  the value; a name's number, from 0.
     * @return the place.
     */
    D_NODISCARD
    double y_of(
        double _value
    ) const D_NOEXCEPT
    {
        return ::d_scale2d_place(&y.scale,
                                 _value);
    }

    /**
     * @brief The number at a tick of an axis, as it is written.
     *
     * @param[in] _axis  x or y, one of numbers.
     * @param[in] _tick  which.
     * @return the text.
     */
    D_NODISCARD
    std::string written(
        const ::dj_axis2d& _axis,
        re_std::uint32_t   _tick
    ) const
    {
        char              text[D_NUMBER_TEXT_MAX];  // filled before it is read
        const std::size_t size = ::d_axis2d_write(&_axis,
                                                  _tick,
                                                  this,
                                                  text);

        return std::string(text,
                           size);
    }

    /**
     * @brief Draws what is behind the marks: the lines at the numbers.
     *
     * @param[in,out] _scene  the scene.
     * @return these axes.
     */
    const DAxes2D& draw_behind(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_axes2d_draw_behind(this,
                               &_scene);

        return *this;
    }

    /**
     * @brief Draws what is before the marks: the line they stand on, and the
     *        words.
     *
     * @param[in,out] _scene  the scene.
     * @return these axes.
     */
    const DAxes2D& draw_before(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_axes2d_draw_before(this,
                               &_scene);

        return *this;
    }

    /**
     * @brief Draws a line at a number, for a target or a limit, and its name
     *        over its end.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _up     whether the number is on y.
     * @param[in]     _value  the number.
     * @param[in]     _text   what the line is called.
     * @param[in]     _ref    its name in the scene; 0 for none.
     * @return these axes.
     */
    const DAxes2D& draw_rule(
        ::dj_scene2d&      _scene,
        bool               _up,
        double             _value,
        const std::string& _text,
        re_std::uint32_t   _ref   = 0u
    ) const
    {
        ::d_axes2d_draw_rule(this,
                             _up,
                             _value,
                             _text.data(),
                             _text.size(),
                             _ref,
                             &_scene);

        return *this;
    }
};

static_assert(sizeof(DAxes2D) == sizeof( ::dj_axes2d),
              "a DAxes2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_AXES2D_HPP
