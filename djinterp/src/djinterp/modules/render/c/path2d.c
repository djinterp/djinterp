/*******************************************************************************
* djinterp [render]                                                     path2d.c
*
*   Paths: their memory, what is drawn in them, and what is measured of them.
* Every measure but the bounds is taken along a walk (path2d_internal.h), so a
* curve is flattened in one place.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/path2d.c
* link(s):   https://www.w3.org/TR/SVG2/implnote.html#ArcImplementationNotes
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.27
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // corresponding header
// std
#include <math.h>     // asin, atan2, ceil, cos, fabs, hypot, isfinite, sin
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // realloc, free
#include <string.h>   // memcpy
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_add, d_ckd_mul
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // points
#include "./path2d_internal.h"  // dj_path2d_walk
// re_std
#include "../../../../../inc/re_std/c/cstdint/dstdint.h"  // uint8_t, uint32_t


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// FULL_TURN, QUARTER_TURN
//   constants: a whole turn and a quarter, in radians.
static const double FULL_TURN    = 6.28318530717958647692;
static const double QUARTER_TURN = 1.57079632679489661923;

// ROUND_HANDLE
//   constant: how far along its tangent a quarter circle's curve reaches for
// its handle, a circle's radius being 1.
static const double ROUND_HANDLE = 0.55228474983079339840;

// LINES_MOST
//   constant: the most lines one curve is walked as.
static const uint32_t LINES_MOST = 4096u;

/**
 * @brief Room in a path for more verbs and points.
 *
 * @param[in,out] _path    the path; lost on a failure.
 * @param[in]     _verbs   how many more verbs.
 * @param[in]     _points  how many more points.
 * @return true, or false for a path that is lost.
 */
static
bool
d_internal_path2d_room(
    struct dj_path2d* _path,
    size_t            _verbs,
    size_t            _points
)
{
    size_t verbs;   // filled before it is read
    size_t points;  // filled before it is read

    if ( (_path->lost)        ||
         (d_ckd_add(&verbs,
                    _path->verb_count,
                    _verbs))  ||
         (d_ckd_add(&points,
                    _path->point_count,
                    _points)) )
    {
        _path->lost = true;

        return false;
    }

    if (verbs > _path->verb_capacity)
    {
        const size_t capacity = (verbs < 16u) ? 16u : (verbs + (verbs / 2u));
        uint8_t*     grown    = (uint8_t*)realloc(_path->verbs,
                                                  capacity);

        if (!grown)
        {
            _path->lost = true;

            return false;
        }

        _path->verbs         = grown;
        _path->verb_capacity = capacity;
    }

    if (points > _path->point_capacity)
    {
        const size_t       capacity =
            (points < 16u) ? 16u : (points + (points / 2u));
        size_t             bytes;  // filled before it is read
        struct dj_point2d* grown    = NULL;

        if (!d_ckd_mul(&bytes,
                       capacity,
                       sizeof(struct dj_point2d)))
        {
            grown = (struct dj_point2d*)realloc(_path->points,
                                                bytes);
        }

        if (!grown)
        {
            _path->lost = true;

            return false;
        }

        _path->points         = grown;
        _path->point_capacity = capacity;
    }

    return true;
}

/**
 * @brief Puts a verb and its points in a path, which has room for them.
 *
 * @param[in,out] _path    the path.
 * @param[in]     _verb    the verb.
 * @param[in]     _points  its points.
 */
static
void
d_internal_path2d_put(
    struct dj_path2d*        _path,
    enum dj_path2d_verb      _verb,
    const struct dj_point2d* _points
)
{
    const size_t count = D_PATH2D_VERB_POINTS(_verb);

    _path->verbs[_path->verb_count++] = (uint8_t)_verb;

    for (size_t at = 0u; at < count; ++at)
    {
        _path->points[_path->point_count++] = _points[at];
    }

    return;
}

/**
 * @brief Readies a path for a line or a curve: room for it, and a part begun
 *        for it to go on from.
 *
 * @param[in,out] _path  the path.
 * @param[in]     _x     where to begin where nothing has begun.
 * @param[in]     _y     where to begin where nothing has begun.
 * @return true, or false for a path that is lost.
 */
static
bool
d_internal_path2d_ready(
    struct dj_path2d* _path,
    double            _x,
    double            _y
)
{
    // after a close, where the closed part began; so every part has its move
    if (_path->verb_count == 0u)
    {
        d_path2d_move_to(_path,
                         _x,
                         _y);
    }
    else if (_path->verbs[_path->verb_count - 1u] == (uint8_t)D_PATH2D_CLOSE)
    {
        d_path2d_move_to(_path,
                         _path->start.x,
                         _path->start.y);
    }

    return d_internal_path2d_room(_path,
                                  1u,
                                  3u);
}

