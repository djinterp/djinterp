/*******************************************************************************
* djinterp [render]                                                   bars2d.hpp
*
* Bars: how much there is of each thing, by a length: c/bars2d.h's.
*
* HOW TO USE
* ----------
*     DBars2D bars;
*
*     if (bars.lay(chart))
*     {
*         bars.draw(scene);
*     }
*
* OPTIONS
* -------
*   DBars2DOptions, in bars2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/bars2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  BARS
    ----
    1.  The type
         1.  DBars2D
*/

#ifndef DJINTERP_RENDER_BARS2D_HPP
#define DJINTERP_RENDER_BARS2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/bars2d.h"              // dj_bars2d
#include "./bars2d_options.hpp"       // DBars2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  BARS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DBars2D
//   struct: the bars of a chart: the C ones, which hold no memory.
struct DBars2D : public ::dj_bars2d
{
    /**
     * @brief Begins with no bars.
     */
    DBars2D() D_NOEXCEPT
        : ::dj_bars2d()
    {}

    /**
     * @brief Lays the runs of a chart out, its axes with them.
     *
     * @param[in,out] _chart    the chart, which outlives them.
     * @param[in]     _options  how they are drawn.
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool lay(
        ::dj_chart2d&              _chart,
        const ::dj_bars2d_options& _options = DBars2DOptions()
    ) D_NOEXCEPT
    {
        return ::d_bars2d_lay(this,
                              &_chart,
                              &_options);
    }

    /**
     * @brief The box of a bar.
     *
     * @param[in] _run    which run it is of.
     * @param[in] _place  where it stands.
     * @return it.
     */
    D_NODISCARD
    ::dj_rect2d box(
        re_std::uint32_t _run,
        re_std::uint32_t _place
    ) const D_NOEXCEPT
    {
        return ::d_bars2d_box(this,
                              _run,
                              _place);
    }

    /**
     * @brief Draws a chart of bars.
     *
     * @param[in,out] _scene  the scene.
     * @return these bars.
     */
    const DBars2D& draw(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_bars2d_draw(this,
                        &_scene);

        return *this;
    }
};

static_assert(sizeof(DBars2D) == sizeof( ::dj_bars2d),
              "a DBars2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_BARS2D_HPP
