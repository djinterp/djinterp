/*******************************************************************************
* djinterp [chart]                                                 chart_space.c
*
*   Flat ones and round ones (chart_space.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/chart/c/chart_space.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/chart/c/chart_space.h"  // its header
// std
#include <math.h>    // atan2, ceil, cos, fabs, floor, fmax, fmin, round
#include <string.h>  // strlen
// djinterp
#include "../../../../../inc/djinterp/modules/render/c/axes2d.h"  // dj_axes2d
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // d_path2d_add_sector
#include "../../../../../inc/djinterp/modules/render/c/text2d.h"  // d_text2d_width


//==============================================================================
// 1.  SPACES
//==============================================================================

/**
 * @brief Where a point is in a flat space.
 *
 * @param[in] _space  the space.
 * @param[in] _plot   where the plot is.
 * @param[in] _x      how far to the right.
 * @param[in] _y      how far up.
 * @return it.
 */
static
struct dj_point2d
d_internal_chart_flat_place(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    double                       _x,
    double                       _y
)
{
    struct dj_point2d at;

    (void)_space;
    at.x = _plot.x0 + (_x * (_plot.x1 - _plot.x0));
    at.y = _plot.y1 - (_y * (_plot.y1 - _plot.y0));

    return at;
}

/**
 * @brief Which parts a place of a flat space is.
 *
 * @param[in]  _space  the space.
 * @param[in]  _plot   where the plot is.
 * @param[in]  _at     the place.
 * @param[out] _x      how far to the right.
 * @param[out] _y      how far up.
 * @return false for a place outside the plot.
 */
static
bool
d_internal_chart_flat_find(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_point2d            _at,
    double*                      _x,
    double*                      _y
)
{
    (void)_space;
    *_x = (_at.x - _plot.x0) / fmax(1e-9,
                                    _plot.x1 - _plot.x0);
    *_y = (_plot.y1 - _at.y) / fmax(1e-9,
                                    _plot.y1 - _plot.y0);

    return d_rect2d_contains(_plot,
                             _at.x,
                             _at.y);
}

/**
 * @brief The box in the picture that two parts to two others are.
 *
 * @param[in] _plot  where the plot is.
 * @param[in] _box   the box, in parts.
 * @return it.
 */
static
struct dj_rect2d
d_internal_chart_flat_rect(
    struct dj_rect2d _plot,
    struct dj_rect2d _box
)
{
    const double     wide = _plot.x1 - _plot.x0;
    const double     high = _plot.y1 - _plot.y0;
    struct dj_rect2d box;

    box.x0 = _plot.x0 + (fmin(_box.x0,
                              _box.x1) * wide);
    box.x1 = _plot.x0 + (fmax(_box.x0,
                              _box.x1) * wide);
    box.y0 = _plot.y1 - (fmax(_box.y0,
                              _box.y1) * high);
    box.y1 = _plot.y1 - (fmin(_box.y0,
                              _box.y1) * high);

    return box;
}

/**
 * @brief Adds a box of a flat space.
 *
 * @param[in]     _space  the space.
 * @param[in]     _plot   where the plot is.
 * @param[in]     _box    the box, in parts.
 * @param[in]     _apart  how much paper is between it and others.
 * @param[in,out] _path   the path.
 */
static
void
d_internal_chart_flat_box(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_rect2d             _box,
    double                       _apart,
    struct dj_path2d*            _path
)
{
    struct dj_rect2d box = d_internal_chart_flat_rect(_plot,
                                                      _box);

    (void)_space;

    // a thin one keeps a little of itself
    box.x0 += fmin(_apart / 2.0,
                   (box.x1 - box.x0) / 4.0);
    box.x1 -= fmin(_apart / 2.0,
                   (box.x1 - box.x0) / 4.0);
    box.y0 += fmin(_apart / 2.0,
                   (box.y1 - box.y0) / 4.0);
    box.y1 -= fmin(_apart / 2.0,
                   (box.y1 - box.y0) / 4.0);
    d_path2d_add_rect(_path,
                      box);

    return;
}

/**
 * @brief Gives one of render's axes what is along a way.
 *
 * @param[in,out] _out   the axis.
 * @param[in]     _axis  what is along it.
 * @param[in,out] _axes  the axes it is one of.
 */
