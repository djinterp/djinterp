/*******************************************************************************
* djinterp [render]                                             path2d_outline.c
*
*   Dashes, and the shape a pen leaves along a path (path2d.h).
*   Each part of the path is gathered as knots, those in one place taken once,
* each with the way the path comes to it and the way it leaves: a curve's own
* tangent at its ends, so that a cap and a corner sit as they would on the
* curve and not on the lines that stand for it. The part's two sides are then
* walked: down the left and back up the right for a part left open, with a cap
* at each end, or as two rings for one that is closed. On the outside of a
* corner the join is drawn; within a curve it is always round. On the inside
* the two sides are cut where they meet, or, where the lines are too short to
* reach that far, run by way of the corner itself: every piece then goes round
* the same way, so that the nonzero rule fills them as one.
*
*
* requires:  C99 <--> C23
* path:      /src/djinterp/modules/render/c/path2d_outline.c
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.24
*******************************************************************************/
#include "../../../../../inc/djinterp/modules/render/c/path2d.h"  // corresponding header
// std
#include <math.h>     // acos, atan2, ceil, cos, fabs, floor, fmax, isfinite
#include <stdbool.h>  // bool
#include <stddef.h>   // size_t, NULL
#include <stdlib.h>   // realloc, free
// djinterp
#include "../../../../../inc/djinterp/c/dckdint.h"  // d_ckd_mul
#include "../../../../../inc/djinterp/c/djinterp.h"  // framework root
#include "../../../../../inc/djinterp/modules/render/c/affine2d.h"  // points
#include "./path2d_internal.h"  // dj_path2d_walk


//==============================================================================
// 1.  FILE-LOCAL DEFINITIONS
//==============================================================================

// HALF_TURN
//   constant: half a turn, in radians.
static const double HALF_TURN = 3.14159265358979323846;

// DASHES_MOST
//   constant: the most dashes a path is cut into; past it, the dashes are too
// short to see, and the path is drawn whole.
static const double DASHES_MOST = 1000000.0;

// dj_internal_path2d_knot
//   struct: a point of a part, and the ways the path comes to it and leaves.
struct dj_internal_path2d_knot
{
    struct dj_point2d at;
    struct dj_point2d in;      // unit vectors
    struct dj_point2d out;
    bool              smooth;  // it lies within a curve
};

// dj_internal_path2d_nib
//   struct: a pen at work: what it draws with, and the knots of the part it is
// on.
struct dj_internal_path2d_nib
{
    struct dj_path2d*               out;
    double                          half;   // half the pen's width
    enum dj_path2d_cap              cap;
    enum dj_path2d_join             join;
    double                          miter;  // the most widths a miter may reach
    double                          turn;   // the angle one line of an arc
                                            // spans
    struct dj_internal_path2d_knot* knots;
    size_t                          count;
    size_t                          capacity;
    bool                            begun;  // a point of the shape is drawn
    bool                            lost;
};

/**
 * @brief How far apart two points are.
 *
 * @param[in] _a  one point.
 * @param[in] _b  the other.
 * @return the distance.
 */
static
double
d_internal_path2d_apart(
    struct dj_point2d _a,
    struct dj_point2d _b
)
{
    const double x = _b.x - _a.x;
    const double y = _b.y - _a.y;

    return sqrt((x * x) + (y * y));
}

/**
 * @brief The unit vector from one point to another.
 *
 * @param[in] _a  one point.
 * @param[in] _b  the other, elsewhere.
 * @return the vector.
 */
static
struct dj_point2d
d_internal_path2d_way(
    struct dj_point2d _a,
    struct dj_point2d _b
)
{
    const double      length = d_internal_path2d_apart(_a,
                                                       _b);
    struct dj_point2d way;  // filled before it is read

    way.x = (_b.x - _a.x) / length;
    way.y = (_b.y - _a.y) / length;

    return way;
}

/**
 * @brief Draws the shape's next point, off a point of the path.
 *
 * @param[in,out] _nib  the pen.
 * @param[in]     _at   the point.
 * @param[in]     _x    how far off it, across.
 * @param[in]     _y    how far off it, down.
 */
