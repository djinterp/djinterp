/*******************************************************************************
* djinterp [render]                                                   camera2d.h
*
* Which part of the plane a window shows, and how large: what panning and
* zooming change.
*   A point of the window is (place - corner) * scale. A window whose cells are
* not square, as a terminal's, has a scale each way.
*
* HOW TO USE
* ----------
*     const struct dj_rect2d all = d_rect2d_make(-20.0, -20.0, 400.0, 300.0);
*     struct dj_camera2d camera = d_camera2d_fit(all, 800.0, 600.0);
*
*     d_camera2d_zoom(&camera, 1.25, mouse_x, mouse_y);
*
*     struct dj_point2d at = d_camera2d_from_window(&camera, mouse_x, mouse_y);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/camera2d.h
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
         1.  dj_camera2d
    2.  Making one
         1.  d_camera2d_fit
         2.  d_camera2d_fit_cells
    3.  Moving one
         1.  d_camera2d_pan
         2.  d_camera2d_zoom
    4.  Asking one
         1.  d_camera2d_from_window
         2.  d_camera2d_to_window
         3.  d_camera2d_transform
*/

#ifndef DJINTERP_C_RENDER_CAMERA2D_H
#define DJINTERP_C_RENDER_CAMERA2D_H 1

// djinterp
#include "../../../c/djinterp.h"  // framework root
#include "./affine2d.h"           // dj_point2d, dj_rect2d, dj_affine2d


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  CAMERAS
//==============================================================================

// 1.1    The type
//------------------------------------------------------------------------------
// 1.1.1
// dj_camera2d
//   struct: the place at the window's corner, and how many of the window's
// units one of the plane's is, across and down.
struct dj_camera2d
{
    double x;
    double y;
    double scale_x;
    double scale_y;
};

// 1.2    Making one
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief Shows all of a box in the middle of a window, as large as fits.
 *
 * @param[in] _box     the box.
 * @param[in] _width   the window's width.
 * @param[in] _height  its height.
 * @return the camera.
 */
struct dj_camera2d
d_camera2d_fit(
    struct dj_rect2d _box,
    double           _width,
    double           _height
);

// 1.2.2
/**
 * @brief The same in a window whose units are not square.
 *
 * @param[in] _box     the box.
 * @param[in] _width   the window's width, in its units.
 * @param[in] _height  its height.
 * @param[in] _aspect  how high a unit is over how wide: 1 for a pixel, about 2
 *                     for a terminal's cell.
 * @return the camera.
 */
struct dj_camera2d
d_camera2d_fit_cells(
    struct dj_rect2d _box,
    double           _width,
    double           _height,
    double           _aspect
);

// 1.3    Moving one
//------------------------------------------------------------------------------
// 1.3.1
/**
 * @brief Moves what is shown by a distance in the window.
 *
 * @param[in,out] _camera  the camera.
 * @param[in]     _dx      how far, across.
 * @param[in]     _dy      how far, down.
 */
void
d_camera2d_pan(
    struct dj_camera2d* _camera,
    double              _dx,
    double              _dy
);

// 1.3.2
/**
 * @brief Makes things larger about a point of the window, which stays where it
 *        is.
 *
 * @param[in,out] _camera  the camera.
 * @param[in]     _by      how much larger; less than 1 for smaller.
 * @param[in]     _x       the point, across.
 * @param[in]     _y       the point, down.
 */
void
d_camera2d_zoom(
    struct dj_camera2d* _camera,
    double              _by,
    double              _x,
    double              _y
);

// 1.4    Asking one
//------------------------------------------------------------------------------
// 1.4.1
/**
 * @brief The place at a point of the window.
 *
 * @param[in] _camera  the camera.
 * @param[in] _x       across.
 * @param[in] _y       down.
 * @return the point.
 */
D_STATIC_INLINE
struct dj_point2d
d_camera2d_from_window(
    const struct dj_camera2d* _camera,
    double                    _x,
    double                    _y
)
{
    struct dj_point2d point;  // filled before it is read

    point.x = _camera->x + (_x / _camera->scale_x);
    point.y = _camera->y + (_y / _camera->scale_y);

    return point;
}

// 1.4.2
/**
 * @brief The point of the window at a place.
 *
 * @param[in] _camera  the camera.
 * @param[in] _x       across.
 * @param[in] _y       down.
 * @return the point.
 */
D_STATIC_INLINE
struct dj_point2d
d_camera2d_to_window(
    const struct dj_camera2d* _camera,
    double                    _x,
    double                    _y
)
{
    struct dj_point2d point;  // filled before it is read

    point.x = (_x - _camera->x) * _camera->scale_x;
    point.y = (_y - _camera->y) * _camera->scale_y;

    return point;
}

// 1.4.3
/**
 * @brief The camera as a transform from the plane to the window.
 *
 * @param[in] _camera  the camera.
 * @return the transform.
 */
D_STATIC_INLINE
struct dj_affine2d
d_camera2d_transform(
    const struct dj_camera2d* _camera
)
{
    struct dj_affine2d by = d_affine2d_make_scale(_camera->scale_x,
                                                  _camera->scale_y);

    by.e = -_camera->x * _camera->scale_x;
    by.f = -_camera->y * _camera->scale_y;

    return by;
}

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_CAMERA2D_H