static
void
d_internal_chart_flat_axis(
    struct dj_axis2d*           _out,
    const struct dj_chart_axis* _axis,
    struct dj_axes2d*           _axes
)
{
    if (_axis->banded)
    {
        d_axis2d_names(_out,
                       (_axis->shown) ? _axis->words : NULL,
                       _axis->count,
                       false,
                       _axes);
    }
    else
    {
        d_axis2d_ticks(_out,
                       _axis->parts,
                       (_axis->shown) ? _axis->words : NULL,
                       _axis->count,
                       _axis->ground,
                       _axes);
    }

    _out->label = (_axis->shown) ? _axis->label : "";
    _out->ruled = _axis->ruled;
    _out->ref   = _axis->ref;

    return;
}

/**
 * @brief Both of render's axes about a flat plot, laid.
 *
 * @param[in] _axes   what is along each way.
 * @param[in] _look   what they look like.
 * @param[in] _whole  the room there is.
 * @return them.
 */
static
struct dj_axes2d
d_internal_chart_flat_axes(
    const struct dj_chart_axis _axes[2],
    const struct dj_look2d*    _look,
    struct dj_rect2d           _whole
)
{
    struct dj_axes2d axes;

    d_axes2d_init(&axes,
                  _look,
                  _whole);
    d_internal_chart_flat_axis(&axes.x,
                               &_axes[0],
                               &axes);
    d_internal_chart_flat_axis(&axes.y,
                               &_axes[1],
                               &axes);
    d_axes2d_lay(&axes,
                 0.0,
                 0.0);

    return axes;
}

/**
 * @brief Where a flat plot is among its words.
 *
 * @param[in] _space  the space.
 * @param[in] _axes   what is along each way.
 * @param[in] _look   what they look like.
 * @param[in] _whole  the room there is.
 * @return it.
 */
static
struct dj_rect2d
d_internal_chart_flat_lay(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole
)
{
    (void)_space;

    return d_internal_chart_flat_axes(_axes,
                                      _look,
                                      _whole).plot;
}

/**
 * @brief The axes of a flat plot, where the chart has put it.
 *
 * @param[in] _axes   what is along each way.
 * @param[in] _look   what they look like.
 * @param[in] _whole  the room there is.
 * @param[in] _plot   where the plot is.
 * @return them.
 */
static
struct dj_axes2d
d_internal_chart_flat_at(
    const struct dj_chart_axis _axes[2],
    const struct dj_look2d*    _look,
    struct dj_rect2d           _whole,
    struct dj_rect2d           _plot
)
{
    struct dj_axes2d axes = d_internal_chart_flat_axes(_axes,
                                                       _look,
                                                       _whole);
    const bool       down = ( (_axes[1].banded) &&
                              (!_axes[1].turned) );

    axes.plot          = _plot;
    axes.x.scale.start =
        (_axes[0].banded && _axes[0].turned) ? _plot.x1 : _plot.x0;
    axes.x.scale.end   =
        (_axes[0].banded && _axes[0].turned) ? _plot.x0 : _plot.x1;
    axes.y.scale.start =
        (down) ? _plot.y1 : ((_axes[1].banded) ? _plot.y0 : _plot.y1);
    axes.y.scale.end   =
        (down) ? _plot.y0 : ((_axes[1].banded) ? _plot.y1 : _plot.y0);

    return axes;
}

/**
 * @brief Draws the lines behind a flat plot's marks.
 *
 * @param[in]     _space  the space.
 * @param[in]     _axes   what is along each way.
 * @param[in]     _look   what they look like.
 * @param[in]     _whole  the room there is.
 * @param[in]     _plot   where the plot is.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_chart_flat_behind(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
)
{
    const struct dj_axes2d axes = d_internal_chart_flat_at(_axes,
                                                           _look,
                                                           _whole,
                                                           _plot);

    (void)_space;
    d_axes2d_draw_behind(&axes,
                         _scene);

    return;
}

/**
 * @brief Draws the line a flat plot's marks stand on, and the words about it.
 *
 * @param[in]     _space  the space.
 * @param[in]     _axes   what is along each way.
 * @param[in]     _look   what they look like.
 * @param[in]     _whole  the room there is.
 * @param[in]     _plot   where the plot is.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_chart_flat_before(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
)
{
    const struct dj_axes2d axes = d_internal_chart_flat_at(_axes,
                                                           _look,
                                                           _whole,
                                                           _plot);

    (void)_space;
    d_axes2d_draw_before(&axes,
                         _scene);

    return;
}

/*
d_chart_flat
  With render's axes about it.
*/
struct dj_chart_space
d_chart_flat(void)
{
    struct dj_chart_space space =
        d_chart_space_of("flat",
                         &d_internal_chart_flat_place);

    space.find   = &d_internal_chart_flat_find;
    space.box    = &d_internal_chart_flat_box;
    space.lay    = &d_internal_chart_flat_lay;
    space.behind = &d_internal_chart_flat_behind;
    space.before = &d_internal_chart_flat_before;
    space.bends  = false;

    return space;
}

