/*******************************************************************************
* djinterp [render]                                              path2d_shapes.c
*
*   Paths of cubics, lines and arcs, drawn by path2d.h (path2d_shapes.h).
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/path2d_shapes.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.25
*                                                            revised: 2026.12.26
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/path2d_shapes.h"  // its header
// std
#include <math.h>    // atan2, cos, fabs, fmax, fmin, round, sin
#include <stdlib.h>  // free, malloc, qsort
#include <string.h>  // memcpy


//==============================================================================
// 1.  LINES
//==============================================================================

/**
 * @brief How far down a line goes for each unit across, from one point to
 *        another.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return it.
 */
static
double
d_internal_shapes_steep(
    struct dj_point2d _a,
    struct dj_point2d _b
)
{
    const double across = _b.x - _a.x;

    // one right over the other is a hair to its side
    return (_b.y - _a.y) / ((across < 0.0) ? fmin(across,
                                                  -1e-9) : fmax(across,
                                                                1e-9));
}

/**
 * @brief How steep a smooth line is at one of its points, so that it never goes
 *        past them.
 *
 * @param[in] _points  the points.
 * @param[in] _count   how many.
 * @param[in] _at      which.
 * @return how far down it goes for each unit across.
 */
static
double
d_internal_shapes_slope(
    const struct dj_point2d* _points,
    size_t                   _count,
    size_t                   _at
)
{
    const bool   first  = (_at == 0u);
    const bool   last   = ((_at + 1u) >= _count);
    const double before = (first) ? 0.0 : d_internal_shapes_steep(
                                              _points[_at - 1u],
                                              _points[_at]);
    const double after  = (last) ? 0.0 : d_internal_shapes_steep(
                                             _points[_at],
                                             _points[_at + 1u]);

    if ( (first) ||
         (last) )
    {
        return (first) ? after : before;
    }

    // level at a peak, and elsewhere no steeper than three of the lesser
    const double least = fmin(fabs(before),
                              fabs(after));
    const double mean  = (before + after) / 2.0;

    return ((before * after) <= 0.0) ? 0.0 : ((mean < 0.0) ? -1.0 : 1.0) * fmin(
        fabs(mean),
        3.0 * least);
}

/*
d_path2d_add_course
  A cubic for each step of a smooth one, whose handles are a third of it long.
*/
void
d_path2d_add_course(
    struct dj_path2d*        _path,
    const struct dj_point2d* _points,
    size_t                   _count,
    enum dj_path2d_course    _course
)
{
    for (size_t to = 1u; to < _count; ++to)
    {
        const struct dj_point2d a = _points[to - 1u];
        const struct dj_point2d b = _points[to];

        if (_course == D_PATH2D_COURSE_SMOOTH)
        {
            const double third   = (b.x - a.x) / 3.0;
            const double leaves  = d_internal_shapes_slope(_points,
                                                           _count,
                                                           to - 1u);
            const double arrives = d_internal_shapes_slope(_points,
                                                           _count,
                                                           to);

            d_path2d_cubic_to(_path,
                              a.x + third,
                              a.y + (leaves * third),
                              b.x - third,
                              b.y - (arrives * third),
                              b.x,
                              b.y);

            continue;
        }

        if (_course == D_PATH2D_COURSE_STEPPED)
        {
            const double middle = (a.x + b.x) / 2.0;

            d_path2d_line_to(_path,
                             middle,
                             a.y);
            d_path2d_line_to(_path,
                             middle,
                             b.y);
        }

        d_path2d_line_to(_path,
                         b.x,
                         b.y);
    }

    return;
}

/*
d_path2d_add_flow
  One cubic. A link that runs backwards, or barely ahead, still leaves the way
it says where its handles have a least length.
*/
void
d_path2d_add_flow(
    struct dj_path2d* _path,
    struct dj_point2d _a,
    struct dj_point2d _b,
    struct dj_point2d _way,
    double            _share,
    double            _least
)
{
    const double ahead  = ((_b.x - _a.x) * _way.x) + ((_b.y - _a.y) * _way.y);
    const double handle = fmax(fabs(ahead) * _share,
                               _least);

    d_path2d_cubic_to(_path,
                      _a.x + (_way.x * handle),
                      _a.y + (_way.y * handle),
                      _b.x - (_way.x * handle),
                      _b.y - (_way.y * handle),
                      _b.x,
                      _b.y);

    return;
}