/**
 * @brief Where a path's drawing is: its last point, or where the part last
 *        closed began.
 *
 * @param[in] _path  the path.
 * @return the place; (0, 0) for an empty path.
 */
static
struct dj_point2d
d_internal_path2d_pen(
    const struct dj_path2d* _path
)
{
    const struct dj_point2d corner = { 0.0, 0.0 };

    if (_path->verb_count == 0u)
    {
        return corner;
    }

    return (_path->verbs[_path->verb_count - 1u] == D_PATH2D_CLOSE)
           ? _path->start
           : _path->points[_path->point_count - 1u];
}

/**
 * @brief How far apart two points are.
 *
 * @param[in] _a  one point.
 * @param[in] _b  the other.
 * @return the distance.
 */
static
double
d_internal_path2d_between(
    struct dj_point2d _a,
    struct dj_point2d _b
)
{
    const double x = _b.x - _a.x;
    const double y = _b.y - _a.y;

    return sqrt((x * x) + (y * y));
}

/**
 * @brief One coordinate of a cubic curve.
 *
 * @param[in] _p  the curve's four, in order.
 * @param[in] _t  how far along its parameter, 0 to 1.
 * @return the coordinate.
 */
static
double
d_internal_path2d_cubic(
    const double _p[4],
    double       _t
)
{
    const double u = 1.0 - _t;

    return (u * u * u * _p[0]) + (3.0 * u * u * _t * _p[1]) +
           (3.0 * u * _t * _t * _p[2]) + (_t * _t * _t * _p[3]);
}

/**
 * @brief The least and greatest a cubic's coordinate is between its ends.
 *
 * @param[in]     _p     the curve's four, in order.
 * @param[in,out] _low   the least so far.
 * @param[in,out] _high  the greatest so far.
 *
 * It turns where its slope, a quadratic, is 0; of the two forms of that one's
 * roots, each is taken where it loses nothing.
 */
static
void
d_internal_path2d_reach(
    const double _p[4],
    double*      _low,
    double*      _high
)
{
    const double a      = (_p[3] - _p[0]) + (3.0 * (_p[1] - _p[2]));
    const double b      = 2.0 * ((_p[0] - (2.0 * _p[1])) + _p[2]);
    const double c      = _p[1] - _p[0];
    const double inside = (b * b) - (4.0 * a * c);
    double       at[2]  = { -1.0, -1.0 };

    if (inside >= 0.0)
    {
        const double q =
            -0.5 * (b + ((b < 0.0) ? -sqrt(inside) : sqrt(inside)));

        at[0] = (a != 0.0) ? (q / a) : -1.0;
        at[1] = (q != 0.0) ? (c / q) : -1.0;
    }

    for (int root = 0; root < 2; ++root)
    {
        // NaN is in no range
        if ( (at[root] > 0.0) &&
             (at[root] < 1.0) )
        {
            const double value = d_internal_path2d_cubic(_p,
                                                         at[root]);

            *_low  = fmin(*_low,
                          value);
            *_high = fmax(*_high,
                          value);
        }
    }

    return;
}


//==============================================================================
// 2.  WALKS
//==============================================================================

/*
d_path2d_internal_walk_begin
  Nothing is read until the first step.
*/
void
d_path2d_internal_walk_begin(
    struct dj_path2d_walk*  _walk,
    const struct dj_path2d* _path,
    double                  _tolerance
)
{
    const struct dj_point2d corner = { 0.0, 0.0 };

    _walk->step      = D_PATH2D_MOVE;
    _walk->from      = corner;
    _walk->to        = corner;
    _walk->path      = _path;
    _walk->tolerance = _tolerance;
    _walk->verb      = 0u;
    _walk->point     = 0u;
    _walk->start     = corner;
    _walk->curve_at  = 0u;
    _walk->curve_end = 0u;

    return;
}

/**
 * @brief How many lines keep a cubic within a tolerance.
 *
 * @param[in] _curve      its four points.
 * @param[in] _tolerance  how far a line may stray.
 * @return how many, 1 to LINES_MOST.
 *
 * Wang's bound: a line over a part of the parameter 1/n long strays no more
 * than 3/4 of the larger second difference over n squared.
 */
static
uint32_t
d_internal_path2d_lines(
    const struct dj_point2d _curve[4],
    double                  _tolerance
)
{
    const double x0    = (_curve[0].x - (2.0 * _curve[1].x)) + _curve[2].x;
    const double y0    = (_curve[0].y - (2.0 * _curve[1].y)) + _curve[2].y;
    const double x1    = (_curve[1].x - (2.0 * _curve[2].x)) + _curve[3].x;
    const double y1    = (_curve[1].y - (2.0 * _curve[2].y)) + _curve[3].y;
    const double most  = sqrt(fmax((x0 * x0) + (y0 * y0),
                                   (x1 * x1) + (y1 * y1)));
    const double lines = ceil(sqrt((0.75 * most) / _tolerance));

    // NaN is not less than anything
    if (!(lines < (double)LINES_MOST))
    {
        return LINES_MOST;
    }

    return (lines < 1.0) ? 1u : (uint32_t)lines;
}

