/*******************************************************************************
* djinterp [render]                                                   affine2d.h
*
* Points, boxes and transforms of the plane: what the render module's 2D side
* is measured in.
*   Lengths are doubles, x grows to the right and y down, as a page's and a
* picture's do; an angle is in radians, and one that grows turns clockwise as
* it is seen. A transform is SVG's six numbers in SVG's order, so that a
* matrix(a b c d e f) is one as it stands: x' = a x + c y + e and
* y' = b x + d y + f.
*   A box is its two corners. An empty one, d_rect2d_none's, has its first
* corner past its second, so that adding a point to it gives that point alone.
*
* HOW TO USE
* ----------
*     struct dj_affine2d view = d_affine2d_make_scale(2.0, 2.0);
*
*     view = d_affine2d_after(d_affine2d_make_translate(10.0, 0.0), view);
*     ...  // scaled, then moved
*     struct dj_point2d at = d_affine2d_apply(&view, 3.0, 4.0);
*
* OPTIONS
* -------
*   None: nothing in this header is chosen at run time.
*
* CONFIGURATION
* -------------
*   None: no knob of its own changes it. Every function is in the header.
*
*
* requires:  C99   <--> C23, or
*            C++98 <--> C++26
* path:      /inc/djinterp/modules/render/c/affine2d.h
* link(s):   TBA
* author(s): Samuel 'teer' Neal-Blim                         created: 2026.12.24
*                                                            revised: 2026.12.25
*******************************************************************************/

/*
TABLE OF CONTENTS
=================
1.  POINTS AND BOXES
    ----------------
    1.  Types
         1.  dj_point2d
         2.  dj_rect2d
    2.  Boxes
         1.  d_rect2d_none
         2.  d_rect2d_make
         3.  d_rect2d_is_none
         4.  d_rect2d_add
         5.  d_rect2d_join
         6.  d_rect2d_meet
         7.  d_rect2d_grow
         8.  d_rect2d_overlap
         9.  d_rect2d_contains
         10. d_rect2d_line_within
2.  TRANSFORMS
    ----------
    1.  Type
         1.  dj_affine2d
    2.  Making one
         1.  d_affine2d_identity
         2.  d_affine2d_make_translate
         3.  d_affine2d_make_scale
         4.  d_affine2d_make_rotate
         5.  d_affine2d_after
         6.  d_affine2d_invert
    3.  Using one
         1.  d_affine2d_apply
         2.  d_affine2d_apply_rect
         3.  d_affine2d_scale_of
*/

#ifndef DJINTERP_C_RENDER_AFFINE2D_H
#define DJINTERP_C_RENDER_AFFINE2D_H 1

// std
#include <math.h>     // cos, fabs, sin, sqrt, HUGE_VAL
#include <stdbool.h>  // bool
// djinterp
#include "../../../c/djinterp.h"  // framework root


D_EXTERN_C_BEGIN


//==============================================================================
// 1.  POINTS AND BOXES
//==============================================================================

// 1.1    Types
//------------------------------------------------------------------------------
// 1.1.1
// dj_point2d
//   struct: a place in the plane.
struct dj_point2d
{
    double x;
    double y;
};

// 1.1.2
// dj_rect2d
//   struct: a box, by its near corner and its far one.
struct dj_rect2d
{
    double x0;
    double y0;
    double x1;
    double y1;
};

// 1.2    Boxes
//------------------------------------------------------------------------------
// 1.2.1
/**
 * @brief The box that holds nothing.
 *
 * @return the box.
 */
D_STATIC_INLINE
struct dj_rect2d
d_rect2d_none(void)
{
    const struct dj_rect2d none = { HUGE_VAL, HUGE_VAL, -HUGE_VAL, -HUGE_VAL };

    return none;
}

// 1.2.2
/**
 * @brief A box by its near corner and its size.
 *
 * @param[in] _x       the near corner's x.
 * @param[in] _y       the near corner's y.
 * @param[in] _width   its width.
 * @param[in] _height  its height.
 * @return the box.
 */
