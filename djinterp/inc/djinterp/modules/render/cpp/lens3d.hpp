/*******************************************************************************
* djinterp [render]                                                   lens3d.hpp
*
* Where a space is looked at from, as a value: c/lens3d.h's.
*   A DLens3D is a dj_lens3d with nothing added.
*
* HOW TO USE
* ----------
*     DLens3D      lens = DLens3D::framing(low, high, yaw, pitch, 0.45, size,
*                                          12.0);
*     const DVec3D seen = lens.project(point, size);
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
* path:      /inc/djinterp/modules/render/cpp/lens3d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  LENSES
    ------
    1.  The type
         1.  DLens3D
*/

#ifndef DJINTERP_RENDER_LENS3D_HPP
#define DJINTERP_RENDER_LENS3D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/affine2d.h"            // dj_point2d
#include "../c/lens3d.h"              // dj_lens3d
#include "./vec3d.hpp"                // DVec3D


NS_DJINTERP
namespace render3d
{


//==============================================================================
// 1.  LENSES
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DLens3D
//   struct: a lens: the C one.
struct DLens3D : public ::dj_lens3d
{
    /**
     * @brief Takes the C face's lens.
     *
     * @param[in] _of  the lens.
     */
    explicit
    DLens3D(
        const ::dj_lens3d& _of
    ) D_NOEXCEPT
        : ::dj_lens3d(_of)
    {}

    /**
     * @brief A lens that sees all of a box from some side, in a picture so
     *        large.
     *
     * @param[in] _low    the low corner of the box.
     * @param[in] _high   its high corner.
     * @param[in] _yaw    how far round it the eye is, in radians.
     * @param[in] _pitch  how far over it.
     * @param[in] _fov    what it sees from top to bottom, in radians.
     * @param[in] _size   how wide and how high the picture is.
     * @param[in] _edge   what is left free on every side.
     * @return it.
     */
    D_NODISCARD
    static DLens3D framing(
        const ::dj_vec3d&   _low,
        const ::dj_vec3d&   _high,
        double              _yaw,
        double              _pitch,
        double              _fov,
        const ::dj_point2d& _size,
        double              _edge  = 0.0
    ) D_NOEXCEPT
    {
        ::dj_lens3d lens;  // filled before it is read

        ::d_lens3d_frame(&lens,
                         _low,
                         _high,
                         _yaw,
                         _pitch,
                         _fov,
                         _size.x,
                         _size.y,
                         _edge);

        return DLens3D(lens);
    }

    /**
     * @brief Where a point is in a picture.
     *
     * @param[in] _point  the point.
     * @param[in] _size   how wide and how high the picture is.
     * @return x and y from its near corner, and z how far from the eye the
     *         point is.
     */
    D_NODISCARD
    DVec3D project(
        const ::dj_vec3d&   _point,
        const ::dj_point2d& _size
    ) const D_NOEXCEPT
    {
        return DVec3D(::d_lens3d_project(this,
                                         _point,
                                         _size.x,
                                         _size.y));
    }
};

static_assert(sizeof(DLens3D) == sizeof( ::dj_lens3d),
              "a DLens3D is the C struct and adds nothing to it");

}  // namespace render3d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_LENS3D_HPP
