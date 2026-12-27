/*******************************************************************************
* djinterp [render]                                                 camera2d.hpp
*
* Which part of the plane a window shows, as a value: c/camera2d.h's.
*   A DCamera2D is a dj_camera2d with nothing added.
*
* HOW TO USE
* ----------
*     DCamera2D camera = DCamera2D::fit(scene.view(), { 800.0, 600.0 });
*
*     camera.pan({ 4.0, 0.0 }).zoom(1.25, mouse);
*     DPoint2D under = camera.from_window(mouse);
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
* path:      /inc/djinterp/modules/render/cpp/camera2d.hpp
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  CAMERAS
    -------
    1.  The type
         1.  DCamera2D
*/

#ifndef DJINTERP_RENDER_CAMERA2D_HPP
#define DJINTERP_RENDER_CAMERA2D_HPP 1

// a CPP11 module: below its floor this file is empty, rather than an error
#include "../../../env/env.h"  // D_ENV_LANG_*
#if D_ENV_LANG_IS_CPP11_OR_HIGHER

// djinterp
#include "../../../cpp/djinterp.hpp"  // framework root
#include "../c/camera2d.h"            // dj_camera2d
#include "./affine2d.hpp"             // DAffine2D
#include "./point2d.hpp"              // DPoint2D


NS_DJINTERP
namespace render2d
{


//==============================================================================
// 1.  CAMERAS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// DCamera2D
//   struct: a camera: the C one, begun one to one.
struct DCamera2D : public ::dj_camera2d
{
    /**
     * @brief Makes a camera that shows the plane one to one, its origin at the
     *        corner of the window.
     */
    DCamera2D() D_NOEXCEPT
    {
        x       = 0.0;
        y       = 0.0;
        scale_x = 1.0;
        scale_y = 1.0;
    }

    /**
     * @brief Takes the C face's camera.
     *
     * @param[in] _of  the camera.
     */
    DCamera2D(
        const ::dj_camera2d& _of
    ) D_NOEXCEPT
        : ::dj_camera2d(_of)
    {}

    /**
     * @brief Shows all of a box in the middle of a window, as large as fits.
     *
     * @param[in] _box     the box.
     * @param[in] _window  the window's width and height.
     * @param[in] _aspect  how high one of the window's units is over how wide:
     *                     about 2 for a terminal's cell.
     * @return the camera.
     */
    D_NODISCARD
    static DCamera2D fit(
        const ::dj_rect2d&  _box,
        const ::dj_point2d& _window,
        double              _aspect = 1.0
    ) D_NOEXCEPT
    {
        return DCamera2D(::d_camera2d_fit_cells(_box,
                                                _window.x,
                                                _window.y,
                                                _aspect));
    }

    /**
     * @brief Moves what is shown by a way in the window.
     *
     * @param[in] _by  how far to the right, and down.
     * @return this camera.
     */
    DCamera2D& pan(
        const ::dj_point2d& _by
    ) D_NOEXCEPT
    {
        ::d_camera2d_pan(this,
                         _by.x,
                         _by.y);

        return *this;
    }

    /**
     * @brief Shows things larger or smaller, a point of the window staying
     *        where it is.
     *
     * @param[in] _by     how many times as large.
     * @param[in] _about  the point.
     * @return this camera.
     */
    DCamera2D& zoom(
        double              _by,
        const ::dj_point2d& _about
    ) D_NOEXCEPT
    {
        ::d_camera2d_zoom(this,
                          _by,
                          _about.x,
                          _about.y);

        return *this;
    }

    /**
     * @brief The place at a point of the window.
     *
     * @param[in] _point  the point.
     * @return the place.
     */
    D_NODISCARD
    DPoint2D from_window(
        const ::dj_point2d& _point
    ) const D_NOEXCEPT
    {
        return DPoint2D(::d_camera2d_from_window(this,
                                                 _point.x,
                                                 _point.y));
    }

    /**
     * @brief The point of the window at a place.
     *
     * @param[in] _place  the place.
     * @return the point.
     */
    D_NODISCARD
    DPoint2D to_window(
        const ::dj_point2d& _place
    ) const D_NOEXCEPT
    {
        return DPoint2D(::d_camera2d_to_window(this,
                                               _place.x,
                                               _place.y));
    }

    /**
     * @brief The camera as a transform from the plane to the window.
     *
     * @return the transform.
     */
    D_NODISCARD
    DAffine2D transform() const D_NOEXCEPT
    {
        return DAffine2D(::d_camera2d_transform(this));
    }
};

static_assert(sizeof(DCamera2D) == sizeof( ::dj_camera2d),
              "a DCamera2D is the C struct and adds nothing to it");

}  // namespace render2d
NS_END  // djinterp

#endif  // D_ENV_LANG_IS_CPP11_OR_HIGHER


#endif  // DJINTERP_RENDER_CAMERA2D_HPP