// TURN
//   constant: once round, in radians.
#define TURN 6.283185307179586

/**
 * @brief Finds the middle of a round plot and how far out it goes: as far as it
 *        can, for what there is of the way round.
 *
 * @param[in]  _space   the space.
 * @param[in]  _plot    where the plot is.
 * @param[out] _middle  the middle.
 * @return how far out.
 */
static
double
d_internal_chart_round_reach(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_point2d*           _middle
)
{
    struct dj_rect2d box = d_rect2d_none();

    // where each end and each quarter between them is, for a ring one wide
    for (uint32_t at = 0u; at < 6u; ++at)
    {
        const double low     = fmin(_space->begin,
                                    _space->begin + _space->sweep);
        const double quarter = ceil(low * 4.0) / 4.0;
        const double turn    =
            (at < 4u)
            ? (quarter + ((double)at * 0.25))
            : ((at == 4u) ? low : (low + fabs(_space->sweep)));

        if (turn > (low + fabs(_space->sweep) + 1e-9))
        {
            continue;
        }

        box = d_rect2d_add(box,
                           sin(turn * TURN),
                           -cos(turn * TURN));
        box = d_rect2d_add(box,
                           sin(turn * TURN) * _space->inner,
                           -cos(turn * TURN) * _space->inner);
    }

    const double wide  = fmax(1e-3,
                              box.x1 - box.x0);
    const double high  = fmax(1e-3,
                              box.y1 - box.y0);
    const double reach = fmax(1.0,
                              fmin((_plot.x1 - _plot.x0) / wide,
                                   (_plot.y1 - _plot.y0) / high));

    _middle->x =
        ((_plot.x0 + _plot.x1) / 2.0) - (((box.x0 + box.x1) / 2.0) * reach);
    _middle->y =
        ((_plot.y0 + _plot.y1) / 2.0) - (((box.y0 + box.y1) / 2.0) * reach);

    return reach;
}

/**
 * @brief Where a point is in a round space.
 *
 * @param[in] _space  the space.
 * @param[in] _plot   where the plot is.
 * @param[in] _x      how far x is.
 * @param[in] _y      how far y is.
 * @return it.
 */
static
struct dj_point2d
d_internal_chart_round_place(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    double                       _x,
    double                       _y
)
{
    struct dj_point2d at;
    const double      reach = d_internal_chart_round_reach(_space,
                                                           _plot,
                                                           &at);
    const double      round = (_space->wide == D_CHART_WAY_X) ? _x : _y;
    const double      out   = (_space->wide == D_CHART_WAY_X) ? _y : _x;
    const double      angle = (_space->begin + (round * _space->sweep)) * TURN;
    const double      away  = reach * fmax(
        0.0,
        _space->inner + (out * (1.0 - _space->inner)));

    at.x += sin(angle) * away;
    at.y -= cos(angle) * away;

    return at;
}

/**
 * @brief Which parts a place of a round space is.
 *
 * @param[in]  _space  the space.
 * @param[in]  _plot   where the plot is.
 * @param[in]  _at     the place.
 * @param[out] _x      how far x is.
 * @param[out] _y      how far y is.
 * @return false for a place outside the plot.
 */
