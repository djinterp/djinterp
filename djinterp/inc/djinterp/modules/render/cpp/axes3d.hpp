/*******************************************************************************
* djinterp [render]                                                   axes3d.hpp
*
* The three axes about a space of numbers: c/axes3d.h's.
*   A DAxis3D is a dj_axis3d with nothing added.
*
* HOW TO USE
* ----------
*     const DAxes3D axes{ { DAxis3D::numbers(along, "Time"),
*                           DAxis3D::numbers(land.scale, "Height"),
*                           DAxis3D::names(names) } };
*
*     axes3d_draw(scene, axes, look, stage, corner, land.low, land.high,
*                 labels);
*
* OPTIONS
* -------
*   A DAxis3D's fields.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/axes3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  AXES
    ----
    1.  The types
         1.  DAxis3D
         2.  DAxes3D
    2.  Drawing them
         1.  axes3d_draw
*/

#ifndef DJINTERP_RENDER_AXES3D_HPP
#define DJINTERP_RENDER_AXES3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/axes3d.h"              // dj_axis3d
#include "../c/labels2d.h"            // dj_labels2d
#include "../c/look2d.h"              // dj_look2d
#include "../c/scale2d.h"             // dj_scale2d
#include "../c/scene2d.h"             // dj_scene2d
#include "./stage3d.hpp"              // DStage3D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <array>   // std::array
#include <string>  // std::string
#include <vector>  // std::vector


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  AXES
//==============================================================================

// 1.1    The types
//------------------------------------------------------------------------------
// 1.1.1
// DAxis3D
//   struct: what runs along a side of a space: the C one.
struct DAxis3D : public ::dj_axis3d
{
    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    DAxis3D(
        const ::dj_axis3d& _of
    ) D_NOEXCEPT
        : ::dj_axis3d(_of)
    {}

    /**
     * @brief An axis of numbers.
     *
     * @param[in] _scale  where they are, from 0 to 1 along it.
     * @param[in] _label  what it is of, which outlives it; "" for nothing.
     * @return it.
     */
    D_NODISCARD
    static DAxis3D numbers(
        const ::dj_scale2d& _scale,
        const char*         _label = ""
    ) D_NOEXCEPT
    {
        DAxis3D made(::d_axis3d_numbers(_scale));

        made.label = _label;

        return made;
    }

    /**
     * @brief An axis over some numbers, from where a person would begin to
     *        where they would end.
     *
     * @param[in] _least  the least of them.
     * @param[in] _most   the most.
     * @param[in] _ticks  about how many are said.
     * @param[in] _whole  whether none of them has a fraction.
     * @param[in] _held   whether it goes from the least to the most, and no
     *                    further.
     * @return it.
     */
    D_NODISCARD
    static DAxis3D over(
        double           _least,
        double           _most,
        re_std::uint32_t _ticks = 5u,
        bool             _whole = false,
        bool             _held  = false
    ) D_NOEXCEPT
    {
        return DAxis3D(::d_axis3d_over(_least,
                                       _most,
                                       _ticks,
                                       _whole,
                                       _held));
    }

    /**
     * @brief An axis of names, the first at its beginning and the last at its
     *        end.
     *
     * @param[in] _names  the names, which outlive it.
     * @param[in] _label  what it is of, which does too; "" for nothing.
     * @return it.
     */
    D_NODISCARD
    static DAxis3D names(
        const std::vector<const char*>& _names,
        const char*                     _label = ""
    ) D_NOEXCEPT
    {
        DAxis3D made(::d_axis3d_names(
                           _names.data(),
                           static_cast<re_std::uint32_t>(_names.size())));

        made.label = _label;

        return made;
    }

    /**
     * @brief What one of the things it says is, written.
     *
     * @param[in] _at  which.
     * @return the text.
     */
    D_NODISCARD
    std::string written(
        re_std::uint32_t _at
    ) const
    {
        char room[D_NUMBER_TEXT_MAX] = "";

        return std::string(::d_axis3d_text(this,
                                           _at,
                                           room));
    }
};

static_assert(sizeof(DAxis3D) == sizeof( ::dj_axis3d),
              "a DAxis3D is the C struct and adds nothing to it");

// 1.1.2
// DAxes3D
//   type: what runs along a space, up it and nearer.
typedef std::array<DAxis3D, 3u> DAxes3D;

// 1.2    Drawing them
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Draws the floor and the walls behind a space of numbers, and what is
 *        written along its sides; before the picture of the space, which hides
 *        what is behind it.
 *
 * @param[in,out] _scene   the scene.
 * @param[in]     _axes    what runs along, up and nearer.
 * @param[in]     _look    what they look like.
 * @param[in]     _stage   the stage, looked at.
 * @param[in]     _corner  the near corner of the stage's picture in the scene.
 * @param[in]     _low     the low corner of the space.
 * @param[in]     _high    its high corner.
 * @param[in,out] _labels  where there are words already; theirs are added.
 */
inline
void
axes3d_draw(
    ::dj_scene2d&       _scene,
    const DAxes3D&      _axes,
    const ::dj_look2d&  _look,
    const DStage3D&     _stage,
    const ::dj_point2d& _corner,
    const ::dj_vec3d&   _low,
    const ::dj_vec3d&   _high,
    ::dj_labels2d&      _labels
)
{
    if (_stage.raw() != nullptr)
    {
        ::d_axes3d_draw(_axes.data(),
                        &_look,
                        _stage.raw(),
                        _corner,
                        _low,
                        _high,
                        &_labels,
                        &_scene);
    }

    return;
}

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_AXES3D_HPP
