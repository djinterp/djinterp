/*******************************************************************************
* djinterp [render]                                                   dots3d.hpp
*
* Three numbers of each of many things, as dots in a space: c/dots3d.h's.
*   A DDots3DDot is a dj_dots3d_dot with nothing added, and goes into a
* program's own row of those as it is.
*
* HOW TO USE
* ----------
*     std::vector< ::dj_dots3d_dot> dots;
*
*     dots.push_back(DDots3DDot({ 3.5, 120.0, 18.0 }).weigh(2.0));
*     ...
*     dots3d_lay(plot, dots, true);
*     dots3d_stand(stage, plot, dots);
*     plot.look_at(stage).frame(scene, stage).show(scene, stage);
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
* path:      /inc/djinterp/modules/render/cpp/dots3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  DOTS IN A SPACE
    ---------------
    1.  The type
         1.  DDots3DDot
    2.  In a space
         1.  dots3d_lay
         2.  dots3d_stand
         3.  dots3d_order
         4.  dots3d_reach
*/

#ifndef DJINTERP_RENDER_DOTS3D_HPP
#define DJINTERP_RENDER_DOTS3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/dots3d.h"              // dj_dots3d_dot
#include "../c/plot3d.h"              // dj_plot3d
#include "../c/vec3d.h"               // dj_vec3d
#include "./stage3d.hpp"              // DStage3D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <vector>  // std::vector


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  DOTS IN A SPACE
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DDots3DDot
//   struct: a dot: the C one, begun with its numbers.
struct DDots3DDot : public ::dj_dots3d_dot
{
    /**
     * @brief Makes a dot.
     *
     * @param[in] _numbers  its three numbers, none of them missing.
     * @param[in] _hue      which of the look's series it is as.
     */
    explicit
    DDots3DDot(
        const ::dj_vec3d& _numbers,
        re_std::uint32_t  _hue     = 0u
    ) D_NOEXCEPT
        : ::dj_dots3d_dot(::d_dots3d_dot_of(_numbers,
                                            _hue))
    {}

    /**
     * @brief Says how much there is of it.
     *
     * @param[in] _much  it, 0 or more.
     * @return this dot.
     */
    DDots3DDot& weigh(
        double _much
    ) D_NOEXCEPT
    {
        much = _much;

        return *this;
    }

    /**
     * @brief Says whether it is lit.
     *
     * @param[in] _picked  whether it is.
     * @return this dot.
     */
    DDots3DDot& pick(
        bool _picked = true
    ) D_NOEXCEPT
    {
        picked = _picked;

        return *this;
    }
};

static_assert(sizeof(DDots3DDot) == sizeof( ::dj_dots3d_dot),
              "a DDots3DDot is the C struct and adds nothing to it");

// 1.2    In a space
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Says where every dot is, by the axes of a plot, and how large.
 *
 * @param[in]     _plot   the plot.
 * @param[in,out] _dots   the dots.
 * @param[in]     _sized  whether a dot is as large as there is much of it.
 */
inline
void
dots3d_lay(
    const ::dj_plot3d&             _plot,
    std::vector< ::dj_dots3d_dot>& _dots,
    bool                           _sized = false
) D_NOEXCEPT
{
    ::d_dots3d_lay(&_plot,
                   _dots.data(),
                   static_cast<re_std::uint32_t>(_dots.size()),
                   _sized);

    return;
}

// 1.2.2
/**
 * @brief Puts dots on a stage, each lit where it is picked, and their stems.
 *
 * @param[in,out] _stage  the stage.
 * @param[in]     _plot   the plot.
 * @param[in]     _dots   the dots, laid out.
 * @param[in]     _stems  whether each stands on the floor.
 * @return `true`, or `false` without memory.
 */
inline
bool
dots3d_stand(
    DStage3D&                            _stage,
    const ::dj_plot3d&                   _plot,
    const std::vector< ::dj_dots3d_dot>& _dots,
    bool                                 _stems = true
)
{
    const re_std::uint32_t count = static_cast<re_std::uint32_t>(_dots.size());

    return ( (_stage.raw() != nullptr) &&
             (::d_dots3d_stand(&_plot,
                               _dots.data(),
                               count,
                               _stems,
                               _stage.raw())) );
}

// 1.2.3
/**
 * @brief Puts dots in an order, the farthest from the eye first.
 *
 * @param[in] _stage  the stage, looked at.
 * @param[in] _dots   the dots, laid out.
 * @return a dot's number for each; none without memory.
 */
D_NODISCARD inline
std::vector<re_std::uint32_t>
dots3d_order(
    const DStage3D&                      _stage,
    const std::vector< ::dj_dots3d_dot>& _dots
)
{
    std::vector<re_std::uint32_t> order(_dots.size());
    const re_std::uint32_t count = static_cast<re_std::uint32_t>(_dots.size());

    if ( (_stage.raw() == nullptr) ||
         (!::d_dots3d_order(_dots.data(),
                            count,
                            _stage.raw(),
                            order.data())) )
    {
        order.clear();
    }

    return order;
}

// 1.2.4
/**
 * @brief How large a dot is in the picture, for a pointer to find it.
 *
 * @param[in] _plot   the plot.
 * @param[in] _stage  the stage, looked at.
 * @param[in] _dot    the dot.
 * @return its radius there.
 */
D_NODISCARD inline
double
dots3d_reach(
    const ::dj_plot3d&     _plot,
    const DStage3D&        _stage,
    const ::dj_dots3d_dot& _dot
) D_NOEXCEPT
{
    return ::d_dots3d_reach(&_plot,
                            _stage.raw(),
                            &_dot);
}

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_DOTS3D_HPP