static
void
d_internal_path2d_draw(
    struct dj_internal_path2d_nib* _nib,
    struct dj_point2d              _at,
    double                         _x,
    double                         _y
)
{
    if (_nib->begun)
    {
        d_path2d_line_to(_nib->out,
                         _at.x + _x,
                         _at.y + _y);
    }
    else
    {
        d_path2d_move_to(_nib->out,
                         _at.x + _x,
                         _at.y + _y);
    }

    _nib->begun = true;

    return;
}

/**
 * @brief Draws an arc about a point, clockwise as it is seen, both ends with
 *        it.
 *
 * @param[in,out] _nib   the pen.
 * @param[in]     _at    the point.
 * @param[in]     _off   from the point to where the arc begins.
 * @param[in]     _turn  how far round it goes; 0 or more.
 */
static
void
d_internal_path2d_round(
    struct dj_internal_path2d_nib* _nib,
    struct dj_point2d              _at,
    struct dj_point2d              _off,
    double                         _turn
)
{
    const double steps = fmax(1.0,
                              ceil(_turn / _nib->turn));

    for (double step = 0.0; step <= steps; step += 1.0)
    {
        const double angle = _turn * (step / steps);
        const double c     = cos(angle);
        const double s     = sin(angle);

        d_internal_path2d_draw(_nib,
                               _at,
                               (c * _off.x) - (s * _off.y),
                               (s * _off.x) + (c * _off.y));
    }

    return;
}

/**
 * @brief Draws the left side of a corner.
 *
 * @param[in,out] _nib     the pen.
 * @param[in]     _at      the corner.
 * @param[in]     _d0      the way the path comes to it.
 * @param[in]     _d1      the way it leaves.
 * @param[in]     _reach   how long the shorter line at the corner is.
 * @param[in]     _smooth  whether the corner lies within a curve.
 *
 * The sides meet at the corner plus the sum of the two ways' normals over
 * 1 + d0.d1: on the outside that is the miter's point, and on the inside where
 * the sides cut each other, as long as each line reaches that far.
 */
static
void
d_internal_path2d_corner(
    struct dj_internal_path2d_nib* _nib,
    struct dj_point2d              _at,
    struct dj_point2d              _d0,
    struct dj_point2d              _d1,
    double                         _reach,
    bool                           _smooth
)
{
    const struct dj_point2d n0    = { _d0.y * _nib->half, -_d0.x * _nib->half };
    const struct dj_point2d n1    = { _d1.y * _nib->half, -_d1.x * _nib->half };
    const double            cross = (_d0.x * _d1.y) - (_d0.y * _d1.x);
    const double            dot   = (_d0.x * _d1.x) + (_d0.y * _d1.y);
    const double            x     = (n0.x + n1.x) / (1.0 + dot);
    const double            y     = (n0.y + n1.y) / (1.0 + dot);
    const double            angle = fabs(atan2(cross,
                                               dot));

    // straight on, near enough
    if ( (fabs(cross) < 1e-9) &&
         (dot > 0.0) )
    {
        d_internal_path2d_draw(_nib,
                               _at,
                               n1.x,
                               n1.y);

        return;
    }

    // the inside: where the sides cut each other, or by way of the corner
    if (cross < -1e-12)
    {
        if ((_nib->half * (-cross / (1.0 + dot))) <= _reach)
        {
            d_internal_path2d_draw(_nib,
                                   _at,
                                   x,
                                   y);

            return;
        }

        d_internal_path2d_draw(_nib,
                               _at,
                               n0.x,
                               n0.y);
        d_internal_path2d_draw(_nib,
                               _at,
                               0.0,
                               0.0);
        d_internal_path2d_draw(_nib,
                               _at,
                               n1.x,
                               n1.y);

        return;
    }

    // a turn no larger than an arc's own lines make is drawn as one point
    if ( (_smooth) &&
         (angle <= _nib->turn) )
    {
        d_internal_path2d_draw(_nib,
                               _at,
                               x,
                               y);

        return;
    }

    if ( (_smooth) ||
         (_nib->join == D_PATH2D_JOIN_ROUND) )
    {
        d_internal_path2d_round(_nib,
                                _at,
                                n0,
                                angle);

        return;
    }

    // a miter reaches the root of 2 / (1 + d0.d1) half widths
    if ( (_nib->join == D_PATH2D_JOIN_MITER) &&
         ((_nib->miter * _nib->miter * (1.0 + dot)) >= 2.0) )
    {
        d_internal_path2d_draw(_nib,
                               _at,
                               x,
                               y);

        return;
    }

    d_internal_path2d_draw(_nib,
                           _at,
                           n0.x,
                           n0.y);
    d_internal_path2d_draw(_nib,
                           _at,
                           n1.x,
                           n1.y);

    return;
}