static
bool
d_internal_chart_round_find(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_point2d            _at,
    double*                      _x,
    double*                      _y
)
{
    struct dj_point2d middle;
    const double      reach = d_internal_chart_round_reach(_space,
                                                           _plot,
                                                           &middle);
    const double      x     = _at.x - middle.x;
    const double      y     = _at.y - middle.y;
    const double      out   =
        ((sqrt((x * x) + (y * y)) / reach) - _space->inner) / fmax(
            1e-9,
            1.0 - _space->inner);
    double            turn  =
        ((atan2(x,
                -y) / TURN) - _space->begin) * ((_space->sweep < 0.0)
                                                ? -1.0
                                                : 1.0);

    // so far round from where it begins, once at the most
    turn -= floor(turn);

    const double round = turn / fmax(1e-9,
                                     fabs(_space->sweep));

    *_x = (_space->wide == D_CHART_WAY_X) ? round : out;
    *_y = (_space->wide == D_CHART_WAY_X) ? out : round;

    return ( (out >= 0.0)  &&
             (out <= 1.0)  &&
             (round <= 1.0) );
}

/**
 * @brief Adds a box of a round space, which is a part of a ring.
 *
 * @param[in]     _space  the space.
 * @param[in]     _plot   where the plot is.
 * @param[in]     _box    the box, in parts.
 * @param[in]     _apart  how much paper is between it and others.
 * @param[in,out] _path   the path.
 */
static
void
d_internal_chart_round_box(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_rect2d             _box,
    double                       _apart,
    struct dj_path2d*            _path
)
{
    struct dj_point2d middle;
    const double      reach = d_internal_chart_round_reach(_space,
                                                           _plot,
                                                           &middle);
    const bool        wide  = (_space->wide == D_CHART_WAY_X);
    const double      from  =
        _space->begin + (((wide) ? _box.x0 : _box.y0) * _space->sweep);
    const double      to    =
        _space->begin + (((wide) ? _box.x1 : _box.y1) * _space->sweep);
    const double      low   = (wide) ? _box.y0 : _box.x0;
    const double      high  = (wide) ? _box.y1 : _box.x1;
    const double      by    = fabs(to - from) * TURN;

    if (by > 0.0)
    {
        d_path2d_add_sector(_path,
                            middle.x,
                            middle.y,
                            reach * fmax(
            0.0,
            _space->inner + (fmax(low,
                                  high) * (1.0 - _space->inner))),
                            reach * fmax(
            0.0,
            _space->inner + (fmin(low,
                                  high) * (1.0 - _space->inner))),
                            (fmin(from,
                                  to) - 0.25) * TURN,
                            fmin(by,
                                 TURN),
                            (by > (TURN - 1e-9)) ? 0.0 : _apart);
    }

    return;
}

/**
 * @brief How long a way of a round space is.
 *
 * @param[in] _space  the space.
 * @param[in] _plot   where the plot is.
 * @param[in] _way    which.
 * @return it.
 */
static
double
d_internal_chart_round_along(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    enum dj_chart_way            _way
)
{
    struct dj_point2d middle;
    const double      reach = d_internal_chart_round_reach(_space,
                                                           _plot,
                                                           &middle);

    return (_way == _space->wide)
           ? (reach * TURN * fabs(_space->sweep))
           : (reach * (1.0 - _space->inner));
}

/*
d_chart_round
  As large as the plot has room for.
*/
struct dj_chart_space
d_chart_round(
    enum dj_chart_way _round
)
{
    struct dj_chart_space space = d_chart_space_of(
                                      "round",
                                      &d_internal_chart_round_place);

    space.find   = &d_internal_chart_round_find;
    space.box    = &d_internal_chart_round_box;
    space.along  = &d_internal_chart_round_along;
    space.closes = true;
    space.wide   = _round;

    return space;
}

/**
 * @brief How far a point is from a straight line between two others.
 *
 * @param[in] _a  the one.
 * @param[in] _b  the other.
 * @param[in] _p  the point.
 * @return it.
 */
static
double
d_internal_chart_off(
    struct dj_point2d _a,
    struct dj_point2d _b,
    struct dj_point2d _p
)
{
    const double x    = _b.x - _a.x;
    const double y    = _b.y - _a.y;
    const double away = sqrt((x * x) + (y * y));

    if (away < 1e-9)
    {
        return sqrt(((_p.x - _a.x) * (_p.x - _a.x)) +
                    ((_p.y - _a.y) * (_p.y - _a.y)));
    }

    return fabs((x * (_p.y - _a.y)) - (y * (_p.x - _a.x))) / away;
}