/*
d_path2d_internal_walk_next
  A curve under way gives its next line, and its last ends at the curve's own
end, to the bit. Otherwise the next verb is read.
*/
bool
d_path2d_internal_walk_next(
    struct dj_path2d_walk* _walk
)
{
    const struct dj_path2d* path = _walk->path;

    _walk->from = _walk->to;

    if (_walk->curve_at == _walk->curve_end)
    {
        if (_walk->verb == path->verb_count)
        {
            return false;
        }

        const enum dj_path2d_verb verb   =
            (enum dj_path2d_verb)path->verbs[_walk->verb++];
        const struct dj_point2d*  points = path->points + _walk->point;

        _walk->point += D_PATH2D_VERB_POINTS(verb);

        _walk->curve_at  = 0u;
        _walk->curve_end = 0u;

        if (verb != D_PATH2D_CUBIC)
        {
            _walk->step  = verb;
            _walk->to    = (verb == D_PATH2D_CLOSE) ? _walk->start : points[0];
            _walk->start = (verb == D_PATH2D_MOVE) ? points[0] : _walk->start;
            _walk->from  = (verb == D_PATH2D_MOVE) ? points[0] : _walk->from;

            return true;
        }

        _walk->curve[0]  = _walk->from;
        _walk->curve[1]  = points[0];
        _walk->curve[2]  = points[1];
        _walk->curve[3]  = points[2];
        _walk->curve_end = d_internal_path2d_lines(_walk->curve,
                                                   _walk->tolerance);
    }

    const double x[4] =
        { _walk->curve[0].x, _walk->curve[1].x, _walk->curve[2].x,
          _walk->curve[3].x };
    const double y[4] =
        { _walk->curve[0].y, _walk->curve[1].y, _walk->curve[2].y,
          _walk->curve[3].y };

    _walk->curve_at += 1u;
    _walk->step      = D_PATH2D_LINE;

    if (_walk->curve_at == _walk->curve_end)
    {
        _walk->to = _walk->curve[3];

        return true;
    }

    const double t = (double)_walk->curve_at / (double)_walk->curve_end;

    _walk->to.x = d_internal_path2d_cubic(x,
                                          t);
    _walk->to.y = d_internal_path2d_cubic(y,
                                          t);

    return true;
}


//==============================================================================
// 3.  A PATH'S LIFE
//==============================================================================

/*
d_path2d_stroke_init
  SVG's own defaults.
*/
void
d_path2d_stroke_init(
    struct dj_path2d_stroke* _stroke
)
{
    if (!_stroke)
    {
        return;
    }

    _stroke->width       = 1.0;
    _stroke->cap         = D_PATH2D_CAP_BUTT;
    _stroke->join        = D_PATH2D_JOIN_MITER;
    _stroke->miter_limit = 4.0;
    _stroke->dashes      = NULL;
    _stroke->dash_count  = 0u;
    _stroke->dash_offset = 0.0;

    return;
}

/*
d_path2d_init
  Every field 0.
*/
void
d_path2d_init(
    struct dj_path2d* _path
)
{
    const struct dj_path2d empty =
        { NULL, NULL, 0u, 0u, 0u, 0u, { 0.0, 0.0 }, false };

    *_path = empty;

    return;
}

/*
d_path2d_release
  Accepts NULL, as free does.
*/
void
d_path2d_release(
    struct dj_path2d* _path
)
{
    if (!_path)
    {
        return;
    }

    free(_path->verbs);
    free(_path->points);
    d_path2d_init(_path);

    return;
}

/*
d_path2d_clear
  The counts alone go back to 0.
*/
void
d_path2d_clear(
    struct dj_path2d* _path
)
{
    _path->verb_count  = 0u;
    _path->point_count = 0u;
    _path->lost        = false;

    return;
}

/*
d_path2d_is_whole
  What a failed growth left.
*/
bool
d_path2d_is_whole(
    const struct dj_path2d* _path
)
{
    return (!_path->lost);
}


//==============================================================================
// 4.  DRAWING
//==============================================================================

/*
d_path2d_move_to
  A move that would leave an empty part before it takes that part's place.
*/
void
d_path2d_move_to(
    struct dj_path2d* _path,
    double            _x,
    double            _y
)
{
    const struct dj_point2d to = { _x, _y };

    if ( (_path->verb_count > 0u) &&
         (_path->verbs[_path->verb_count - 1u] == D_PATH2D_MOVE) )
    {
        _path->points[_path->point_count - 1u] = to;
    }
    else if (d_internal_path2d_room(_path,
                                    1u,
                                    1u))
    {
        d_internal_path2d_put(_path,
                              D_PATH2D_MOVE,
                              &to);
    }

    _path->start = to;

    return;
}