/*
d_path2d_add_elbow
  Half way ahead, all of the way aside, and the other half.
*/
void
d_path2d_add_elbow(
    struct dj_path2d* _path,
    struct dj_point2d _a,
    struct dj_point2d _b,
    bool              _across,
    double            _round
)
{
    const double ahead = (_across) ? (_b.x - _a.x) : (_b.y - _a.y);
    const double aside = (_across) ? (_b.y - _a.y) : (_b.x - _a.x);
    const double round = fmin(_round,
                              fmin(fabs(ahead),
                                   fabs(aside)) / 2.0);
    const double on    = (ahead < 0.0) ? -round : round;
    const double off   = (aside < 0.0) ? -round : round;
    const double half  = ahead / 2.0;

    if (_across)
    {
        d_path2d_line_to(_path,
                         _a.x + half - on,
                         _a.y);
        d_path2d_quad_to(_path,
                         _a.x + half,
                         _a.y,
                         _a.x + half,
                         _a.y + off);
        d_path2d_line_to(_path,
                         _a.x + half,
                         _b.y - off);
        d_path2d_quad_to(_path,
                         _a.x + half,
                         _b.y,
                         _a.x + half + on,
                         _b.y);
    }
    else
    {
        d_path2d_line_to(_path,
                         _a.x,
                         _a.y + half - on);
        d_path2d_quad_to(_path,
                         _a.x,
                         _a.y + half,
                         _a.x + off,
                         _a.y + half);
        d_path2d_line_to(_path,
                         _b.x - off,
                         _a.y + half);
        d_path2d_quad_to(_path,
                         _b.x,
                         _a.y + half,
                         _b.x,
                         _a.y + half + on);
    }

    d_path2d_line_to(_path,
                     _b.x,
                     _b.y);

    return;
}


//==============================================================================
// 2.  OUTLINES
//==============================================================================

/*
d_path2d_add_barbs
  One line that turns at the tip.
*/
void
d_path2d_add_barbs(
    struct dj_path2d* _path,
    struct dj_point2d _tip,
    struct dj_point2d _way,
    double            _length,
    double            _angle
)
{
    const double angle = atan2(_way.y,
                               _way.x);

    d_path2d_move_to(_path,
                     _tip.x - (_length * cos(angle - _angle)),
                     _tip.y - (_length * sin(angle - _angle)));
    d_path2d_line_to(_path,
                     _tip.x,
                     _tip.y);
    d_path2d_line_to(_path,
                     _tip.x - (_length * cos(angle + _angle)),
                     _tip.y - (_length * sin(angle + _angle)));

    return;
}

/*
d_path2d_add_sector
  Out along one arc, and back along the other or through the middle.
*/
void
d_path2d_add_sector(
    struct dj_path2d* _path,
    double            _x,
    double            _y,
    double            _radius,
    double            _inner,
    double            _from,
    double            _by,
    double            _apart
)
{
    // the paper beside it is as wide at the middle as at the edge
    const double outer = (_apart > 0.0) ? fmin(_apart / 2.0 / _radius,
                                               _by * 0.4) : 0.0;
    const double inner = ( (_apart > 0.0) &&
                           (_inner > 0.0) ) ? fmin(_apart / 2.0 / _inner,
                                                   _by * 0.45) : 0.0;

    d_path2d_add_arc(_path,
                     _x,
                     _y,
                     _radius,
                     _from + outer,
                     _by - (outer * 2.0),
                     false);

    if (_inner > 0.0)
    {
        d_path2d_add_arc(_path,
                         _x,
                         _y,
                         _inner,
                         _from + _by - inner,
                         -(_by - (inner * 2.0)),
                         true);
    }
    else
    {
        d_path2d_line_to(_path,
                         _x,
                         _y);
    }

    d_path2d_close(_path);

    return;
}

// SQUARE, TRIANGLE, DIAMOND, PLUS, STAR
//   constants: the corners of each symbol that is not round, for one as large
// as a circle one wide.
static const struct dj_point2d SQUARE[4] =
    { { -0.8862, -0.8862 }, { 0.8862, -0.8862 }, { 0.8862, 0.8862 },
      { -0.8862, 0.8862 } };
static const struct dj_point2d TRIANGLE[3] =
    { { 0.0, -1.5551 }, { 1.3468, 0.7776 }, { -1.3468, 0.7776 } };
static const struct dj_point2d DIAMOND[4] =
    { { 0.0, -1.2533 }, { 1.2533, 0.0 }, { 0.0, 1.2533 }, { -1.2533, 0.0 } };
static const struct dj_point2d PLUS[12] =
    { { -0.3963, -1.189 }, { 0.3963, -1.189 }, { 0.3963, -0.3963 },
      { 1.189, -0.3963 }, { 1.189, 0.3963 }, { 0.3963, 0.3963 },
      { 0.3963, 1.189 }, { -0.3963, 1.189 }, { -0.3963, 0.3963 },
      { -1.189, 0.3963 }, { -1.189, -0.3963 }, { -0.3963, -0.3963 } };
static const struct dj_point2d STAR[10] =
    { { 0.0, -1.673 }, { 0.3756, -0.517 }, { 1.5911, -0.517 },
      { 0.6078, 0.1975 }, { 0.9834, 1.3535 }, { 0.0, 0.6391 },
      { -0.9834, 1.3535 }, { -0.6078, 0.1975 }, { -1.5911, -0.517 },
      { -0.3756, -0.517 } };

