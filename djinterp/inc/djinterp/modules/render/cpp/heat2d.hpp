/*******************************************************************************
* djinterp [render]                                                   heat2d.hpp
*
* A heat map: a cell for each pair of two things, as dark as there is much:
* c/heat2d.h's.
*
* HOW TO USE
* ----------
*     DHeat2D heat;
*
*     if (heat.lay(chart))
*     {
*         heat.draw(scene);
*     }
*
* OPTIONS
* -------
*   DHeat2DOptions, in heat2d_options.hpp.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/heat2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A HEAT MAP
    ----------
    1.  The type
         1.  DHeat2D
*/

#ifndef DJINTERP_RENDER_HEAT2D_HPP
#define DJINTERP_RENDER_HEAT2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/heat2d.h"              // dj_heat2d
#include "./heat2d_options.hpp"       // DHeat2DOptions
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <cstddef>  // NULL
#include <utility>  // std::swap


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  A HEAT MAP
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DHeat2D
//   class: a heat map: the C one, which frees the names of its rows. Its chart
// outlives it.
class DHeat2D : public ::dj_heat2d
{
public:
    /**
     * @brief Begins with no cells.
     */
    DHeat2D() D_NOEXCEPT
        : ::dj_heat2d()
    {}

    DHeat2D(const DHeat2D&)            = delete;
    DHeat2D& operator=(const DHeat2D&) = delete;

    /**
     * @brief Takes the memory of another heat map, leaving it empty.
     *
     * @param[in,out] _other  the other.
     */
    DHeat2D(
        DHeat2D&& _other
    ) D_NOEXCEPT
    {
        static_cast< ::dj_heat2d&>(*this) = ::dj_heat2d();
        swap(_other);
    }

    /**
     * @brief Frees the heat map.
     */
    ~DHeat2D()
    {
        clear();
    }

    /**
     * @brief Takes the memory of another heat map, giving it this one's.
     *
     * @param[in,out] _other  the other.
     * @return this heat map.
     */
    DHeat2D& operator=(
        DHeat2D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two heat maps.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DHeat2D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_heat2d&>(*this),
                  static_cast< ::dj_heat2d&>(_other));

        return;
    }

    /**
     * @brief Frees what it holds, and leaves no cells.
     */
    void clear() D_NOEXCEPT
    {
        if (chart != NULL)
        {
            ::d_heat2d_release(this);
            chart = NULL;
        }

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
        ::dj_chart2d&              _chart,
        const ::dj_heat2d_options& _options = DHeat2DOptions()
    ) D_NOEXCEPT
    {
        clear();

        return ::d_heat2d_lay(this,
                              &_chart,
                              &_options);
    }

    /**
     * @brief The colour of a number.
     *
     * @param[in] _value  the number.
     * @return it.
     */
    D_NODISCARD
    ::dj_color_rgba_u8 color(
        double _value
    ) const D_NOEXCEPT
    {
        return ::d_heat2d_color(this,
                                _value);
    }

    /**
     * @brief The box of a cell.
     *
     * @param[in] _run    which row it is in.
     * @param[in] _place  which column.
     * @return it.
     */
    D_NODISCARD
    ::dj_rect2d box(
        re_std::uint32_t _run,
        re_std::uint32_t _place
    ) const D_NOEXCEPT
    {
        return ::d_heat2d_box(this,
                              _run,
                              _place);
    }

    /**
     * @brief Draws a heat map.
     *
     * @param[in,out] _scene  the scene.
     * @return this heat map.
     */
    const DHeat2D& draw(
        ::dj_scene2d& _scene
    ) const
    {
        ::d_heat2d_draw(this,
                        &_scene);

        return *this;
    }
};

static_assert(sizeof(DHeat2D) == sizeof( ::dj_heat2d),
              "a DHeat2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_HEAT2D_HPP