/*
d_path2d_line_to
  One point; with nothing begun, it is where the path begins, as a canvas has
it.
*/
void
d_path2d_line_to(
    struct dj_path2d* _path,
    double            _x,
    double            _y
)
{
    const struct dj_point2d to = { _x, _y };

    if (_path->verb_count == 0u)
    {
        d_path2d_move_to(_path,
                         _x,
                         _y);

        return;
    }

    if (d_internal_path2d_ready(_path,
                                _x,
                                _y))
    {
        d_internal_path2d_put(_path,
                              D_PATH2D_LINE,
                              &to);
    }

    return;
}

/*
d_path2d_quad_to
  A quadratic is the cubic whose handles are two thirds of the way from each end
to the point that draws it.
*/
void
d_path2d_quad_to(
    struct dj_path2d* _path,
    double            _x1,
    double            _y1,
    double            _x,
    double            _y
)
{
    // the first point it draws from is the curve's own where nothing has begun
    if (!d_internal_path2d_ready(_path,
                                 _x1,
                                 _y1))
    {
        return;
    }

    const struct dj_point2d from = d_internal_path2d_pen(_path);
    const struct dj_point2d points[3] =
        { { from.x + ((_x1 - from.x) * (2.0 / 3.0)), from.y +
            ((_y1 - from.y) * (2.0 / 3.0)) },
          { _x + ((_x1 - _x) * (2.0 / 3.0)), _y + ((_y1 - _y) * (2.0 / 3.0)) },
          { _x, _y } };

    d_internal_path2d_put(_path,
                          D_PATH2D_CUBIC,
                          points);

    return;
}

/*
d_path2d_cubic_to
  Three points.
*/
void
d_path2d_cubic_to(
    struct dj_path2d* _path,
    double            _x1,
    double            _y1,
    double            _x2,
    double            _y2,
    double            _x,
    double            _y
)
{
    const struct dj_point2d points[3] =
        { { _x1, _y1 }, { _x2, _y2 }, { _x, _y } };

    if (d_internal_path2d_ready(_path,
                                _x1,
                                _y1))
    {
        d_internal_path2d_put(_path,
                              D_PATH2D_CUBIC,
                              points);
    }

    return;
}

/**
 * @brief Adds part of an ellipse as cubics, from where the path is.
 *
 * @param[in,out] _path  the path; its last point is where the arc begins.
 * @param[in]     _by    puts a circle of radius 1 about (0, 0) where the
 *                       ellipse is.
 * @param[in]     _from  the angle on that circle where the arc begins.
 * @param[in]     _turn  how far round it goes.
 *
 * A cubic follows a quarter of a circle within three parts in ten thousand of
 * its radius, so each quarter begun is one curve.
 */
static
void
d_internal_path2d_arc(
    struct dj_path2d*         _path,
    const struct dj_affine2d* _by,
    double                    _from,
    double                    _turn
)
{
    const double quarters = ceil((fabs(_turn) / QUARTER_TURN) - 1e-9);
    const int    count    = (quarters < 1.0) ? 1 : (int)quarters;
    const double step     = _turn / (double)count;
    const double reach    = (4.0 / 3.0) * tan(step / 4.0);

    for (int at = 0; at < count; ++at)
    {
        const double            a   = _from + (step * (double)at);
        const double            b   = a + step;
        const struct dj_point2d one = d_affine2d_apply(
                                          _by,
                                          cos(a) - (reach * sin(a)),
                                          sin(a) + (reach * cos(a)));
        const struct dj_point2d two = d_affine2d_apply(
                                          _by,
                                          cos(b) + (reach * sin(b)),
                                          sin(b) - (reach * cos(b)));
        const struct dj_point2d end = d_affine2d_apply(_by,
                                                       cos(b),
                                                       sin(b));

        d_path2d_cubic_to(_path,
                          one.x,
                          one.y,
                          two.x,
                          two.y,
                          end.x,
                          end.y);
    }

    return;
}

/**
 * @brief Whether numbers hold an ellipse's place, and its arcs' handles, which
 *        lie less than four times as far out.
 *
 * @param[in] _by  puts a circle of radius 1 about (0, 0) where the ellipse is.
 * @return true if so; false with an infinity or a NaN in it.
 */
static
bool
d_internal_path2d_is_placed(
    const struct dj_affine2d* _by
)
{
    return ( (isfinite(4.0 * _by->a))  &&
             (isfinite(4.0 * _by->b))  &&
             (isfinite(4.0 * _by->c))  &&
             (isfinite(4.0 * _by->d))  &&
             (isfinite(4.0 * _by->e))  &&
             (isfinite(4.0 * _by->f)) );
}