/**
 * @brief Draws one side of a knot.
 *
 * @param[in,out] _nib   the pen.
 * @param[in]     _a     the knot before it, on the way walked.
 * @param[in]     _b     the knot.
 * @param[in]     _c     the knot after it.
 * @param[in]     _back  whether the path is walked from its end, so that its
 *                       right side is the walk's left.
 */
static
void
d_internal_path2d_side(
    struct dj_internal_path2d_nib*        _nib,
    const struct dj_internal_path2d_knot* _a,
    const struct dj_internal_path2d_knot* _b,
    const struct dj_internal_path2d_knot* _c,
    bool                                  _back
)
{
    const struct dj_point2d d0     =
        { (_back) ? -_b->out.x : _b->in.x, (_back) ? -_b->out.y : _b->in.y };
    const struct dj_point2d d1     =
        { (_back) ? -_b->in.x : _b->out.x, (_back) ? -_b->in.y : _b->out.y };
    const double before = d_internal_path2d_apart(_a->at,
                                                  _b->at);
    const double after  = d_internal_path2d_apart(_b->at,
                                                  _c->at);

    d_internal_path2d_corner(_nib,
                             _b->at,
                             d0,
                             d1,
                             fmin(before,
                                  after),
                             _b->smooth);

    return;
}

/**
 * @brief Draws a line's end, from its left side round to its right.
 *
 * @param[in,out] _nib  the pen.
 * @param[in]     _at   the end.
 * @param[in]     _dx   the way the path comes to it, across.
 * @param[in]     _dy   the way it comes to it, down.
 */
static
void
d_internal_path2d_end(
    struct dj_internal_path2d_nib* _nib,
    struct dj_point2d              _at,
    double                         _dx,
    double                         _dy
)
{
    const struct dj_point2d n = { _dy * _nib->half, -_dx * _nib->half };

    if (_nib->cap == D_PATH2D_CAP_ROUND)
    {
        d_internal_path2d_round(_nib,
                                _at,
                                n,
                                HALF_TURN);

        return;
    }

    const double past = (_nib->cap == D_PATH2D_CAP_SQUARE) ? _nib->half : 0.0;

    d_internal_path2d_draw(_nib,
                           _at,
                           n.x + (_dx * past),
                           n.y + (_dy * past));
    d_internal_path2d_draw(_nib,
                           _at,
                           (_dx * past) - n.x,
                           (_dy * past) - n.y);

    return;
}

/**
 * @brief Draws what a pen leaves at one place: a dot, a square, or nothing.
 *
 * @param[in,out] _nib  the pen, its cap round or square.
 */
static
void
d_internal_path2d_dot(
    struct dj_internal_path2d_nib* _nib
)
{
    const struct dj_point2d at   = _nib->knots[0].at;
    const double            half = _nib->half;

    if (_nib->cap == D_PATH2D_CAP_ROUND)
    {
        const struct dj_point2d right = { half, 0.0 };

        d_internal_path2d_round(_nib,
                                at,
                                right,
                                2.0 * HALF_TURN);
    }
    else if (_nib->cap == D_PATH2D_CAP_SQUARE)
    {
        d_path2d_add_rect(_nib->out,
                          d_rect2d_make(at.x - half,
                                        at.y - half,
                                        2.0 * half,
                                        2.0 * half));
    }

    return;
}