D_STATIC_INLINE
struct dj_rect2d
d_rect2d_make(
    double _x,
    double _y,
    double _width,
    double _height
)
{
    struct dj_rect2d box;  // filled before it is read

    box.x0 = _x;
    box.y0 = _y;
    box.x1 = _x + _width;
    box.y1 = _y + _height;

    return box;
}

// 1.2.3
/**
 * @brief Whether a box holds nothing: a corner is past the other. A box of no
 *        width still holds the points on it.
 *
 * @param[in] _box  the box.
 * @return true if so.
 */
D_STATIC_INLINE
bool
d_rect2d_is_none(
    struct dj_rect2d _box
)
{
    return ( (_box.x0 > _box.x1) ||
             (_box.y0 > _box.y1) );
}

// 1.2.4
/**
 * @brief A box made large enough to hold a point.
 *
 * @param[in] _box  the box.
 * @param[in] _x    the point's x.
 * @param[in] _y    the point's y.
 * @return the larger box.
 */
D_STATIC_INLINE
struct dj_rect2d
d_rect2d_add(
    struct dj_rect2d _box,
    double           _x,
    double           _y
)
{
    _box.x0 = (_x < _box.x0) ? _x : _box.x0;
    _box.y0 = (_y < _box.y0) ? _y : _box.y0;
    _box.x1 = (_x > _box.x1) ? _x : _box.x1;
    _box.y1 = (_y > _box.y1) ? _y : _box.y1;

    return _box;
}

// 1.2.5
/**
 * @brief The least box that holds two others.
 *
 * @param[in] _a  one box.
 * @param[in] _b  the other.
 * @return the box; one of them where the other holds nothing.
 */
D_STATIC_INLINE
struct dj_rect2d
d_rect2d_join(
    struct dj_rect2d _a,
    struct dj_rect2d _b
)
{
    if (d_rect2d_is_none(_b))
    {
        return _a;
    }

    return d_rect2d_add(d_rect2d_add(_a,
                                     _b.x0,
                                     _b.y0),
                        _b.x1,
                        _b.y1);
}

// 1.2.6
/**
 * @brief What two boxes share.
 *
 * @param[in] _a  one box.
 * @param[in] _b  the other.
 * @return the box; one that holds nothing where they are apart.
 */
D_STATIC_INLINE
struct dj_rect2d
d_rect2d_meet(
    struct dj_rect2d _a,
    struct dj_rect2d _b
)
{
    _a.x0 = (_b.x0 > _a.x0) ? _b.x0 : _a.x0;
    _a.y0 = (_b.y0 > _a.y0) ? _b.y0 : _a.y0;
    _a.x1 = (_b.x1 < _a.x1) ? _b.x1 : _a.x1;
    _a.y1 = (_b.y1 < _a.y1) ? _b.y1 : _a.y1;

    return _a;
}

// 1.2.7
/**
 * @brief A box that is larger by as much on every side.
 *
 * @param[in] _box  the box; one that holds nothing still does.
 * @param[in] _by   how much; less than 0 for a smaller one.
 * @return the box; one that holds nothing where nothing is left of it.
 */
D_STATIC_INLINE
struct dj_rect2d
d_rect2d_grow(
    struct dj_rect2d _box,
    double           _by
)
{
    _box.x0 -= _by;
    _box.y0 -= _by;
    _box.x1 += _by;
    _box.y1 += _by;

    return _box;
}

// 1.2.8
/**
 * @brief Whether two boxes lie over each other: they share more than an edge.
 *
 * @param[in] _a  one box.
 * @param[in] _b  the other.
 * @return true if so; false where either has no area.
 */
D_STATIC_INLINE
bool
d_rect2d_overlap(
    struct dj_rect2d _a,
    struct dj_rect2d _b
)
{
    const struct dj_rect2d both = d_rect2d_meet(_a,
                                                _b);

    return ( (both.x0 < both.x1) &&
             (both.y0 < both.y1) );
}

// 1.2.9
/**
 * @brief Whether a place is in a box, its edges counted.
 *
 * @param[in] _box  the box.
 * @param[in] _x    the place, across.
 * @param[in] _y    the place, down.
 * @return true if so.
 */