/*
d_path2d_arc_to
  SVG's way from an arc's ends to its middle (its appendix on arcs): the ends
are seen in the ellipse's own frame, where it is a circle of radius 1, and of
the two circles through both, the one is taken that the two choices name. How
far round it goes is told by how far apart the ends are there; the difference of
their two angles is lost where they are close. The last curve is made to end at
the point asked for, to the bit.
*/
void
d_path2d_arc_to(
    struct dj_path2d* _path,
    double            _rx,
    double            _ry,
    double            _rotation,
    bool              _large,
    bool              _sweep,
    double            _x,
    double            _y
)
{
    if (!d_internal_path2d_ready(_path,
                                 _x,
                                 _y))
    {
        return;
    }

    const struct dj_point2d from = d_internal_path2d_pen(_path);
    const double            c    = cos(_rotation);
    const double            s    = sin(_rotation);
    double                  rx   = fabs(_rx);
    double                  ry   = fabs(_ry);

    // no way to go, or nothing to go round
    if ( (from.x == _x) &&
         (from.y == _y) )
    {
        return;
    }

    if ( (!(rx > 0.0)) ||
         (!(ry > 0.0)) )
    {
        d_path2d_line_to(_path,
                         _x,
                         _y);

        return;
    }

    // half the way between the ends, in the ellipse's frame, and how far it is;
    // each is halved first, since the two may be too far apart for a number
    const double dx   = (from.x / 2.0) - (_x / 2.0);
    const double dy   = (from.y / 2.0) - (_y / 2.0);
    double       px   = ((c * dx) + (s * dy)) / rx;
    double       py   = ((c * dy) - (s * dx)) / ry;
    double       away = hypot(px,
                              py);

    // too small to reach: as large as just does
    if (away > 1.0)
    {
        rx  *= away;
        ry  *= away;
        px  /= away;
        py  /= away;
        away = 1.0;
    }

    const double             off    =
        sqrt((1.0 - away) * (1.0 + away)) * ((_large == _sweep) ? -1.0 : 1.0);
    const double             mx     = off * (py / away);
    const double             my     = -off * (px / away);
    const double             narrow = 2.0 * asin(away);
    const double             turn   = (_large) ? (FULL_TURN - narrow) : narrow;
    const struct dj_affine2d by     =
        { c * rx, s * rx, -s * ry, c * ry,
          (from.x / 2.0) + (_x / 2.0) + (c * mx * rx) - (s * my * ry),
          (from.y / 2.0) + (_y / 2.0) + (s * mx * rx) + (c * my * ry) };

    // no number holds where it lies
    if (!d_internal_path2d_is_placed(&by))
    {
        d_path2d_line_to(_path,
                         _x,
                         _y);

        return;
    }

    d_internal_path2d_arc(_path,
                          &by,
                          atan2(py - my,
                                px - mx),
                          (_sweep) ? turn : -turn);

    if (!_path->lost)
    {
        _path->points[_path->point_count - 1u].x = _x;
        _path->points[_path->point_count - 1u].y = _y;
    }

    return;
}

/*
d_path2d_close
  Nothing follows a close but a part of its own, so there is nothing to close
after one.
*/
void
d_path2d_close(
    struct dj_path2d* _path
)
{
    if ( (_path->verb_count == 0u) ||
         (_path->verbs[_path->verb_count - 1u] == D_PATH2D_CLOSE) )
    {
        return;
    }

    if (d_internal_path2d_room(_path,
                               1u,
                               0u))
    {
        d_internal_path2d_put(_path,
                              D_PATH2D_CLOSE,
                              NULL);
    }

    return;
}

/*
d_path2d_add_rect
  Four corners.
*/
void
d_path2d_add_rect(
    struct dj_path2d* _path,
    struct dj_rect2d  _box
)
{
    if (d_rect2d_is_none(_box))
    {
        return;
    }

    d_path2d_move_to(_path,
                     _box.x0,
                     _box.y0);
    d_path2d_line_to(_path,
                     _box.x1,
                     _box.y0);
    d_path2d_line_to(_path,
                     _box.x1,
                     _box.y1);
    d_path2d_line_to(_path,
                     _box.x0,
                     _box.y1);
    d_path2d_close(_path);

    return;
}