/**
 * @brief Ends a piece of the shape.
 *
 * @param[in,out] _nib  the pen.
 */
static
void
d_internal_path2d_lift(
    struct dj_internal_path2d_nib* _nib
)
{
    if (_nib->begun)
    {
        d_path2d_close(_nib->out);
    }

    _nib->begun = false;

    return;
}

/**
 * @brief Draws the part of the path gathered, and forgets it.
 *
 * @param[in,out] _nib     the pen.
 * @param[in]     _closed  whether the part is closed.
 * @param[in]     _drawn   whether anything but a move was in it.
 */
static
void
d_internal_path2d_part(
    struct dj_internal_path2d_nib* _nib,
    bool                           _closed,
    bool                           _drawn
)
{
    struct dj_internal_path2d_knot* k     = _nib->knots;
    size_t                          count = _nib->count;

    _nib->count = 0u;

    // the last knot of a closed part is its first come to again
    if ( (_closed)                          &&
         (count > 1u)                       &&
         (k[count - 1u].at.x == k[0].at.x)  &&
         (k[count - 1u].at.y == k[0].at.y) )
    {
        count  -= 1u;
        k[0].in = k[count].in;
    }

    if ( (!_drawn) ||
         (count == 0u) )
    {
        return;
    }

    if (count == 1u)
    {
        d_internal_path2d_dot(_nib);
        d_internal_path2d_lift(_nib);

        return;
    }

    if (_closed)
    {
        // down the left, and in a ring of its own up the right
        for (size_t at = 0u; at < count; ++at)
        {
            d_internal_path2d_side(_nib,
                                   &k[(at + count - 1u) % count],
                                   &k[at],
                                   &k[(at + 1u) % count],
                                   false);
        }

        d_internal_path2d_lift(_nib);

        for (size_t at = count; at > 0u; --at)
        {
            d_internal_path2d_side(_nib,
                                   &k[at % count],
                                   &k[at - 1u],
                                   &k[(at + count - 2u) % count],
                                   true);
        }

        d_internal_path2d_lift(_nib);

        return;
    }

    for (size_t at = 1u; (at + 1u) < count; ++at)
    {
        d_internal_path2d_side(_nib,
                               &k[at - 1u],
                               &k[at],
                               &k[at + 1u],
                               false);
    }

    d_internal_path2d_end(_nib,
                          k[count - 1u].at,
                          k[count - 1u].in.x,
                          k[count - 1u].in.y);

    for (size_t at = count - 1u; at > 1u; --at)
    {
        d_internal_path2d_side(_nib,
                               &k[at],
                               &k[at - 1u],
                               &k[at - 2u],
                               true);
    }

    d_internal_path2d_end(_nib,
                          k[0].at,
                          -k[0].out.x,
                          -k[0].out.y);
    d_internal_path2d_lift(_nib);

    return;
}

/**
 * @brief Adds a knot, leaving the way it is come to.
 *
 * @param[in,out] _nib     the pen; lost on a failure.
 * @param[in]     _at      where.
 * @param[in]     _way     the way the path comes to it.
 * @param[in]     _smooth  whether it lies within a curve.
 */
static
void
d_internal_path2d_tie(
    struct dj_internal_path2d_nib* _nib,
    struct dj_point2d              _at,
    struct dj_point2d              _way,
    bool                           _smooth
)
{
    if (_nib->count == _nib->capacity)
    {
        const size_t                    capacity =
            (_nib->capacity == 0u) ? 64u : (_nib->capacity * 2u);
        size_t                          bytes;  // filled before it is read
        struct dj_internal_path2d_knot* grown    = NULL;

        if (!d_ckd_mul(&bytes,
                       capacity,
                       sizeof(struct dj_internal_path2d_knot)))
        {
            grown = (struct dj_internal_path2d_knot*)realloc(_nib->knots,
                                                             bytes);
        }

        if (!grown)
        {
            _nib->lost = true;

            return;
        }

        _nib->knots    = grown;
        _nib->capacity = capacity;
    }

    struct dj_internal_path2d_knot* knot = &_nib->knots[_nib->count++];

    knot->at     = _at;
    knot->in     = _way;
    knot->out    = _way;
    knot->smooth = _smooth;

    return;
}

