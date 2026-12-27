/*******************************************************************************
* djinterp [render]                                                  stage3d.hpp
*
* Some meshes seen from one side, as a value: c/stage3d.h's.
*   A DStage3D has a dj_stage3d, which its pictures have too: C makes one on the
* heap, and it is freed with the last that has it.
*
* HOW TO USE
* ----------
*     DStage3D stage;                          // C's own painter
*
*     stage.add(DMesh3D::ball(1.0), DStage3DSurface(blue))
*          .look(low, high, DStage3DEye(), { 640.0, 440.0 }, paper, ink);
*     scene.picture({ 0.0, 0.0 }, { 640.0, 440.0 }, stage.picture());
*
*     // the module's 3D renderer: what uses it links its library
*     DStage3D fine(::d_stage3d_painter_fine());
*
* OPTIONS
* -------
*   DStage3DEye, how a space is looked at, whose fields c/stage3d.h describes.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Below C++11 it is empty; what uses it
* links the module's C side.
*
*
* requires:  C++11 <--> C++26
* path:      /inc/djinterp/modules/render/cpp/stage3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  HOW IT LOOKS
    ------------
    1.  Looking at a space
         1.  DStage3DEye
    2.  What a mesh is of
         1.  DStage3DSurface
2.  STAGES
    ------
    1.  The type
         1.  DStage3D
*/

#ifndef DJINTERP_RENDER_STAGE3D_HPP
#define DJINTERP_RENDER_STAGE3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../c/util/color/color_rgb.h"  // dj_color_rgba_u8
#include "../../../cpp/djinterp.hpp"          // framework root
#include "../c/affine2d.h"                    // dj_point2d
#include "../c/stage3d.h"                     // dj_stage3d
#include "./mesh3d.hpp"                       // DMesh3D
#include "./picture2d.hpp"                    // render2d::DPicture2D
#include "./point2d.hpp"                      // render2d::DPoint2D
#include "./vec3d.hpp"                        // DVec3D
// re_std
#include "../../../../re_std/cpp/cstdint/cstdint.hpp"  // re_std::uint32_t
// std
#include <vector>  // std::vector


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  HOW IT LOOKS
//==============================================================================

// 1.1    Looking at a space
//------------------------------------------------------------------------------
// 1.1.1
// DStage3DEye
//   struct: how a space is looked at: the C one, begun turned from the left and
// a little from above, with all of it in view.
struct DStage3DEye : public ::dj_stage3d_eye
{
    /**
     * @brief Looks at it from the left and a little from above.
     */
    DStage3DEye() D_NOEXCEPT
        : ::dj_stage3d_eye(::d_stage3d_eye_plain())
    {}

    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    DStage3DEye(
        const ::dj_stage3d_eye& _of
    ) D_NOEXCEPT
        : ::dj_stage3d_eye(_of)
    {}
};

static_assert(sizeof(DStage3DEye) == sizeof( ::dj_stage3d_eye),
              "a DStage3DEye is the C struct and adds nothing to it");

// 1.2    What a mesh is of
//------------------------------------------------------------------------------
// 1.2.1
// DStage3DSurface
//   struct: how a mesh takes the light: the C one.
struct DStage3DSurface : public ::dj_stage3d_surface
{
    /**
     * @brief Makes a surface of a colour, with a little of the lamps in it.
     *
     * @param[in] _color  the colour.
     */
    DStage3DSurface(
        const ::dj_color_rgba_u8& _color
    ) D_NOEXCEPT
        : ::dj_stage3d_surface(::d_stage3d_surface_of(_color))
    {}

    /**
     * @brief Takes the C face's.
     *
     * @param[in] _of  it.
     */
    DStage3DSurface(
        const ::dj_stage3d_surface& _of
    ) D_NOEXCEPT
        : ::dj_stage3d_surface(_of)
    {}

    /**
     * @brief A surface that is its colour alone, whatever the light.
     *
     * @param[in] _color  the colour.
     * @return it.
     */
    D_NODISCARD
    static DStage3DSurface flat(
        const ::dj_color_rgba_u8& _color
    ) D_NOEXCEPT
    {
        return DStage3DSurface(::d_stage3d_surface_flat(_color));
    }
};

static_assert(sizeof(DStage3DSurface) == sizeof( ::dj_stage3d_surface),
              "a DStage3DSurface is the C struct and adds nothing to it");


//==============================================================================
// 2.  STAGES
//==============================================================================

// 2.1    The type
//------------------------------------------------------------------------------
// 2.1.1
// DStage3D
//   class: a stage: a hold on the C one, let go of when it goes.
class DStage3D
{
public:
    /**
     * @brief Makes an empty stage.
     *
     * @param[in] _painter  what draws it; `nullptr` for C's own.
     */
    explicit
    DStage3D(
        const ::dj_stage3d_painter* _painter = nullptr
    ) D_NOEXCEPT
        : m_stage(::d_stage3d_new(_painter))
    {}

    DStage3D(const DStage3D&)            = delete;
    DStage3D& operator=(const DStage3D&) = delete;

    /**
     * @brief Takes another's stage, leaving it none.
     *
     * @param[in,out] _other  the other.
     */
    DStage3D(
        DStage3D&& _other
    ) D_NOEXCEPT
        : m_stage(_other.m_stage)
    {
        _other.m_stage = nullptr;
    }