/*
d_path2d_add_round_rect
  CSS's rule for radii too large for their box: one factor for all four, the
least that any side asks.
*/
void
d_path2d_add_round_rect(
    struct dj_path2d* _path,
    struct dj_rect2d  _box,
    const double      _radii[4]
)
{
    if (d_rect2d_is_none(_box))
    {
        return;
    }

    const double width  = _box.x1 - _box.x0;
    const double height = _box.y1 - _box.y0;
    double       r[4]   = { 0.0, 0.0, 0.0, 0.0 };
    double       less   = 1.0;

    for (int at = 0; at < 4; ++at)
    {
        r[at] = (_radii[at] > 0.0) ? _radii[at] : 0.0;
    }

    for (int at = 0; at < 4; ++at)
    {
        const double side = ((at % 2) == 0) ? width : height;
        const double sum  = r[at] + r[(at + 1) % 4];

        less = (sum > side) ? fmin(less,
                                   side / sum) : less;
    }

    // square corners need no curves
    if ( (r[0] + r[1] + r[2] + r[3]) <= 0.0 )
    {
        d_path2d_add_rect(_path,
                          _box);

        return;
    }

    for (int at = 0; at < 4; ++at)
    {
        r[at] *= less;
    }

    // each side, then the corner at its end; a handle is what is left of the
    // radius after the curve's reach
    const double k = 1.0 - ROUND_HANDLE;

    d_path2d_move_to(_path,
                     _box.x0 + r[0],
                     _box.y0);
    d_path2d_line_to(_path,
                     _box.x1 - r[1],
                     _box.y0);
    d_path2d_cubic_to(_path,
                      _box.x1 - (r[1] * k),
                      _box.y0,
                      _box.x1,
                      _box.y0 + (r[1] * k),
                      _box.x1,
                      _box.y0 + r[1]);
    d_path2d_line_to(_path,
                     _box.x1,
                     _box.y1 - r[2]);
    d_path2d_cubic_to(_path,
                      _box.x1,
                      _box.y1 - (r[2] * k),
                      _box.x1 - (r[2] * k),
                      _box.y1,
                      _box.x1 - r[2],
                      _box.y1);
    d_path2d_line_to(_path,
                     _box.x0 + r[3],
                     _box.y1);
    d_path2d_cubic_to(_path,
                      _box.x0 + (r[3] * k),
                      _box.y1,
                      _box.x0,
                      _box.y1 - (r[3] * k),
                      _box.x0,
                      _box.y1 - r[3]);
    d_path2d_line_to(_path,
                     _box.x0,
                     _box.y0 + r[0]);
    d_path2d_cubic_to(_path,
                      _box.x0,
                      _box.y0 + (r[0] * k),
                      _box.x0 + (r[0] * k),
                      _box.y0,
                      _box.x0 + r[0],
                      _box.y0);
    d_path2d_close(_path);

    return;
}

/*
d_path2d_add_ellipse
  Four quarters, whose ends are exact.
*/
void
d_path2d_add_ellipse(
    struct dj_path2d* _path,
    double            _x,
    double            _y,
    double            _rx,
    double            _ry
)
{
    const double hx = _rx * ROUND_HANDLE;
    const double hy = _ry * ROUND_HANDLE;

    if ( (!(_rx >= 0.0)) ||
         (!(_ry >= 0.0)) )
    {
        return;
    }

    d_path2d_move_to(_path,
                     _x + _rx,
                     _y);
    d_path2d_cubic_to(_path,
                      _x + _rx,
                      _y + hy,
                      _x + hx,
                      _y + _ry,
                      _x,
                      _y + _ry);
    d_path2d_cubic_to(_path,
                      _x - hx,
                      _y + _ry,
                      _x - _rx,
                      _y + hy,
                      _x - _rx,
                      _y);
    d_path2d_cubic_to(_path,
                      _x - _rx,
                      _y - hy,
                      _x - hx,
                      _y - _ry,
                      _x,
                      _y - _ry);
    d_path2d_cubic_to(_path,
                      _x + hx,
                      _y - _ry,
                      _x + _rx,
                      _y - hy,
                      _x + _rx,
                      _y);
    d_path2d_close(_path);

    return;
}

/*
d_path2d_add_arc
  A turn at most, either way.
*/
void
d_path2d_add_arc(
    struct dj_path2d* _path,
    double            _x,
    double            _y,
    double            _radius,
    double            _from,
    double            _by,
    bool              _joined
)
{
    const double             turn  = fmax(-FULL_TURN,
                                          fmin(FULL_TURN,
                                               _by));
    const struct dj_affine2d by    = { _radius, 0.0, 0.0, _radius, _x, _y };
    const struct dj_point2d  begin = d_affine2d_apply(&by,
                                                      cos(_from),
                                                      sin(_from));

    if (_joined)
    {
        d_path2d_line_to(_path,
                         begin.x,
                         begin.y);
    }
    else
    {
        d_path2d_move_to(_path,
                         begin.x,
                         begin.y);
    }

    d_internal_path2d_arc(_path,
                          &by,
                          _from,
                          turn);

    return;
}

/*
d_path2d_add_polyline
  A move, then lines.
*/
void
d_path2d_add_polyline(
    struct dj_path2d*        _path,
    const struct dj_point2d* _points,
    size_t                   _count,
    bool                     _closed
)
{
    // room for all of it at once
    if ( (_count == 0u) ||
         (!d_internal_path2d_room(_path,
                                  _count + 1u,
                                  _count)) )
    {
        return;
    }

    d_path2d_move_to(_path,
                     _points[0].x,
                     _points[0].y);

    for (size_t at = 1u; at < _count; ++at)
    {
        d_internal_path2d_put(_path,
                              D_PATH2D_LINE,
                              &_points[at]);
    }

    if (_closed)
    {
        d_path2d_close(_path);
    }

    return;
}

