/*******************************************************************************
* djinterp [render]                                                   dots2d.hpp
*
* Dots: two numbers of each of many things, one across and the other up:
* c/dots2d.h's.
*
* HOW TO USE
* ----------
*     std::vector< ::dj_dots2d_dot> dots;
*     DDots2D                       cloud;
*
*     dots.push_back(DDots2DDot(120.0, 8.1, "Ada").weigh(3.0));
*     cloud.lay(chart, dots).draw(scene);
*
* OPTIONS
* -------
*   DDots2DOptions, in dots2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/dots2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOTS
    ----
    1.  The types
         1.  DDots2DDot
         2.  DDots2D
*/

#ifndef DJINTERP_RENDER_DOTS2D_HPP
#define DJINTERP_RENDER_DOTS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/dots2d.h"              // dj_dots2d
#include "./dots2d_options.hpp"       // DDots2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <vector>  // std::vector


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  DOTS
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// DDots2DDot
//   struct: a dot: the C one, begun with its numbers.
struct DDots2DDot : public ::dj_dots2d_dot
{
    /**
     * @brief Makes a dot.
     *
     * @param[in] _x      its number across.
     * @param[in] _y      its number up.
     * @param[in] _label  what it is called, which outlives the dots.
     */
    DDots2DDot(
        double      _x,
        double      _y,
        const char* _label = ""
    ) D_NOEXCEPT
        : ::dj_dots2d_dot(::d_dots2d_dot_of(_x,
                                            _y,
                                            _label))
    {}

    /**
     * @brief Says how much there is of it.
     *
     * @param[in] _much  it, 0 or more.
     * @return this dot.
     */
    DDots2DDot& weigh(
        double _much
    ) D_NOEXCEPT
    {
        much = _much;

        return *this;
    }

    /**
     * @brief Says which run it is of.
     *
     * @param[in] _run  the number of the run.
     * @return this dot.
     */
    DDots2DDot& in(
        re_std::uint32_t _run
    ) D_NOEXCEPT
    {
        run = _run;

        return *this;
    }

    /**
     * @brief Says what it is called in a scene, and whether it is picked.
     *
     * @param[in] _ref     it.
     * @param[in] _picked  whether it is lined with ink.
     * @return this dot.
     */
    DDots2DDot& name(
        re_std::uint32_t _ref,
        bool             _picked = false
    ) D_NOEXCEPT
    {
        ref    = _ref;
        picked = _picked;

        return *this;
    }
};

// 1.1.2
// DDots2D
//   struct: the dots of a chart: the C ones, which hold no memory.
struct DDots2D : public ::dj_dots2d
{
    /**
     * @brief Begins with no dots.
     */
    DDots2D() D_NOEXCEPT
        : ::dj_dots2d()
    {}

    /**
     * @brief Lays dots out, and the axes of their chart with them.
     *
     * @param[in,out] _chart    the chart, which outlives them.
     * @param[in]     _dots     the dots, which do too.
     * @param[in]     _options  how they are drawn.
     * @return these dots.
     */
    DDots2D& lay(
        ::dj_chart2d&                        _chart,
        const std::vector< ::dj_dots2d_dot>& _dots,
        const ::dj_dots2d_options&           _options = DDots2DOptions()
    ) D_NOEXCEPT
    {
        ::d_dots2d_lay(this,
                       &_chart,
                       _dots.data(),
                       static_cast<re_std::uint32_t>(_dots.size()),
                       &_options);

        return *this;
    }

    /**
     * @brief Whether a dot is drawn: it has both its numbers, and they are on
     *        the scales.
     *
     * @param[in] _at  which dot, from 0.
     * @return `true` if so.
     */
    D_NODISCARD
    bool shows(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_dots2d_shows(this,
                                _at);
    }

    /**
     * @brief Where a dot is, and how large.
     *
     * @param[in] _at  which dot, from 0.
     * @return its box.
     */
    D_NODISCARD
    ::dj_rect2d box(
        re_std::uint32_t _at
    ) const D_NOEXCEPT
    {
        return ::d_dots2d_box(this,
                              _at);
    }

    /**
     * @brief Draws a chart of dots.
     *
     * @param[in,out] _scene  the scene.
     * @return these dots.
     */
    const DDots2D& draw(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_dots2d_draw(this,
                        &_scene);

        return *this;
    }
};

static_assert(sizeof(DDots2DDot) == sizeof( ::dj_dots2d_dot),
              "a DDots2DDot is the C struct and adds nothing to it");
static_assert(sizeof(DDots2D) == sizeof( ::dj_dots2d),
              "a DDots2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_DOTS2D_HPP