/**
 * @brief Goes on from one point to another as the space bends.
 *
 * @param[in]     _space  the space.
 * @param[in]     _plot   where the plot is.
 * @param[in]     _a      the one, in parts.
 * @param[in]     _b      the other.
 * @param[in]     _depth  how many times it was cut in two.
 * @param[in,out] _path   the path, which is at the first of them.
 */
static
void
d_internal_chart_bent(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_point2d            _a,
    struct dj_point2d            _b,
    uint32_t                     _depth,
    struct dj_path2d*            _path
)
{
    struct dj_point2d       middle;
    const struct dj_point2d from = _space->place(_space,
                                                 _plot,
                                                 _a.x,
                                                 _a.y);
    const struct dj_point2d to   = _space->place(_space,
                                                 _plot,
                                                 _b.x,
                                                 _b.y);

    middle.x = (_a.x + _b.x) / 2.0;
    middle.y = (_a.y + _b.y) / 2.0;

    // the first few times whether it bends or not: what bends both ways has its
    // middle on the line
    if ( (_depth < 2u) ||
         ( (_depth < 10u) &&
           (d_internal_chart_off(from,
                                 to,
                                 _space->place(_space,
                                               _plot,
                                               middle.x,
                                               middle.y)) > 0.1) ) )
    {
        d_internal_chart_bent(_space,
                              _plot,
                              _a,
                              middle,
                              _depth + 1u,
                              _path);
        d_internal_chart_bent(_space,
                              _plot,
                              middle,
                              _b,
                              _depth + 1u,
                              _path);

        return;
    }

    d_path2d_line_to(_path,
                     to.x,
                     to.y);

    return;
}

/*
d_chart_space_run
  Cut finely enough where the space bends.
*/
void
d_chart_space_run(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    const struct dj_point2d*     _points,
    size_t                       _count,
    struct dj_path2d*            _path
)
{
    for (size_t at = 1u; at < _count; ++at)
    {
        if (_space->bends)
        {
            d_internal_chart_bent(_space,
                                  _plot,
                                  _points[at - 1u],
                                  _points[at],
                                  0u,
                                  _path);
        }
        else
        {
            const struct dj_point2d to = _space->place(_space,
                                                       _plot,
                                                       _points[at].x,
                                                       _points[at].y);

            d_path2d_line_to(_path,
                             to.x,
                             to.y);
        }
    }

    return;
}

/*
d_chart_space_box
  Round its corners, where the space has nothing better.
*/
void
d_chart_space_box(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    struct dj_rect2d             _box,
    double                       _apart,
    struct dj_path2d*            _path
)
{
    const struct dj_point2d corners[5] =
        { { _box.x0, _box.y0 }, { _box.x1, _box.y0 }, { _box.x1, _box.y1 },
          { _box.x0, _box.y1 }, { _box.x0, _box.y0 } };

    if (_space->box)
    {
        _space->box(_space,
                    _plot,
                    _box,
                    _apart,
                    _path);

        return;
    }

    const struct dj_point2d first = _space->place(_space,
                                                  _plot,
                                                  _box.x0,
                                                  _box.y0);

    d_path2d_move_to(_path,
                     first.x,
                     first.y);
    d_chart_space_run(_space,
                      _plot,
                      corners,
                      5u,
                      _path);
    d_path2d_close(_path);

    return;
}

/*
d_chart_space_along
  As wide or as high as the plot, unless the space says.
*/
double
d_chart_space_along(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    enum dj_chart_way            _way
)
{
    if (_space->along)
    {
        return _space->along(_space,
                             _plot,
                             _way);
    }

    return (_way == D_CHART_WAY_X)
           ? (_plot.x1 - _plot.x0)
           : (_plot.y1 - _plot.y0);
}


//==============================================================================
// 2.  WHAT IS ABOUT THEM
//==============================================================================

/**
 * @brief Where a tick of a way is, at one end of the other.
 *
 * @param[in] _space   the space.
 * @param[in] _plot    where the plot is.
 * @param[in] _way     which.
 * @param[in] _part    where along it.
 * @param[in] _across  how far along the other.
 * @return it.
 */
static
struct dj_point2d
d_internal_chart_tick(
    const struct dj_chart_space* _space,
    struct dj_rect2d             _plot,
    enum dj_chart_way            _way,
    double                       _part,
    double                       _across
)
{
    return (_way == D_CHART_WAY_X) ? _space->place(_space,
                                                   _plot,
                                                   _part,
                                                   _across) : _space->place(
        _space,
        _plot,
        _across,
        _part);
}