/*
d_path2d_add_path
  The other's arrays after this one's, moved on the way.
*/
void
d_path2d_add_path(
    struct dj_path2d*         _path,
    const struct dj_path2d*   _other,
    const struct dj_affine2d* _by
)
{
    const struct dj_affine2d by = (_by) ? *_by : d_affine2d_identity();

    _path->lost = ( (_path->lost) ||
                    (_other->lost) );

    if ( (_other->verb_count == 0u) ||
         (!d_internal_path2d_room(_path,
                                  _other->verb_count,
                                  _other->point_count)) )
    {
        return;
    }

    memcpy(_path->verbs + _path->verb_count,
           _other->verbs,
           _other->verb_count);

    for (size_t at = 0u; at < _other->point_count; ++at)
    {
        _path->points[_path->point_count + at] = d_affine2d_apply(
                                                     &by,
                                                     _other->points[at].x,
                                                     _other->points[at].y);
    }

    _path->verb_count  += _other->verb_count;
    _path->point_count += _other->point_count;
    _path->start        = d_affine2d_apply(&by,
                                           _other->start.x,
                                           _other->start.y);

    return;
}

/*
d_path2d_transform
  The points, and the one the part being drawn began at.
*/
void
d_path2d_transform(
    struct dj_path2d*         _path,
    const struct dj_affine2d* _by
)
{
    for (size_t at = 0u; at < _path->point_count; ++at)
    {
        _path->points[at] = d_affine2d_apply(_by,
                                             _path->points[at].x,
                                             _path->points[at].y);
    }

    _path->start = d_affine2d_apply(_by,
                                    _path->start.x,
                                    _path->start.y);

    return;
}


//==============================================================================
// 5.  MEASURING
//==============================================================================

/*
d_path2d_bounds
  A line's ends; a curve's, and where it turns. A move that nothing is drawn
from is not in it.
*/
struct dj_rect2d
d_path2d_bounds(
    const struct dj_path2d* _path
)
{
    struct dj_rect2d         box    = d_rect2d_none();
    struct dj_point2d        pen    = { 0.0, 0.0 };
    struct dj_point2d        start  = { 0.0, 0.0 };
    const struct dj_point2d* points = _path->points;

    for (size_t at = 0u; at < _path->verb_count; ++at)
    {
        const enum dj_path2d_verb verb = (enum dj_path2d_verb)_path->verbs[at];
        const struct dj_point2d   end  =
            (verb == D_PATH2D_CLOSE)
            ? start
            : points[D_PATH2D_VERB_POINTS(verb) - 1u];

        if (verb == D_PATH2D_MOVE)
        {
            start = end;
        }
        else
        {
            box = d_rect2d_add(d_rect2d_add(box,
                                            pen.x,
                                            pen.y),
                               end.x,
                               end.y);
        }

        if (verb == D_PATH2D_CUBIC)
        {
            const double x[4] =
                { pen.x, points[0].x, points[1].x, points[2].x };
            const double y[4] =
                { pen.y, points[0].y, points[1].y, points[2].y };

            d_internal_path2d_reach(x,
                                    &box.x0,
                                    &box.x1);
            d_internal_path2d_reach(y,
                                    &box.y0,
                                    &box.y1);
        }

        pen     = end;
        points += D_PATH2D_VERB_POINTS(verb);
    }

    return box;
}

/**
 * @brief What a line adds to the count of times a path goes round a point.
 *
 * @param[in] _a  the line's first end.
 * @param[in] _b  its second.
 * @param[in] _x  the point.
 * @param[in] _y  the point.
 * @return 1 for a line that passes to the point's right going down, -1 going
 *         up, 0 for one that does not.
 *
 * A line counts from its upper end up to its lower one, that one left out, so
 * that two that meet at the point's height are counted once between them.
 */
static
int
d_internal_path2d_wind(
    struct dj_point2d _a,
    struct dj_point2d _b,
    double            _x,
    double            _y
)
{
    const bool              down = (_b.y > _a.y);
    const struct dj_point2d top  = (down) ? _a : _b;
    const struct dj_point2d end  = (down) ? _b : _a;

    if ( (_y < top.y)   ||
         (_y >= end.y)  ||
         (_a.y == _b.y) )
    {
        return 0;
    }

    const double x =
        top.x + ((end.x - top.x) * ((_y - top.y) / (end.y - top.y)));

    return (x > _x) ? ((down) ? 1 : -1) : 0;
}