/**
 * @brief The way a curve leaves its first point, or comes to its last.
 *
 * @param[in] _curve  its four points.
 * @param[in] _end    true for its last.
 * @param[in] _chord  the way of its line there, for a curve whose points are
 *                    all in one place.
 * @return the unit vector toward the first of its points that is elsewhere, or
 *         from the last that is.
 */
static
struct dj_point2d
d_internal_path2d_tangent(
    const struct dj_point2d _curve[4],
    bool                    _end,
    struct dj_point2d       _chord
)
{
    for (int each = 1; each < 4; ++each)
    {
        const struct dj_point2d a = _curve[(_end) ? (3 - each) : 0];
        const struct dj_point2d b = _curve[(_end) ? 3 : each];

        if (d_internal_path2d_apart(a,
                                    b) > 0.0)
        {
            return d_internal_path2d_way(a,
                                         b);
        }
    }

    return _chord;
}

/**
 * @brief Gathers a line of the part under the pen: its first end, where nothing
 *        is gathered yet, and its second, unless it is in the same place.
 *
 * @param[in,out] _nib   the pen; lost on a failure.
 * @param[in]     _walk  the walk, on the line.
 */
static
void
d_internal_path2d_gather(
    struct dj_internal_path2d_nib* _nib,
    const struct dj_path2d_walk*   _walk
)
{
    const struct dj_point2d none   = { 0.0, 0.0 };
    const bool              curve  = (_walk->curve_end > 0u);
    const double            length = d_internal_path2d_apart(_walk->from,
                                                             _walk->to);

    // a place that is no number is not gone to
    if ( (_nib->lost) ||
         (!isfinite(length)) )
    {
        return;
    }

    if (_nib->count == 0u)
    {
        d_internal_path2d_tie(_nib,
                              _walk->from,
                              none,
                              false);
    }

    if ( (_nib->lost) ||
         (length == 0.0) )
    {
        return;
    }

    const bool                      first  = ( (curve) &&
                                               (_walk->curve_at == 1u) );
    const bool                      last   =
        ( (curve) &&
          (_walk->curve_at == _walk->curve_end) );
    const struct dj_point2d         chord  = d_internal_path2d_way(_walk->from,
                                                                   _walk->to);
    const struct dj_point2d         leaves =
        (first) ? d_internal_path2d_tangent(_walk->curve,
                                            false,
                                            chord) : chord;
    const struct dj_point2d         comes  = (last) ? d_internal_path2d_tangent(
                                                          _walk->curve,
                                                          true,
                                                          chord) : chord;
    struct dj_internal_path2d_knot* before = &_nib->knots[_nib->count - 1u];

    before->out = leaves;

    // the first knot of a part is come to by no line
    if (_nib->count == 1u)
    {
        before->in = leaves;
    }

    d_internal_path2d_tie(_nib,
                          _walk->to,
                          comes,
                          ( (curve) &&
                            (!last) ));

    return;
}

/**
 * @brief The sum of a stroke's dashes and gaps, once round.
 *
 * @param[in] _stroke  the stroke.
 * @return the sum; 0 for dashes that make a whole line.
 */
static
double
d_internal_path2d_dashes(
    const struct dj_path2d_stroke* _stroke
)
{
    double sum = 0.0;

    for (size_t at = 0u; ( (_stroke->dashes != NULL) &&
                           (at < _stroke->dash_count) ); ++at)
    {
        // NaN is not 0 or more
        if ( (!(_stroke->dashes[at] >= 0.0)) ||
             (!isfinite(_stroke->dashes[at])) )
        {
            return 0.0;
        }

        sum += _stroke->dashes[at];
    }

    return sum;
}