D_STATIC_INLINE
bool
d_rect2d_contains(
    struct dj_rect2d _box,
    double           _x,
    double           _y
)
{
    return ( (_x >= _box.x0)  &&
             (_x <= _box.x1)  &&
             (_y >= _box.y0)  &&
             (_y <= _box.y1) );
}

// 1.2.10
/**
 * @brief How much of a straight line is in a box.
 *
 * @param[in] _box  the box.
 * @param[in] _a    where the line begins.
 * @param[in] _b    where it ends.
 * @return the length of what is in it; 0 for a line along an edge.
 */
D_STATIC_INLINE
double
d_rect2d_line_within(
    struct dj_rect2d  _box,
    struct dj_point2d _a,
    struct dj_point2d _b
)
{
    // how far in from each side it begins, and ends
    const double starts[4] = { _a.x - _box.x0, _box.x1 - _a.x,
                               _a.y - _box.y0, _box.y1 - _a.y };
    const double ends[4]   = { _b.x - _box.x0, _box.x1 - _b.x,
                               _b.y - _box.y0, _box.y1 - _b.y };
    double       enters    = 0.0;
    double       leaves    = 1.0;

    for (int at = 0; at < 4; ++at)
    {
        // past one side as a whole, it is nowhere in it
        if ( (starts[at] <= 0.0) &&
             (ends[at] <= 0.0) )
        {
            return 0.0;
        }

        if (starts[at] < 0.0)
        {
            const double part = starts[at] / (starts[at] - ends[at]);

            enters = (part > enters) ? part : enters;
        }
        else if (ends[at] < 0.0)
        {
            const double part = starts[at] / (starts[at] - ends[at]);

            leaves = (part < leaves) ? part : leaves;
        }
    }

    const double x = _b.x - _a.x;
    const double y = _b.y - _a.y;

    return (leaves > enters)
           ? ((leaves - enters) * sqrt((x * x) + (y * y)))
           : 0.0;
}


//==============================================================================
// 2.  TRANSFORMS
//==============================================================================

// 2.1    Type
//------------------------------------------------------------------------------
// 2.1.1
// dj_affine2d
//   struct: a transform that keeps lines straight and parallels parallel:
// SVG's matrix(a b c d e f).
struct dj_affine2d
{
    double a;
    double b;
    double c;
    double d;
    double e;
    double f;
};

// 2.2    Making one
//------------------------------------------------------------------------------
// 2.2.1
/**
 * @brief The transform that changes nothing.
 *
 * @return the transform.
 */
D_STATIC_INLINE
struct dj_affine2d
d_affine2d_identity(void)
{
    const struct dj_affine2d identity = { 1.0, 0.0, 0.0, 1.0, 0.0, 0.0 };

    return identity;
}

// 2.2.2
/**
 * @brief A move.
 *
 * @param[in] _x  how far to the right.
 * @param[in] _y  how far down.
 * @return the transform.
 */
D_STATIC_INLINE
struct dj_affine2d
d_affine2d_make_translate(
    double _x,
    double _y
)
{
    struct dj_affine2d made = d_affine2d_identity();

    made.e = _x;
    made.f = _y;

    return made;
}

// 2.2.3
/**
 * @brief A change of size about (0, 0).
 *
 * @param[in] _x  how many times as wide.
 * @param[in] _y  how many times as high.
 * @return the transform.
 */
D_STATIC_INLINE
struct dj_affine2d
d_affine2d_make_scale(
    double _x,
    double _y
)
{
    struct dj_affine2d made = d_affine2d_identity();

    made.a = _x;
    made.d = _y;

    return made;
}

// 2.2.4
/**
 * @brief A turn about (0, 0).
 *
 * @param[in] _angle  how far, clockwise as it is seen, in radians.
 * @return the transform.
 */
D_STATIC_INLINE
struct dj_affine2d
d_affine2d_make_rotate(
    double _angle
)
{
    struct dj_affine2d made = d_affine2d_identity();

    made.a = cos(_angle);
    made.b = sin(_angle);
    made.c = -made.b;
    made.d = made.a;

    return made;
}