/*
d_path2d_add_symbol
  Its corners, put about the point; one that is down or aslant is another
turned.
*/
void
d_path2d_add_symbol(
    struct dj_path2d* _path,
    uint32_t          _symbol,
    double            _x,
    double            _y,
    double            _radius
)
{
    const enum dj_path2d_symbol symbol =
        (enum dj_path2d_symbol)(_symbol % D_PATH2D_SYMBOLS);
    const struct dj_point2d*    corners;
    size_t                      count;
    double                      turn = 0.0;

    switch (symbol)
    {
        case D_PATH2D_SYMBOL_SQUARE:
            corners = SQUARE;
            count   = 4u;

            break;

        case D_PATH2D_SYMBOL_DOWN:
        case D_PATH2D_SYMBOL_TRIANGLE:
            corners = TRIANGLE;
            count   = 3u;
            turn    = (symbol == D_PATH2D_SYMBOL_DOWN) ? 2.0 : 0.0;

            break;

        case D_PATH2D_SYMBOL_DIAMOND:
            corners = DIAMOND;
            count   = 4u;

            break;

        case D_PATH2D_SYMBOL_CROSS:
        case D_PATH2D_SYMBOL_PLUS:
            corners = PLUS;
            count   = 12u;
            turn    = (symbol == D_PATH2D_SYMBOL_CROSS) ? 0.5 : 0.0;

            break;

        case D_PATH2D_SYMBOL_STAR:
            corners = STAR;
            count   = 10u;

            break;

        case D_PATH2D_SYMBOL_CIRCLE:
        default:
            d_path2d_add_ellipse(_path,
                                 _x,
                                 _y,
                                 _radius,
                                 _radius);

            return;
    }

    const double across = cos(turn * 1.5707963267948966) * _radius;
    const double down   = sin(turn * 1.5707963267948966) * _radius;

    for (size_t at = 0u; at < count; ++at)
    {
        const double x = _x + (corners[at].x * across) - (corners[at].y * down);
        const double y = _y + (corners[at].x * down) + (corners[at].y * across);

        if (at == 0u)
        {
            d_path2d_move_to(_path,
                             x,
                             y);
        }
        else
        {
            d_path2d_line_to(_path,
                             x,
                             y);
        }
    }

    d_path2d_close(_path);

    return;
}

/**
 * @brief Which of two points is first from left to right, and from top to
 *        bottom where they are one over the other.
 *
 * @param[in] _a  one.
 * @param[in] _b  the other.
 * @return less than 0 for the first.
 */
static
int
d_internal_shapes_before(
    const void* _a,
    const void* _b
)
{
    const struct dj_point2d* a = (const struct dj_point2d*)_a;
    const struct dj_point2d* b = (const struct dj_point2d*)_b;

    if (a->x != b->x)
    {
        return (a->x < b->x) ? -1 : 1;
    }

    return (a->y < b->y) ? -1 : (a->y > b->y) ? 1 : 0;
}

/**
 * @brief Adds a point to a band about some points, and leaves out those the
 *        band then turns away from.
 *
 * @param[in,out] _band   the band.
 * @param[in]     _first  where the side of it begins that is being gone along.
 * @param[in]     _count  how many points it has.
 * @param[in]     _point  the point.
 * @return how many points the band has.
 */
static
size_t
d_internal_shapes_band(
    struct dj_point2d* _band,
    size_t             _first,
    size_t             _count,
    struct dj_point2d  _point
)
{
    size_t count = _count;

    while (count >= (_first + 2u))
    {
        const struct dj_point2d a = _band[count - 2u];
        const struct dj_point2d b = _band[count - 1u];

        if ((((b.x - a.x) * (_point.y - a.y)) -
             ((b.y - a.y) * (_point.x - a.x))) > 1e-9)
        {
            break;
        }

        count -= 1u;
    }

    _band[count] = _point;

    return count + 1u;
}

/*
d_path2d_add_hull
  The points from left to right, and the band under and over them.
*/
bool
d_path2d_add_hull(
    struct dj_path2d*        _path,
    const struct dj_point2d* _points,
    size_t                   _count
)
{
    struct dj_point2d* points = NULL;
    size_t             on     = 0u;

    if (_count == 0u)
    {
        return true;
    }

    // the points, and behind them as many places for the band, twice, and two
    // more
    if (_count < (((size_t)-1 / sizeof(struct dj_point2d)) / 4u))
    {
        points =
            (struct dj_point2d*)malloc(((_count * 3u) + 2u) *
                                       sizeof(struct dj_point2d));
    }

    if (!points)
    {
        _path->lost = true;

        return false;
    }

    struct dj_point2d* band = &points[_count];

    memcpy(points,
           _points,
           _count * sizeof(struct dj_point2d));
    qsort(points,
          _count,
          sizeof(struct dj_point2d),
          &d_internal_shapes_before);

    // under them from left to right, and over them back again; the last of one
    // side is the first of the other
    for (int side = 0; side < 2; ++side)
    {
        const size_t first = on;

        for (size_t at = 0u; at < _count; ++at)
        {
            on = d_internal_shapes_band(
                     band,
                     first,
                     on,
                     points[(side == 0) ? at : ((_count - 1u) - at)]);
        }

        on -= 1u;
    }

    d_path2d_add_polyline(_path,
                          band,
                          on,
                          (on > 2u));
    free(points);

    return true;
}