/*
d_path2d_contains
  The lines to the point's right are counted, down one way and up the other. A
part left open is closed by a line of its own.
*/
bool
d_path2d_contains(
    const struct dj_path2d* _path,
    double                  _x,
    double                  _y,
    enum dj_path2d_rule     _rule,
    double                  _tolerance
)
{
    struct dj_path2d_walk walk;  // filled before it is read
    struct dj_point2d     pen   = { 0.0, 0.0 };
    struct dj_point2d     start = { 0.0, 0.0 };
    int                   turns = 0;

    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 _tolerance);

    while (d_path2d_internal_walk_next(&walk))
    {
        if (walk.step == D_PATH2D_MOVE)
        {
            turns += d_internal_path2d_wind(pen,
                                            start,
                                            _x,
                                            _y);
            start  = walk.to;
        }
        else
        {
            turns += d_internal_path2d_wind(walk.from,
                                            walk.to,
                                            _x,
                                            _y);
        }

        pen = walk.to;
    }

    turns += d_internal_path2d_wind(pen,
                                    start,
                                    _x,
                                    _y);

    return (_rule == D_PATH2D_EVENODD) ? ((turns % 2) != 0) : (turns != 0);
}

/*
d_path2d_distance
  The nearest place on each line: the point's own place along it, held between
its ends.
*/
double
d_path2d_distance(
    const struct dj_path2d* _path,
    double                  _x,
    double                  _y,
    double                  _tolerance
)
{
    struct dj_path2d_walk walk;  // filled before it is read
    double                nearest = HUGE_VAL;

    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 _tolerance);

    while (d_path2d_internal_walk_next(&walk))
    {
        const double            dx     = walk.to.x - walk.from.x;
        const double            dy     = walk.to.y - walk.from.y;
        const double            square = (dx * dx) + (dy * dy);
        const double            part   =
            (((_x - walk.from.x) * dx) + ((_y - walk.from.y) * dy)) / square;
        const double            held   =
            (square > 0.0) ? fmax(0.0,
                                  fmin(1.0,
                                       part)) : 0.0;
        const struct dj_point2d here   = { _x, _y };
        const struct dj_point2d there  =
            { walk.from.x + (dx * held), walk.from.y + (dy * held) };

        // a move draws nothing
        if (walk.step != D_PATH2D_MOVE)
        {
            nearest = fmin(nearest,
                           d_internal_path2d_between(here,
                                                     there));
        }
    }

    return nearest;
}

/*
d_path2d_length
  The sum of a walk's lines.
*/
double
d_path2d_length(
    const struct dj_path2d* _path,
    double                  _tolerance
)
{
    struct dj_path2d_walk walk;  // filled before it is read
    double                length = 0.0;

    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 _tolerance);

    while (d_path2d_internal_walk_next(&walk))
    {
        length += d_internal_path2d_between(walk.from,
                                            walk.to);
    }

    return length;
}

/*
d_path2d_point_at
  The line the way ends on, or the last one with any length.
*/
bool
d_path2d_point_at(
    const struct dj_path2d* _path,
    double                  _along,
    double                  _tolerance,
    struct dj_point2d*      _at,
    double*                 _angle
)
{
    struct dj_path2d_walk walk;  // filled before it is read
    double                left  = fmax(0.0,
                                       _along);
    bool                  found = false;

    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 _tolerance);

    while (d_path2d_internal_walk_next(&walk))
    {
        const double length = d_internal_path2d_between(walk.from,
                                                        walk.to);

        // a line of no length has no way to run
        if ( (walk.step == D_PATH2D_MOVE) ||
             (!(length > 0.0)) )
        {
            continue;
        }

        const double part = fmin(1.0,
                                 left / length);

        found  = true;
        _at->x = walk.from.x + ((walk.to.x - walk.from.x) * part);
        _at->y = walk.from.y + ((walk.to.y - walk.from.y) * part);

        if (_angle)
        {
            *_angle = atan2(walk.to.y - walk.from.y,
                            walk.to.x - walk.from.x);
        }

        if (left <= length)
        {
            break;
        }

        left -= length;
    }

    return found;
}

/*
d_path2d_flatten
  A walk's steps, drawn.
*/
bool
d_path2d_flatten(
    const struct dj_path2d* _path,
    double                  _tolerance,
    struct dj_path2d*       _out
)
{
    struct dj_path2d_walk walk;  // filled before it is read

    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 _tolerance);
    _out->lost = ( (_out->lost) ||
                   (_path->lost) );

    while (d_path2d_internal_walk_next(&walk))
    {
        if (walk.step == D_PATH2D_MOVE)
        {
            d_path2d_move_to(_out,
                             walk.to.x,
                             walk.to.y);
        }
        else if (walk.step == D_PATH2D_LINE)
        {
            d_path2d_line_to(_out,
                             walk.to.x,
                             walk.to.y);
        }
        else
        {
            d_path2d_close(_out);
        }
    }

    return (!_out->lost);
}