// 2.2.5
/**
 * @brief One transform after another, as one.
 *
 * @param[in] _then   the one done second.
 * @param[in] _first  the one done first.
 * @return the transform: SVG's product, _then's matrix before _first's.
 */
D_STATIC_INLINE
struct dj_affine2d
d_affine2d_after(
    struct dj_affine2d _then,
    struct dj_affine2d _first
)
{
    struct dj_affine2d both;  // filled before it is read

    both.a = (_then.a * _first.a) + (_then.c * _first.b);
    both.b = (_then.b * _first.a) + (_then.d * _first.b);
    both.c = (_then.a * _first.c) + (_then.c * _first.d);
    both.d = (_then.b * _first.c) + (_then.d * _first.d);
    both.e = (_then.a * _first.e) + (_then.c * _first.f) + _then.e;
    both.f = (_then.b * _first.e) + (_then.d * _first.f) + _then.f;

    return both;
}

// 2.2.6
/**
 * @brief The transform that undoes another.
 *
 * @param[in]  _of   the transform.
 * @param[out] _out  receives the one that undoes it; the identity where none
 *                   does.
 * @return true, or false for one that flattens the plane, which nothing
 *         undoes.
 */
D_STATIC_INLINE
bool
d_affine2d_invert(
    struct dj_affine2d  _of,
    struct dj_affine2d* _out
)
{
    const double size = (_of.a * _of.d) - (_of.b * _of.c);

    *_out = d_affine2d_identity();

    // nothing left to undo it by; NaN is not greater either
    if (!(fabs(size) > 0.0))
    {
        return false;
    }

    _out->a = _of.d / size;
    _out->b = -_of.b / size;
    _out->c = -_of.c / size;
    _out->d = _of.a / size;
    _out->e = ((_of.c * _of.f) - (_of.d * _of.e)) / size;
    _out->f = ((_of.b * _of.e) - (_of.a * _of.f)) / size;

    return true;
}

// 2.3    Using one
//------------------------------------------------------------------------------
// 2.3.1
/**
 * @brief Where a transform puts a point.
 *
 * @param[in] _by  the transform.
 * @param[in] _x   the point's x.
 * @param[in] _y   the point's y.
 * @return the place.
 */
D_STATIC_INLINE
struct dj_point2d
d_affine2d_apply(
    const struct dj_affine2d* _by,
    double                    _x,
    double                    _y
)
{
    struct dj_point2d at;  // filled before it is read

    at.x = (_by->a * _x) + (_by->c * _y) + _by->e;
    at.y = (_by->b * _x) + (_by->d * _y) + _by->f;

    return at;
}

// 2.3.2
/**
 * @brief The least upright box that holds a transformed one.
 *
 * @param[in] _by   the transform.
 * @param[in] _box  the box.
 * @return the box; one that holds nothing for one that does.
 */
D_STATIC_INLINE
struct dj_rect2d
d_affine2d_apply_rect(
    const struct dj_affine2d* _by,
    struct dj_rect2d          _box
)
{
    struct dj_rect2d box = d_rect2d_none();

    if (d_rect2d_is_none(_box))
    {
        return box;
    }

    // each corner
    for (int at = 0; at < 4; ++at)
    {
        const struct dj_point2d corner =
            d_affine2d_apply(_by,
                             ((at & 1) != 0) ? _box.x1 : _box.x0,
                             ((at & 2) != 0) ? _box.y1 : _box.y0);

        box = d_rect2d_add(box,
                           corner.x,
                           corner.y);
    }

    return box;
}

// 2.3.3
/**
 * @brief How many times as long a transform makes things, taken over every
 *        way at once: the root of what it does to an area.
 *
 * @param[in] _by  the transform.
 * @return the scale, 0 or more.
 */
D_STATIC_INLINE
double
d_affine2d_scale_of(
    const struct dj_affine2d* _by
)
{
    return sqrt(fabs((_by->a * _by->d) - (_by->b * _by->c)));
}

D_EXTERN_C_END


#endif  // DJINTERP_C_RENDER_AFFINE2D_H
