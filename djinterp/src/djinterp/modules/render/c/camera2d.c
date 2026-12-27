/*******************************************************************************
* djinterp [render]                                                   camera2d.c
*
*   A corner and two scales (camera2d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/camera2d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/camera2d.h"  // its header
// std
#include <math.h>  // fmax, fmin


//==============================================================================
// 1.  CAMERAS
//==============================================================================

/*
d_camera2d_fit
  With square units.
*/
struct dj_camera2d
d_camera2d_fit(
    struct dj_rect2d _box,
    double           _width,
    double           _height
)
{
    return d_camera2d_fit_cells(_box,
                                _width,
                                _height,
                                1.0);
}

/*
d_camera2d_fit_cells
  The lesser of the two scales, and what is left over split.
*/
struct dj_camera2d
d_camera2d_fit_cells(
    struct dj_rect2d _box,
    double           _width,
    double           _height,
    double           _aspect
)
{
    struct dj_camera2d camera;  // filled before it is read
    const double       width  = fmax(_box.x1 - _box.x0,
                                     1e-9);
    const double       height = fmax(_box.y1 - _box.y0,
                                     1e-9);
    const double       scale  = fmax(fmin(_width / width,
                                          (_height * _aspect) / height),
                                     1e-9);

    camera.scale_x = scale;
    camera.scale_y = scale / _aspect;
    camera.x       = _box.x0 - (((_width / camera.scale_x) - width) / 2.0);
    camera.y       = _box.y0 - (((_height / camera.scale_y) - height) / 2.0);

    return camera;
}

/*
d_camera2d_pan
  In the plane's units.
*/
void
d_camera2d_pan(
    struct dj_camera2d* _camera,
    double              _dx,
    double              _dy
)
{
    _camera->x -= _dx / _camera->scale_x;
    _camera->y -= _dy / _camera->scale_y;

    return;
}

/*
d_camera2d_zoom
  Its corner is moved so that the point is still under the pointer.
*/
void
d_camera2d_zoom(
    struct dj_camera2d* _camera,
    double              _by,
    double              _x,
    double              _y
)
{
    const struct dj_point2d still = d_camera2d_from_window(_camera,
                                                           _x,
                                                           _y);

    if ( (_by > 0.0)                        &&
         ((_camera->scale_x * _by) > 1e-6)  &&
         ((_camera->scale_x * _by) < 1e6) )
    {
        _camera->scale_x *= _by;
        _camera->scale_y *= _by;
        _camera->x        = still.x - (_x / _camera->scale_x);
        _camera->y        = still.y - (_y / _camera->scale_y);
    }

    return;
}