/**
 * @brief Draws the lines at the ticks of a way.
 *
 * @param[in]     _space  the space.
 * @param[in]     _axis   what is along it.
 * @param[in]     _way    which.
 * @param[in]     _look   what it looks like.
 * @param[in]     _plot   where the plot is.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_chart_rules(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis*  _axis,
    enum dj_chart_way            _way,
    const struct dj_look2d*      _look,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
)
{
    for (uint32_t at = 0u; ( (_axis->ruled) &&
                             (at < _axis->count) ); ++at)
    {
        struct dj_point2d       ends[2];
        struct dj_path2d        path;
        const struct dj_point2d first = d_internal_chart_tick(_space,
                                                              _plot,
                                                              _way,
                                                              _axis->parts[at],
                                                              0.0);

        ends[0].x = (_way == D_CHART_WAY_X) ? _axis->parts[at] : 0.0;
        ends[0].y = (_way == D_CHART_WAY_X) ? 0.0 : _axis->parts[at];
        ends[1].x = (_way == D_CHART_WAY_X) ? _axis->parts[at] : 1.0;
        ends[1].y = (_way == D_CHART_WAY_X) ? 1.0 : _axis->parts[at];
        d_path2d_init(&path);
        d_path2d_move_to(&path,
                         first.x,
                         first.y);
        d_chart_space_run(_space,
                          _plot,
                          ends,
                          2u,
                          &path);

        struct dj_scene2d_item* line = d_scene2d_path(_scene,
                                                      &path);

        line->fill   = d_scene2d_paint_none();
        line->stroke = d_scene2d_stroke_of(_look->grid,
                                           1.0);
        line->role   = _look->roles.grid;
        d_path2d_release(&path);
    }

    return;
}

/**
 * @brief Writes the words at the ticks of a way, each beyond the end of its
 *        line.
 *
 * @param[in]     _space  the space.
 * @param[in]     _axis   what is along it.
 * @param[in]     _way    which.
 * @param[in]     _look   what it looks like.
 * @param[in]     _plot   where the plot is.
 * @param[in,out] _scene  the scene.
 */
static
void
d_internal_chart_words(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis*  _axis,
    enum dj_chart_way            _way,
    const struct dj_look2d*      _look,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
)
{
    // those that are side by side are about the plot, and the others where it
    // begins
    const double end =
        ( (_way == _space->wide) &&
          (_space->closes) ) ? 1.0 : (_space->closes) ? _axis->across : 0.0;
    const double in  = (end == 1.0) ? 0.99 : (end + 0.01);

    for (uint32_t at = 0u; ( (_axis->shown) &&
                             (at < _axis->count) ); ++at)
    {
        const struct dj_point2d      place  = d_internal_chart_tick(
                                                  _space,
                                                  _plot,
                                                  _way,
                                                  _axis->parts[at],
                                                  end);
        const struct dj_point2d      inside = d_internal_chart_tick(
                                                  _space,
                                                  _plot,
                                                  _way,
                                                  _axis->parts[at],
                                                  in);
        const double                 x      = place.x - inside.x;
        const double                 y      = place.y - inside.y;
        const double                 away   = fmax(1e-9,
                                                   sqrt((x * x) + (y * y)));
        const enum dj_scene2d_anchor anchor =
            ((x / away) > 0.3)
            ? D_SCENE2D_ANCHOR_START
            : ((x / away) < -0.3)
            ? D_SCENE2D_ANCHOR_END
            : D_SCENE2D_ANCHOR_MIDDLE;
        struct dj_scene2d_item*      word;

        // the last of a way that closes is where the first is
        if ( (_way == _space->wide)        &&
             (_space->closes)              &&
             (fabs(_space->sweep) >= 1.0)  &&
             (at > 0u)                     &&
             (_axis->parts[at] >= (_axis->parts[0] + 1.0 - 1e-6)) )
        {
            continue;
        }

        const double left = place.x + ((x / away) * 7.0);
        const double down =
            place.y + ((y / away) * ((_look->text * 0.5) + 6.0)) +
            (_look->text * 0.35);

        // those that are in a plot are to be read on what is drawn there
        if ( (_way != _space->wide) &&
             (_space->closes) )
        {
            const double            wide  = d_text2d_width(
                                                _axis->words[at],
                                                strlen(_axis->words[at]),
                                                _look->text,
                                                400);
            struct dj_scene2d_item* paper = d_scene2d_rect(
                _scene,
                left - ((anchor == D_SCENE2D_ANCHOR_END)
                        ? wide
                        : (anchor == D_SCENE2D_ANCHOR_MIDDLE)
                        ? (wide / 2.0)
                        : 0.0) - 2.0,
                down - (_look->text * 0.86),
                wide + 4.0,
                _look->text + 1.0,
                3.0);

            paper->fill    = _look->paper;
            paper->opacity = 0.75;
        }

        word       = d_scene2d_text(_scene,
                                    left,
                                    down,
                                    _axis->words[at],
                                    strlen(_axis->words[at]),
                                    _look->text,
                                    400,
                                    anchor);
        word->fill = _look->quiet;
        word->role = _look->roles.tick;
    }

    return;
}

