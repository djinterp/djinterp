/*******************************************************************************
* djinterp [render]                                                     dots3d.c
*
*   Balls and their stems on a stage (dots3d.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/dots3d.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.25
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/dots3d.h"  // its header
// std
#include <math.h>    // cbrt, fmax, hypot, isnan
#include <stddef.h>  // size_t, NULL
#include <stdlib.h>  // calloc, free
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // dj_point2d
#include "../../../../../inc/djinterp/modules/render/c/look2d.h"  // d_look2d_series
#include "../../../../../inc/djinterp/modules/render/c/mesh3d.h"  // dj_mesh3d


//==============================================================================
// 1.  DOTS IN A SPACE
//==============================================================================

/*
d_dots3d_lay
  Between its corners.
*/
void
d_dots3d_lay(
    const struct dj_plot3d* _plot,
    struct dj_dots3d_dot*   _dots,
    uint32_t                _count,
    bool                    _sized
)
{
    const double          plain =
        (_count > 800u) ? 0.016 : (_count > 200u) ? 0.024 : 0.036;
    const struct dj_vec3d low   = _plot->low;
    const struct dj_vec3d wide  = d_vec3d_sub(_plot->high,
                                              low);
    double                most  = 0.0;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        most = (_dots[at].much > most) ? _dots[at].much : most;
    }

    for (uint32_t at = 0u; at < _count; ++at)
    {
        struct dj_dots3d_dot* dot   = &_dots[at];
        const bool            sized = ( (_sized)      &&
                                        (most > 0.0)  &&
                                        (!isnan(dot->much)) );

        dot->at.x   = low.x + (wide.x * d_scale2d_place(&_plot->axes[0].scale,
                                                        dot->numbers.x));
        dot->at.y   = low.y + (wide.y * d_scale2d_place(&_plot->axes[1].scale,
                                                        dot->numbers.y));
        dot->at.z   = low.z + (wide.z * d_scale2d_place(&_plot->axes[2].scale,
                                                        dot->numbers.z));
        dot->radius =
            (sized) ? fmax(0.012,
                           0.12 * cbrt(fmax(0.0,
                                            dot->much) / most)) : plain;
    }

    return;
}

/**
 * @brief Puts a dot on a stage, and its stem.
 *
 * @param[in]     _plot   the plot.
 * @param[in]     _dot    the dot.
 * @param[in]     _parts  how many sides a ball has about it.
 * @param[in]     _stems  whether it has one.
 * @param[in,out] _stage  the stage.
 * @return true, or false without memory.
 */
static
bool
d_internal_dots3d_add(
    const struct dj_plot3d*     _plot,
    const struct dj_dots3d_dot* _dot,
    uint32_t                    _parts,
    bool                        _stems,
    struct dj_stage3d*          _stage
)
{
    const struct dj_vec3d           none    = d_vec3d_make(0.0,
                                                           0.0,
                                                           0.0);
    const struct dj_vec3d           stem[2] =
        { _dot->at, d_vec3d_make(_dot->at.x, _plot->low.y, _dot->at.z) };
    const struct dj_stage3d_surface surface =
        d_stage3d_surface_of(d_look2d_series(&_plot->look,
                                             _dot->hue).color);
    struct dj_mesh3d                mesh;  // filled before it is read

    d_mesh3d_init(&mesh);

    bool whole = d_mesh3d_add_ball(&mesh,
                                   _dot->radius,
                                   _parts);

    d_mesh3d_place(&mesh,
                   0u,
                   none,
                   _dot->at);
    whole = ( (whole) &&
              (d_stage3d_add(_stage,
                             &mesh,
                             surface,
                             _dot->picked)) );

    if (_stems)
    {
        whole = ( (whole) &&
                  (d_mesh3d_add_tube(&mesh,
                                     stem,
                                     2u,
                                     0.006,
                                     4u)) );
        whole = ( (whole) &&
                  (d_stage3d_add(
                       _stage,
                       &mesh,
                       d_stage3d_surface_flat(_plot->look.palette.axis),
                       false)) );
    }

    // the stage has what is whole, and this what is not
    d_mesh3d_release(&mesh);

    return whole;
}

/*
d_dots3d_stand
  A ball each, of fewer sides where there are many.
*/
bool
d_dots3d_stand(
    const struct dj_plot3d*     _plot,
    const struct dj_dots3d_dot* _dots,
    uint32_t                    _count,
    bool                        _stems,
    struct dj_stage3d*          _stage
)
{
    const uint32_t parts = (_count > 200u) ? 6u : 12u;

    for (uint32_t at = 0u; at < _count; ++at)
    {
        if (!d_internal_dots3d_add(_plot,
                                   &_dots[at],
                                   parts,
                                   _stems,
                                   _stage))
        {
            return false;
        }
    }

    return true;
}

/*
d_dots3d_order
  By where they are.
*/
bool
d_dots3d_order(
    const struct dj_dots3d_dot* _dots,
    uint32_t                    _count,
    const struct dj_stage3d*    _stage,
    uint32_t*                   _out
)
{
    struct dj_vec3d* points = (struct dj_vec3d*)calloc((size_t)_count + 1u,
                                                       sizeof(struct dj_vec3d));
    bool             whole  = (points != NULL);

    for (uint32_t at = 0u; ( (whole) &&
                             (at < _count) ); ++at)
    {
        points[at] = _dots[at].at;
    }

    whole = ( (whole) &&
              (d_stage3d_order(_stage,
                               points,
                               _count,
                               _out)) );
    free(points);

    return whole;
}

/*
d_dots3d_reach
  From its middle to its top.
*/
double
d_dots3d_reach(
    const struct dj_plot3d*     _plot,
    const struct dj_stage3d*    _stage,
    const struct dj_dots3d_dot* _dot
)
{
    const struct dj_vec3d   over = d_vec3d_make(_dot->at.x,
                                                _dot->at.y + _dot->radius,
                                                _dot->at.z);
    const struct dj_point2d at   = d_plot3d_place(_plot,
                                                  _stage,
                                                  _dot->at);
    const struct dj_point2d edge = d_plot3d_place(_plot,
                                                  _stage,
                                                  over);

    return fmax(4.0,
                hypot(edge.x - at.x,
                      edge.y - at.y));
}
