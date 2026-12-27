/*******************************************************************************
* djinterp [render]                                                     lens3d.c
*
*   An eye, and where it sees a point (lens3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/lens3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/lens3d.h"  // its header
// std
#include <math.h>  // atan, cos, fmax, hypot, sin, tan


//==============================================================================
// 1.  LENSES
//==============================================================================

/*
d_lens3d_aim
  The upright stays upright.
*/
void
d_lens3d_aim(
    struct dj_lens3d* _lens
)
{
    const double flat = cos(_lens->pitch);

    _lens->eye     = d_vec3d_add(_lens->target,
                                 d_vec3d_make(
                                     _lens->distance * flat * sin(_lens->yaw),
                                     _lens->distance * sin(_lens->pitch),
                                     _lens->distance * flat * cos(_lens->yaw)));
    _lens->forward = d_vec3d_unit(d_vec3d_sub(_lens->target,
                                              _lens->eye));
    _lens->right   = d_vec3d_unit(d_vec3d_cross(_lens->forward,
                                                d_vec3d_make(0.0,
                                                             1.0,
                                                             0.0)));
    _lens->up      = d_vec3d_cross(_lens->right,
                                   _lens->forward);

    return;
}

// PI
//   constant: half a turn.
#define PI 3.14159265358979323846

/**
 * @brief Stands back from a box as far as a ball about it needs.
 *
 * @param[in,out] _lens  the lens, which way it looks said.
 * @param[in]     _low   the box's low corner.
 * @param[in]     _high  its high corner.
 */
static
void
d_internal_lens3d_back(
    struct dj_lens3d* _lens,
    struct dj_vec3d   _low,
    struct dj_vec3d   _high
)
{
    const struct dj_vec3d half   = d_vec3d_scale(d_vec3d_sub(_high,
                                                             _low),
                                                 0.5);
    const double          radius = d_vec3d_length(half);
    const double          down   = _lens->fov / 2.0;
    const double          across = atan(tan(down) * _lens->aspect);

    _lens->target   = d_vec3d_scale(d_vec3d_add(_low,
                                                _high),
                                    0.5);
    _lens->distance =
        (((radius > 0.0)
          ? radius
          : 0.5) / sin((across < down)
          ? across
          : down)) * 1.1;
    d_lens3d_aim(_lens);

    return;
}

/*
d_lens3d_frame
  Back far enough for a ball about it, and then nearer in steps.
*/
void
d_lens3d_frame(
    struct dj_lens3d* _lens,
    struct dj_vec3d   _low,
    struct dj_vec3d   _high,
    double            _yaw,
    double            _pitch,
    double            _fov,
    double            _width,
    double            _height,
    double            _edge
)
{
    const struct dj_vec3d middle = d_vec3d_scale(d_vec3d_add(_low,
                                                             _high),
                                                 0.5);
    const double          reach  = hypot(_high.x - _low.x,
                                         _high.z - _low.z) / 2.0;
    const double          across = fmax(8.0,
                                        _width - (2.0 * _edge));
    const double          down   = fmax(8.0,
                                        _height - (2.0 * _edge));

    _lens->yaw    = _yaw;
    _lens->pitch  = _pitch;
    _lens->fov    = _fov;
    _lens->aspect = fmax(1.0,
                         _width) / fmax(1.0,
                                        _height);
    d_internal_lens3d_back(_lens,
                           _low,
                           _high);

    // what is near looks larger, so the way there is gone in steps
    for (int step = 0; step < 6; ++step)
    {
        double least[2] = { 1e9, 1e9 };
        double most[2]  = { -1e9, -1e9 };

        for (int each = 0; each < 32; ++each)
        {
            const double          turn = _yaw + (PI * (double)(each / 2) / 8.0);
            const struct dj_vec3d edge = d_vec3d_make(
                middle.x + (sin(turn) * reach),
                ((each % 2) == 0) ? _low.y : _high.y,
                middle.z + (cos(turn) * reach));
            const struct dj_vec3d seen = d_lens3d_project(_lens,
                                                          edge,
                                                          _width,
                                                          _height);

            least[0] = (seen.x < least[0]) ? seen.x : least[0];
            least[1] = (seen.y < least[1]) ? seen.y : least[1];
            most[0]  = (seen.x > most[0]) ? seen.x : most[0];
            most[1]  = (seen.y > most[1]) ? seen.y : most[1];
        }

        const double unit = (2.0 * _lens->distance * tan(_fov / 2.0)) / _height;

        const double raise = (_height - (least[1] + most[1])) / 2.0 * unit;

        _lens->target    = d_vec3d_add(_lens->target,
                                       d_vec3d_scale(_lens->up,
                                                     raise));
        _lens->distance *= fmax(1e-3,
                                fmax((most[0] - least[0]) / across,
                                     (most[1] - least[1]) / down));
        d_lens3d_aim(_lens);
    }

    return;
}

/*
d_lens3d_project
  By how far off it is.
*/
struct dj_vec3d
d_lens3d_project(
    const struct dj_lens3d* _lens,
    struct dj_vec3d         _point,
    double                  _width,
    double                  _height
)
{
    const struct dj_vec3d way  = d_vec3d_sub(_point,
                                             _lens->eye);
    const double          far  = d_vec3d_dot(way,
                                             _lens->forward);
    const double          high =
        ((far != 0.0) ? far : 1.0) * tan(_lens->fov / 2.0);
    const double          x    =
        d_vec3d_dot(way,
                    _lens->right) / (high * _lens->aspect);
    const double          y    = d_vec3d_dot(way,
                                             _lens->up) / high;

    return d_vec3d_make(((x * 0.5) + 0.5) * _width,
                        (0.5 - (y * 0.5)) * _height,
                        far);
}