//==============================================================================
// 2.  MAKING ANOTHER
//==============================================================================

// dj_internal_path2d_beat
//   struct: where a line is among its dashes.
struct dj_internal_path2d_beat
{
    const struct dj_path2d_stroke* stroke;
    size_t                         at;    // which length it is on, counted on
                                          // past the last
    double                         left;  // how much of it is left
    struct dj_path2d*              out;
    bool                           down;  // a dash is being drawn
};

/**
 * @brief Puts a beat where a part of the path begins.
 *
 * @param[in,out] _beat  the beat.
 * @param[in]     _sum   the dashes and gaps, once round.
 */
static
void
d_internal_path2d_beat_begin(
    struct dj_internal_path2d_beat* _beat,
    double                          _sum
)
{
    const struct dj_path2d_stroke* stroke = _beat->stroke;
    const double                   round  =
        ((stroke->dash_count % 2u) == 0u) ? _sum : (2.0 * _sum);
    double                         into   =
        (isfinite(stroke->dash_offset)) ? stroke->dash_offset : 0.0;

    // between 0 and once round, whichever way it was off
    into     -= floor(into / round) * round;
    _beat->at = 0u;

    // past the lengths that are over; one of none is over once it is passed,
    // and not where the part begins on it
    while ( (into > 0.0) &&
            (into >= stroke->dashes[_beat->at % stroke->dash_count]) )
    {
        into      -= stroke->dashes[_beat->at % stroke->dash_count];
        _beat->at += 1u;

        // rounding left more than there is
        if (_beat->at == (2u * stroke->dash_count))
        {
            into      = 0.0;
            _beat->at = 0u;
        }
    }

    _beat->left = stroke->dashes[_beat->at % stroke->dash_count] - into;
    _beat->down = false;

    return;
}

/**
 * @brief Draws the dashes that fall on one line.
 *
 * @param[in,out] _beat  the beat.
 * @param[in]     _a     the line's first end.
 * @param[in]     _b     its second, elsewhere.
 *
 * An even length is a dash and an odd one a gap. A dash of no length is drawn
 * a hair long, so that its cap knows which way the line runs.
 */
static
void
d_internal_path2d_beat_line(
    struct dj_internal_path2d_beat* _beat,
    struct dj_point2d               _a,
    struct dj_point2d               _b
)
{
    const struct dj_path2d_stroke* stroke = _beat->stroke;
    const struct dj_point2d        way    = d_internal_path2d_way(_a,
                                                                  _b);
    const double                   length =
        ((_b.x - _a.x) * way.x) + ((_b.y - _a.y) * way.y);
    double                         at     = 0.0;

    // a dash that would begin where the line ends begins the next line
    while (at < length)
    {
        const bool   dash = ((_beat->at % 2u) == 0u);
        const double end  = fmin(length,
                                 at + _beat->left);

        if ( (dash) &&
             (!_beat->down) )
        {
            d_path2d_move_to(_beat->out,
                             _a.x + (way.x * at),
                             _a.y + (way.y * at));
            _beat->down = true;
        }

        if (dash)
        {
            const double to = (end > at) ? end : (at + (1e-6 * stroke->width));

            d_path2d_line_to(_beat->out,
                             _a.x + (way.x * to),
                             _a.y + (way.y * to));
        }

        // the line ends within this length
        if ((at + _beat->left) > length)
        {
            _beat->left -= length - at;

            return;
        }

        at          = end;
        _beat->at  += 1u;
        _beat->left = stroke->dashes[_beat->at % stroke->dash_count];
        _beat->down = false;
    }

    return;
}

