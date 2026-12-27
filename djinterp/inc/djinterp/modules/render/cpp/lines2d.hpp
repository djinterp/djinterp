/*******************************************************************************
* djinterp [render]                                                  lines2d.hpp
*
* Lines and areas: numbers along something that has an order: c/lines2d.h's.
*
* HOW TO USE
* ----------
*     DLines2D lines;
*
*     if (lines.lay(chart))
*     {
*         lines.draw(scene);
*     }
*
* OPTIONS
* -------
*   DLines2DOptions, in lines2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/lines2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LINES
    -----
    1.  The type
         1.  DLines2D
*/

#ifndef DJINTERP_RENDER_LINES2D_HPP
#define DJINTERP_RENDER_LINES2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/lines2d.h"             // dj_lines2d
#include "./lines2d_options.hpp"      // DLines2DOptions
// std
#include <utility>  // std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  LINES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DLines2D
//   class: the lines of a chart: the C ones, which free the room for one.
class DLines2D : public ::dj_lines2d
{
public:
    /**
     * @brief Begins with no lines.
     */
    DLines2D() D_NOEXCEPT
        : ::dj_lines2d()
    {}

    DLines2D(const DLines2D&)            = delete;
    DLines2D& operator=(const DLines2D&) = delete;

    /**
     * @brief Takes the memory of another line, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DLines2D(
        DLines2D&& _other
    ) D_NOEXCEPT
    {
        static_cast< ::dj_lines2d&>(*this) = ::dj_lines2d();
        swap(_other);
    }

    /**
     * @brief Frees the line.
     */
    ~DLines2D()
    {
        ::d_lines2d_release(this);
    }

    /**
     * @brief Takes the memory of another line, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this line.
     */
    DLines2D& operator=(
        DLines2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two lines.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DLines2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_lines2d&>(*this),
                  static_cast< ::dj_lines2d&>(_other));

        return;
    }

    /**
     * @brief Lays the runs of a chart out, its axes with them.
     *
     * @param[in,out] _chart    the chart, which outlives them.
     * @param[in]     _options  how they are drawn.
     * @return `true`, or `false` without memory.
     */
    D_NODISCARD
    bool lay(
        ::dj_chart2d&               _chart,
        const ::dj_lines2d_options& _options = DLines2DOptions()
    ) D_NOEXCEPT
    {
        ::d_lines2d_release(this);

        return ::d_lines2d_lay(this,
                               &_chart,
                               &_options);
    }

    /**
     * @brief Draws a chart of lines.
     *
     * @param[in,out] _scene  the scene.
     * @return these lines.
     */
    const DLines2D& draw(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_lines2d_draw(this,
                         &_scene);

        return *this;
    }
};

static_assert(sizeof(DLines2D) == sizeof( ::dj_lines2d),
              "a DLines2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LINES2D_HPP
