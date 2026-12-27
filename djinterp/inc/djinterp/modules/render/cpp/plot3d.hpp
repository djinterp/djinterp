/*******************************************************************************
* djinterp [render]                                                   plot3d.hpp
*
* A space in a picture, with what is about it: c/plot3d.h's.
*   A DPlot3D is a dj_plot3d with nothing added; its fields are set as the C
* one's are.
*
* HOW TO USE
* ----------
*     DPlot3D  plot(look, { 20.0, 20.0, 620.0, 420.0 });
*     DStage3D stage;
*
*     plot.called("Rainfall").axis(0u, DAxis3D::names(months));
*     plot.between(land.low, land.high);
*     plot.head(scene);
*     land.stand(stage, look.palette);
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
* path:      /inc/djinterp/modules/render/cpp/plot3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  A SPACE IN A PICTURE
    --------------------
    1.  The type
         1.  DPlot3D
*/

#ifndef DJINTERP_RENDER_PLOT3D_HPP
#define DJINTERP_RENDER_PLOT3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_rect2d
#include "../c/look2d.h"              // dj_look2d
#include "../c/plot3d.h"              // dj_plot3d
#include "../c/scene2d.h"             // dj_scene2d
#include "../c/vec3d.h"               // dj_vec3d
#include "./point2d.hpp"              // render2d::DPoint2D
#include "./stage3d.hpp"              // DStage3D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <utility>  // std::swap
#include <vector>   // std::vector


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  A SPACE IN A PICTURE
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DPlot3D
//   class: a space in a picture: the C one, which frees where its words are.
class DPlot3D : public ::dj_plot3d
{
public:
    /**
     * @brief Begins a plot of a space of numbers.
     *
     * @param[in] _look   what it looks like, which is copied.
     * @param[in] _whole  all the room there is for it.
     */
    DPlot3D(
        const ::dj_look2d& _look,
        const ::dj_rect2d& _whole
    ) D_NOEXCEPT
    {
        ::d_plot3d_init(this,
                        &_look,
                        _whole);
    }

    DPlot3D(const DPlot3D&)            = delete;
    DPlot3D& operator=(const DPlot3D&) = delete;

    /**
     * @brief Takes where another plot has words, leaving it with none.
     *
     * @param[in,out] _other  the other.
     */
    DPlot3D(
        DPlot3D&& _other
    ) D_NOEXCEPT
        : ::dj_plot3d(static_cast<const ::dj_plot3d&>(_other))
    {
        ::d_labels2d_init(&_other.words,
                          ::d_rect2d_none());
    }

    /**
     * @brief Frees the plot; what is drawn is the scene's.
     */
    ~DPlot3D()
    {
        ::d_plot3d_release(this);
    }

    /**
     * @brief Takes another plot, giving it this one.
     *
     * @param[in,out] _other  the other.
     * @return this plot.
     */
    DPlot3D& operator=(
        DPlot3D&& _other
    ) D_NOEXCEPT
    {
        swap(_other);

        return *this;
    }

    /**
     * @brief Exchanges two plots.
     *
     * @param[in,out] _other  the other.
     */
    void swap(
        DPlot3D& _other
    ) D_NOEXCEPT
    {
        std::swap(static_cast< ::dj_plot3d&>(*this),
                  static_cast< ::dj_plot3d&>(_other));

        return;
    }

    /**
     * @brief Says what it is called.
     *
     * @param[in] _title  its title, which outlives it.
     * @param[in] _about  what is said under it, which does too.
     * @return this plot.
     */
    DPlot3D& called(
        const char* _title,
        const char* _about = ""
    ) D_NOEXCEPT
    {
        title = _title;
        about = _about;

        return *this;
    }

    /**
     * @brief Says what runs along a side of the space.
     *
     * @param[in] _way   0 for along, 1 for up, 2 for nearer.
     * @param[in] _axis  what does.
     * @return this plot.
     */
    DPlot3D& axis(
        re_std::uint32_t   _way,
        const ::dj_axis3d& _axis
    ) D_NOEXCEPT
    {
        axes[_way] = _axis;

        return *this;
    }

    /**
     * @brief Says where the corners of the space are.
     *
     * @param[in] _low   the low one.
     * @param[in] _high  the high one.
     * @return this plot.
     */
    DPlot3D& between(
        const ::dj_vec3d& _low,
        const ::dj_vec3d& _high
    ) D_NOEXCEPT
    {
        low  = _low;
        high = _high;

        return *this;
    }

    /**
     * @brief Draws its title, what is said under it, and its keys, and leaves
     *        the rest of the room to the space.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _keys   the keys.
     * @return this plot.
     */
    DPlot3D& head(
        ::dj_scene2d&                   _scene,
        const std::vector< ::dj_key2d>& _keys  = std::vector< ::dj_key2d>()
    )
    {
        ::d_plot3d_head(this,
                        _keys.data(),
                        static_cast<re_std::uint32_t>(_keys.size()),
                        &_scene);

        return *this;
    }

    /**
     * @brief Looks at a stage in the room there is for it.
     *
     * @param[in,out] _stage  the stage.
     * @return this plot.
     */
    DPlot3D& look_at(
        DStage3D& _stage
    )
    {
        if (_stage.raw() != nullptr)
        {
            ::d_plot3d_look(this,
                            _stage.raw());
        }

        return *this;
    }

    /**
     * @brief Where a point of the space is in the scene.
     *
     * @param[in] _stage  the stage, looked at.
     * @param[in] _point  the point.
     * @return it.
     */
    D_NODISCARD
    render2d::DPoint2D place(
        const DStage3D&   _stage,
        const ::dj_vec3d& _point
    ) const D_NOEXCEPT
    {
        return render2d::DPoint2D(::d_plot3d_place(this,
                                                   _stage.raw(),
                                                   _point));
    }

    /**
     * @brief Draws the floor and the walls behind a space of numbers, and what
     *        is written along its sides.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _stage  the stage, looked at.
     * @return this plot.
     */
    DPlot3D& frame(
        ::dj_scene2d&   _scene,
        const DStage3D& _stage
    )
    {
        if (_stage.raw() != nullptr)
        {
            ::d_plot3d_frame(this,
                             _stage.raw(),
                             &_scene);
        }

        return *this;
    }

    /**
     * @brief Puts the picture of a stage in its room.
     *
     * @param[in,out] _scene  the scene.
     * @param[in,out] _stage  the stage, looked at, which may be let go of
     *                        after.
     * @return `true`, or `false` without memory.
     */
    bool show(
        ::dj_scene2d& _scene,
        DStage3D&     _stage
    ) const
    {
        return ( (_stage.raw() != nullptr) &&
                 (::d_plot3d_show(this,
                                  _stage.raw(),
                                  &_scene) != nullptr) );
    }

    /**
     * @brief Writes a word over a point of the picture, where there is room.
     *
     * @param[in,out] _scene  the scene.
     * @param[in]     _at     the point, in the scene.
     * @param[in]     _text   the word.
     * @return `true` if there was some.
     */
    bool word(
        ::dj_scene2d&       _scene,
        const ::dj_point2d& _at,
        const char*         _text
    )
    {
        return ::d_plot3d_word(this,
                               _at,
                               _text,
                               &_scene);
    }
};

static_assert(sizeof(DPlot3D) == sizeof( ::dj_plot3d),
              "a DPlot3D is the C struct and adds nothing to it");

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_PLOT3D_HPP