/*
d_path2d_dash
  Each part begins its dashes anew, as SVG has it.
*/
bool
d_path2d_dash(
    const struct dj_path2d*        _path,
    const struct dj_path2d_stroke* _stroke,
    double                         _tolerance,
    struct dj_path2d*              _out
)
{
    const double                   sum  = d_internal_path2d_dashes(_stroke);
    struct dj_internal_path2d_beat beat = { NULL, 0u, 0.0, NULL, false };
    struct dj_path2d_walk          walk;  // filled before it is read

    if ( (!(sum > 0.0)) ||
         (((d_path2d_length(_path,
                            _tolerance) / sum) * (double)_stroke->dash_count) >
          DASHES_MOST) )
    {
        return d_path2d_flatten(_path,
                                _tolerance,
                                _out);
    }

    beat.stroke = _stroke;
    beat.out    = _out;
    _out->lost  = ( (_out->lost) ||
                    (_path->lost) );
    d_internal_path2d_beat_begin(&beat,
                                 sum);
    d_path2d_internal_walk_begin(&walk,
                                 _path,
                                 _tolerance);

    while (d_path2d_internal_walk_next(&walk))
    {
        // a new part, whether it moves or goes on from a close
        if (walk.step == D_PATH2D_MOVE)
        {
            d_internal_path2d_beat_begin(&beat,
                                         sum);

            continue;
        }

        // a line of some length; NaN is of none
        if ( (fabs(walk.to.x - walk.from.x) + fabs(walk.to.y - walk.from.y)) >
             0.0 )
        {
            d_internal_path2d_beat_line(&beat,
                                        walk.from,
                                        walk.to);
        }

        if (walk.step == D_PATH2D_CLOSE)
        {
            d_internal_path2d_beat_begin(&beat,
                                         sum);
        }
    }

    return (!_out->lost);
}

/*
d_path2d_outline
  The dashes first, where there are any, as a path of their own; then each
part's knots gathered, and drawn round when the part ends.
*/
bool
d_path2d_outline(
    const struct dj_path2d*        _path,
    const struct dj_path2d_stroke* _stroke,
    double                         _tolerance,
    struct dj_path2d*              _out
)
{
    struct dj_internal_path2d_nib nib    = { 0 };
    struct dj_path2d              dashes;  // filled before it is read
    struct dj_path2d_walk         walk;    // filled before it is read
    const bool                    dashed =
        (d_internal_path2d_dashes(_stroke) > 0.0);
    bool                          drawn  = false;

    // no width, or none that is a number
    if (!(_stroke->width > 0.0))
    {
        return (!_out->lost);
    }

    d_path2d_init(&dashes);

    if (dashed)
    {
        (void)d_path2d_dash(_path,
                            _stroke,
                            _tolerance,
                            &dashes);
    }

    nib.knots = NULL;
    nib.out   = _out;
    nib.knots = NULL;
    nib.half  = _stroke->width / 2.0;
    nib.cap   = _stroke->cap;
    nib.join  = _stroke->join;
    nib.miter = _stroke->miter_limit;

    // a chord strays 1 - cos of half its angle from its circle
    nib.turn = (_tolerance < nib.half) ? fmax(
        0.01,
        2.0 * acos(1.0 - (_tolerance / nib.half))) : (HALF_TURN / 2.0);
    nib.turn = fmin(nib.turn,
                    HALF_TURN / 2.0);
    nib.lost = ( (_path->lost) ||
                 (dashes.lost) );
    d_path2d_internal_walk_begin(&walk,
                                 (dashed) ? &dashes : _path,
                                 _tolerance);

    while (d_path2d_internal_walk_next(&walk))
    {
        if (walk.step == D_PATH2D_MOVE)
        {
            d_internal_path2d_part(&nib,
                                   false,
                                   drawn);
            drawn = false;

            continue;
        }

        // a part that goes on from a close begins where that one did
        d_internal_path2d_gather(&nib,
                                 &walk);
        drawn = true;

        if (walk.step == D_PATH2D_CLOSE)
        {
            d_internal_path2d_part(&nib,
                                   true,
                                   true);
            drawn = false;
        }
    }

    d_internal_path2d_part(&nib,
                           false,
                           drawn);
    _out->lost = ( (_out->lost) ||
                   (nib.lost) );
    free(nib.knots);
    d_path2d_release(&dashes);

    return (!_out->lost);
}