/*
d_chart_space_lay
  As the space does it, or with room for the widest word.
*/
struct dj_rect2d
d_chart_space_lay(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole
)
{
    struct dj_rect2d plot      = _whole;
    double           widest[2] = { 0.0, 0.0 };

    if (_space->lay)
    {
        return _space->lay(_space,
                           _axes,
                           _look,
                           _whole);
    }

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        for (uint32_t at = 0u; ( (_axes[way].shown) &&
                                 (at < _axes[way].count) ); ++at)
        {
            widest[way] = fmax(widest[way],
                               d_text2d_width(_axes[way].words[at],
                                              strlen(_axes[way].words[at]),
                                              _look->text,
                                              400));
        }
    }

    // words round a plot take as much on each side; the others are at its left,
    // unless it is there that those are too
    const uint32_t wide  = (uint32_t)_space->wide;
    const double   about = (_axes[wide].shown) ? (widest[wide] + 9.0) : 0.0;
    const double   over  = (_axes[wide].shown) ? (_look->text + 10.0) : 2.0;
    const double   aside =
        (_axes[1u - wide].shown) ? (widest[1u - wide] + 9.0) : 0.0;

    plot.x0 += (_space->closes) ? fmax(about,
                                       2.0) : fmax(aside,
                                                   fmax(widest[wide] / 2.0,
                                                        2.0));
    plot.x1 -= (_space->closes) ? fmax(about,
                                       2.0) : fmax(widest[wide] / 2.0,
                                                   2.0);
    plot.y0 += over;
    plot.y1 -= over;
    plot.x1  = fmax(plot.x1,
                    plot.x0 + 24.0);
    plot.y1  = fmax(plot.y1,
                    plot.y0 + 24.0);

    return plot;
}

/*
d_chart_space_behind
  As the space does it, or from one end of the other way to the other.
*/
void
d_chart_space_behind(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
)
{
    if (_space->behind)
    {
        _space->behind(_space,
                       _axes,
                       _look,
                       _whole,
                       _plot,
                       _scene);

        return;
    }

    d_internal_chart_rules(_space,
                           &_axes[1],
                           D_CHART_WAY_Y,
                           _look,
                           _plot,
                           _scene);
    d_internal_chart_rules(_space,
                           &_axes[0],
                           D_CHART_WAY_X,
                           _look,
                           _plot,
                           _scene);

    return;
}

/*
d_chart_space_before
  As the space does it, or each beyond the end of its line.
*/
void
d_chart_space_before(
    const struct dj_chart_space* _space,
    const struct dj_chart_axis   _axes[2],
    const struct dj_look2d*      _look,
    struct dj_rect2d             _whole,
    struct dj_rect2d             _plot,
    struct dj_scene2d*           _scene
)
{
    if (_space->before)
    {
        _space->before(_space,
                       _axes,
                       _look,
                       _whole,
                       _plot,
                       _scene);

        return;
    }

    for (uint32_t way = 0u; way < 2u; ++way)
    {
        d_scene2d_begin(_scene,
                        _axes[way].ref,
                        0.0,
                        0.0)->role = _look->roles.axis;
        d_internal_chart_words(_space,
                               &_axes[way],
                               (enum dj_chart_way)way,
                               _look,
                               _plot,
                               _scene);
        d_scene2d_end(_scene);
    }

    return;
}