    /**
     * @brief Lets go of the stage.
     */
    ~DStage3D()
    {
        ::d_stage3d_free(m_stage);
    }

    /**
     * @brief The C face's own.
     *
     * @return it; `nullptr` without memory.
     */
    D_NODISCARD
    ::dj_stage3d* raw() const D_NOEXCEPT
    {
        return m_stage;
    }

    /**
     * @brief Puts a mesh on the stage.
     *
     * @param[in] _mesh     the mesh.
     * @param[in] _surface  how it looks.
     * @param[in] _picked   whether a line is drawn about it.
     * @return this stage.
     */
    DStage3D& add(
        DMesh3D                _mesh,
        const DStage3DSurface& _surface,
        bool                   _picked  = false
    )
    {
        if (m_stage != nullptr)
        {
            (void)::d_stage3d_add(m_stage,
                                  &_mesh,
                                  _surface,
                                  _picked);
        }

        return *this;
    }

    /**
     * @brief Says which colours the shades of the meshes stand for.
     *
     * @param[in] _ramp  D_STAGE3D_RAMP colours, which are copied.
     * @return this stage.
     */
    DStage3D& colors(
        const ::dj_color_rgba_u8* _ramp
    )
    {
        if (m_stage != nullptr)
        {
            (void)::d_stage3d_colors(m_stage,
                                     _ramp);
        }

        return *this;
    }

    /**
     * @brief Looks at the stage, once everything is on it.
     *
     * @param[in] _low    the low corner of the box that is to be seen.
     * @param[in] _high   its high corner.
     * @param[in] _eye    how it is looked at.
     * @param[in] _size   how wide and how high its picture is.
     * @param[in] _paper  what is behind it.
     * @param[in] _ink    the colour of the line about what is picked.
     * @return this stage.
     */
    DStage3D& look(
        const ::dj_vec3d&         _low,
        const ::dj_vec3d&         _high,
        const DStage3DEye&        _eye,
        const ::dj_point2d&       _size,
        const ::dj_color_rgba_u8& _paper,
        const ::dj_color_rgba_u8& _ink
    )
    {
        if (m_stage != nullptr)
        {
            ::d_stage3d_look(m_stage,
                             _low,
                             _high,
                             &_eye,
                             _size.x,
                             _size.y,
                             _paper,
                             _ink);
        }

        return *this;
    }

    /**
     * @brief Where a point is in the picture.
     *
     * @param[in] _point  the point.
     * @return it, from its near corner.
     */
    D_NODISCARD
    render2d::DPoint2D place(
        const ::dj_vec3d& _point
    ) const D_NOEXCEPT
    {
        if (m_stage == nullptr)
        {
            return render2d::DPoint2D();
        }

        return render2d::DPoint2D(::d_stage3d_place(m_stage,
                                                    _point));
    }

    /**
     * @brief Adds the outline of a mesh in the picture, as a band would lie
     *        about it: where a pointer finds it.
     *
     * @param[in]     _mesh    the mesh.
     * @param[in,out] _path    the path.
     * @param[out]    _box     receives the box its points are in.
     * @param[in]     _corner  the near corner of the stage's picture in what
     *                         the path is drawn in.
     * @return `true`, or `false` without memory.
     */
    bool outline(
        const ::dj_mesh3d&  _mesh,
        ::dj_path2d&        _path,
        ::dj_rect2d&        _box,
        const ::dj_point2d& _corner = render2d::DPoint2D()
    ) const
    {
        return ( (m_stage != nullptr) &&
                 (::d_stage3d_outline(m_stage,
                                      &_mesh,
                                      _corner,
                                      &_path,
                                      &_box)) );
    }

    /**
     * @brief How far from the eye a point is.
     *
     * @param[in] _point  the point.
     * @return how far.
     */
    D_NODISCARD
    double depth(
        const ::dj_vec3d& _point
    ) const D_NOEXCEPT
    {
        return (m_stage != nullptr) ? ::d_stage3d_depth(m_stage,
                                                        _point) : 0.0;
    }

    /**
     * @brief Puts points in an order, the farthest from the eye first.
     *
     * @param[in] _points  the points.
     * @return a point's number for each, the farthest one's first; none without
     *         memory.
     */
    D_NODISCARD
    std::vector<re_std::uint32_t> order(
        const std::vector< ::dj_vec3d>& _points
    ) const
    {
        std::vector<re_std::uint32_t> made(_points.size());
        const re_std::uint32_t count =
            static_cast<re_std::uint32_t>(_points.size());

        if ( (m_stage == nullptr) ||
             (!::d_stage3d_order(m_stage,
                                 _points.data(),
                                 count,
                                 made.data())) )
        {
            made.clear();
        }

        return made;
    }

    /**
     * @brief A picture of the stage, once it has been looked at.
     *
     * @return it, which has the stage too; an empty one without memory.
     */
    D_NODISCARD
    render2d::DPicture2D picture() const
    {
        render2d::DPicture2D made;

        (void)::d_stage3d_picture(m_stage,
                                  &made);

        return made;
    }

private:
    ::dj_stage3d* m_stage;
};

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_STAGE3D_HPP
