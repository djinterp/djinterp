"""gen_c_math.plane - the text of plane.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

import textwrap

from .common import (DATE, FAMILIES, banner, by_knob, instantiate,
                     overload_section)
from .in_double import in_columns, in_double, where_narrow


# -----------------------------------------------------------------------------
# plane.h
# -----------------------------------------------------------------------------

PLANE_KERNELS = r"""

//==============================================================================
// 1.  THE KERNELS (long double and double)
//==============================================================================
// What a polygon's edges come to, in pairs (precision/exact_sum.h, section 2),
// each corner as its difference from the first: so a polygon far from the
// origin loses nothing by it.

// 1.1    An edge
//------------------------------------------------------------------------------

// dj_internal_plane_moments_ldbl
//   struct: of a polygon's edges, or of some, twice the area that they sweep
// about its first corner, and six times that area's moments.
struct dj_internal_plane_moments_ldbl
{
    struct dj_internal_math_near_ldbl area;
    struct dj_internal_math_near_ldbl x;
    struct dj_internal_math_near_ldbl y;
    bool                              within;   // every corner within reach
};

// d_internal_plane_edge_ldbl
//   the edge from _a to _b of a polygon whose first corner is _first, added to
// *_m; its moments only where _center. Each of its areas is two steps from what
// is exact, each of its moments four, and each edge adds one.
D_MATH_FN_KERNEL void
d_internal_plane_edge_ldbl(
    struct dj_internal_plane_moments_ldbl* _m,
    const long double*                     _first,
    const long double*                     _a,
    const long double*                     _b,
    bool                                   _center
)
{
    const struct dj_internal_math_near_ldbl ax =
        d_internal_math_near_less_ldbl(_a[0], _first[0]);
    const struct dj_internal_math_near_ldbl ay =
        d_internal_math_near_less_ldbl(_a[1], _first[1]);
    const struct dj_internal_math_near_ldbl bx =
        d_internal_math_near_less_ldbl(_b[0], _first[0]);
    const struct dj_internal_math_near_ldbl by =
        d_internal_math_near_less_ldbl(_b[1], _first[1]);
    const struct dj_internal_math_near_ldbl area =
        d_internal_math_near_cross_ldbl(ax, ay, bx, by);

    _m->area = d_internal_math_near_sum_ldbl(_m->area, area);

    if (_center)
    {
        _m->x = d_internal_math_near_sum_ldbl(
            _m->x, d_internal_math_near_product_ldbl(
                       d_internal_math_near_sum_ldbl(ax, bx), area));
        _m->y = d_internal_math_near_sum_ldbl(
            _m->y, d_internal_math_near_product_ldbl(
                       d_internal_math_near_sum_ldbl(ay, by), area));
    }

    return;
}

// d_internal_plane_mean_ldbl
//   _moment over three times _area, of _edges edges, beside _first: one of the
// center's coordinates, and how far off it may be in *_spare
// (d_internal_math_near_spare_ldbl).
D_MATH_FN_KERNEL struct dj_internal_math_pair_ldbl
d_internal_plane_mean_ldbl(
    struct dj_internal_math_near_ldbl _moment,
    struct dj_internal_math_near_ldbl _area,
    long double                       _edges,
    long double                       _first,
    long double*                      _spare
)
{
    const struct dj_internal_math_near_ldbl three =
        d_internal_math_near_product_ldbl(
            _area, d_internal_math_near_of_ldbl(
                       d_internal_math_pair_of_ldbl(3.0L, 0.0L)));
    const struct dj_internal_math_pair_ldbl q =
        d_internal_math_near_quotient_ldbl(
            _moment, d_internal_math_near_spare_ldbl(_moment, _edges + 4.0L),
            three, d_internal_math_near_spare_ldbl(three, _edges + 3.0L),
            _spare);

    return d_internal_math_near_beside_ldbl(_first, q, _spare);
}
"""

PLANE_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================
// Points are a caller's (x, y) pairs; a polygon's vertices are interleaved,
// x0 y0 x1 y1 ..., n of them. Each answer is the exact one, and each value the
// exact one rounded once: by pairs (section 1), and where those cannot tell by
// an exact sum of products. The _fast forms, one operation per statement in the
// family's own type, have neither. Each is a constant expression from C++14.


// @SECTION@.1    A segment, and the +x ray
//------------------------------------------------------------------------------

// d_plane_@S@_cross_fast
//   d_plane_cross_exact_@S@ in the family's own arithmetic: no digit of it is right
// where its two products cancel.
D_CONSTEXPR_CPP14_INLINE @T@
d_plane_@S@_cross_fast(
    const @T@* _a,
    const @T@* _b
)
{
    const @T@ first  = _a[0] * _b[1];
    const @T@ second = _b[0] * _a[1];

    return first - second;
}

// d_internal_plane_@S@_finite
//   whether each of the _count numbers at _x is finite.
D_MATH_FN_COLD bool
d_internal_plane_@S@_finite(
    const @T@* _x,
    size_t     _count
)
{
    size_t i = 0u;

    for (i = 0u; i < _count; ++i)
    {
        if (!( (_x[i] <= @MAX@) &&
               (_x[i] >= -@MAX@) ))
        {
            return false;
        }
    }

    return true;
}

@LONG{@
// d_internal_plane_@S@_cross_by_sum
//   d_plane_cross_exact_@S@ by an exact sum; the plain one where a part is infinite
// or no number.
D_MATH_FN_COLD @T@
d_internal_plane_@S@_cross_by_sum(
    const @T@* _a,
    const @T@* _b
)
{
    struct dj_internal_math_product_ldbl       u[2] =
        { { { 0.0L, 0.0L, 0.0L } }, { { 0.0L, 0.0L, 0.0L } } };
    const struct dj_internal_math_product_ldbl one = { { 1.0L, 1.0L, 1.0L } };

    if ( (!d_internal_plane_@S@_finite(_a, 2u)) ||
         (!d_internal_plane_@S@_finite(_b, 2u)) )
    {
        return d_plane_@S@_cross_fast(_a, _b);
    }

    u[0].factor[0] = (long double)_a[0];
    u[0].factor[1] = (long double)_b[1];
    u[0].factor[2] = 1.0L;
    u[1].factor[0] = -(long double)_b[0];
    u[1].factor[1] = (long double)_a[1];
    u[1].factor[2] = 1.0L;

    return d_internal_math_@S@_sum_quotient(u, 2, &one, 1);
}

// d_internal_plane_@S@_side_by_sum
//   the sign of (b.x - a.x)(p.y - a.y) - (p.x - a.x)(b.y - a.y), as -1, 0 or 1,
// by an exact sum, each part finite.
D_MATH_FN_COLD int
d_internal_plane_@S@_side_by_sum(
    const @T@* _p,
    const @T@* _a,
    const @T@* _b
)
{
    const long double px = (long double)_p[0];
    const long double py = (long double)_p[1];
    const long double ax = (long double)_a[0];
    const long double ay = (long double)_a[1];
    const long double bx = (long double)_b[0];
    const long double by = (long double)_b[1];
    struct dj_internal_math_sum sum = d_internal_math_sum_of_nothing();

    while (d_internal_math_sum_again(&sum, 0))
    {
        d_internal_math_sum_add_ldbl(&sum, bx, py, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, -bx, ay, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, -ax, py, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, -px, by, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, px, ay, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, ax, by, 1.0L, 1.0L, 0);
    }

    return d_internal_math_sum_sign(&sum);
}
@}LONG@

// d_plane_@S@_cross_exact
//   a.x b.y - b.x a.y, rounded once: the shoelace term, twice the signed area
// the segment ab sweeps about the origin.
D_MATH_FN_KERNEL @T@
d_plane_@S@_cross_exact(
    const @T@* _a,
    const @T@* _b
)
{
    const long double part[4] = { (long double)_a[0], (long double)_a[1],
                                  (long double)_b[0], (long double)_b[1] };

    if (d_internal_math_within_ldbl(part, 4))
    {
        const struct dj_internal_math_near_ldbl v =
            d_internal_math_near_sum_ldbl(
                d_internal_math_near_times_ldbl(part[0], part[3]),
                d_internal_math_near_times_ldbl(-part[2], part[1]));

        if (d_internal_math_@S@_suffices(
                v.value, d_internal_math_near_spare_ldbl(v, 1.0L)))
        {
            return d_internal_math_@S@_round_pair(v.value.high, v.value.low);
        }
    }

    return d_internal_plane_@S@_cross_by_sum(_a, _b);
}

// d_internal_plane_@S@_side
//   the sign of (b.x - a.x)(p.y - a.y) - (p.x - a.x)(b.y - a.y), as -1, 0 or 1,
// exact: on which side of the line ab _p lies. In one number each first, which
// tells nearly every point's.
D_MATH_FN_KERNEL int
d_internal_plane_@S@_side(
    const @T@* _p,
    const @T@* _a,
    const @T@* _b
)
{
    const long double part[6] = { (long double)_p[0], (long double)_p[1],
                                  (long double)_a[0], (long double)_a[1],
                                  (long double)_b[0], (long double)_b[1] };
    const long double first   = (part[4] - part[2]) * (part[1] - part[3]);
    const long double second  = (part[0] - part[2]) * (part[5] - part[3]);

#if (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_ALWAYS)
    {
        // four roundings of each, and what a product loses below the normal
        // numbers
        const long double off =
            ((((first < 0.0L) ? -first : first) +
              ((second < 0.0L) ? -second : second)) * (4.0L * LDBL_EPSILON)) +
            LDBL_MIN;

        if ((first - second) > off)
        {
            return 1;
        }

        if ((first - second) < -off)
        {
            return -1;
        }
    }
#endif

    if (d_internal_math_within_ldbl(part, 6))
    {
        const struct dj_internal_math_near_ldbl bx =
            d_internal_math_near_less_ldbl(part[4], part[2]);
        const struct dj_internal_math_near_ldbl by =
            d_internal_math_near_less_ldbl(part[5], part[3]);
        const struct dj_internal_math_near_ldbl px =
            d_internal_math_near_less_ldbl(part[0], part[2]);
        const struct dj_internal_math_near_ldbl py =
            d_internal_math_near_less_ldbl(part[1], part[3]);
        const int side = d_internal_math_near_sign_ldbl(
            d_internal_math_near_cross_ldbl(bx, by, px, py), 2.0L);

        if ( (side != 0) ||
             (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER) )
        {
            return side;
        }

#if (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_ALWAYS)
        // on it, as a point of a grid may be: two products of differences that
        // are exact, and the same
        if ( (bx.value.low == 0.0L)  &&
             (by.value.low == 0.0L)  &&
             (px.value.low == 0.0L)  &&
             (py.value.low == 0.0L)  &&
             (d_internal_math_near_same_ldbl(
                 d_internal_math_near_times_ldbl(bx.value.high, py.value.high),
                 d_internal_math_near_times_ldbl(px.value.high,
                                                 by.value.high))) )
        {
            return 0;
        }
#endif
    }

    // a part that is infinite or no number is on neither side
    if ( (!d_internal_plane_@S@_finite(_p, 2u))  ||
         (!d_internal_plane_@S@_finite(_a, 2u))  ||
         (!d_internal_plane_@S@_finite(_b, 2u)) )
    {
        return (first > second) ? 1 : ((first < second) ? -1 : 0);
    }

    return d_internal_plane_@S@_side_by_sum(_p, _a, _b);
}

// d_plane_@S@_ray_crosses_exact
//   whether the ray from _p along +x crosses the segment _a _b: the
// segment straddles the ray's line (one end above, the other not - a
// half-open rule, so a vertex on the line counts once), and the crossing
// lies to the right of _p, not on it.
D_CONSTEXPR_CPP14_INLINE bool
d_plane_@S@_ray_crosses_exact(
    const @T@* _p,
    const @T@* _a,
    const @T@* _b
)
{
    const bool a_above = (_a[1] > _p[1]);
    const bool b_above = (_b[1] > _p[1]);

    // both ends on one side: no crossing
    if (a_above == b_above)
    {
        return false;
    }

    // p.x below a.x + (b.x - a.x)(p.y - a.y) / (b.y - a.y), times b.y - a.y
    return (d_internal_plane_@S@_side(_p, _a, _b) == (b_above ? 1 : -1));
}

// d_plane_@S@_ray_crosses_fast
//   d_plane_ray_crosses_exact_@S@ in the family's own arithmetic: a point near the
// segment may be taken for one on its other side.
D_CONSTEXPR_CPP14_INLINE bool
d_plane_@S@_ray_crosses_fast(
    const @T@* _p,
    const @T@* _a,
    const @T@* _b
)
{
    const bool a_above = (_a[1] > _p[1]);
    const bool b_above = (_b[1] > _p[1]);

    // both ends on one side: no crossing
    if (a_above == b_above)
    {
        return false;
    }

    {
        const @T@ dx  = _b[0] - _a[0];
        const @T@ dy  = _p[1] - _a[1];
        const @T@ run = dx * dy;
        const @T@ den = _b[1] - _a[1];
        const @T@ off = run / den;
        const @T@ x   = off + _a[0];

        return (_p[0] < x);
    }
}

// @SECTION@.2    A polygon
//------------------------------------------------------------------------------

@CONTAINS@
// d_plane_@S@_polygon_area_fast
//   d_plane_polygon_area_exact_@S@ in the family's own arithmetic: far from the
// origin it loses digits, and all of them in the end.
D_CONSTEXPR_CPP14_INLINE @T@
d_plane_@S@_polygon_area_fast(
    const @T@* _xy,
    size_t     _n
)
{
    @T@    sum = (@T@)0;
    size_t i   = 0u;

    for (i = 0u; i < _n; ++i)
    {
        const size_t j = (i + 1u) % _n;

        sum += d_plane_@S@_cross_fast(_xy + (2u * i), _xy + (2u * j));
    }

    {
        const @T@ result = sum / (@T@)2;

        return (result < (@T@)0) ? -result : result;
    }
}

// d_plane_@S@_polygon_centroid_fast
//   d_plane_polygon_centroid_exact_@S@ in the family's own arithmetic, as above.
D_CONSTEXPR_CPP14_INLINE bool
d_plane_@S@_polygon_centroid_fast(
    @T@*       _out,
    const @T@* _xy,
    size_t     _n
)
{
    @T@    cx       = (@T@)0;
    @T@    cy       = (@T@)0;
    @T@    area_sum = (@T@)0;
    size_t i        = 0u;

    for (i = 0u; i < _n; ++i)
    {
        const size_t j     = (i + 1u) % _n;
        const @T@*   vi    = _xy + (2u * i);
        const @T@*   vj    = _xy + (2u * j);
        const @T@    cross = d_plane_@S@_cross_fast(vi, vj);
        const @T@    sx    = vi[0] + vj[0];
        const @T@    sy    = vi[1] + vj[1];
        const @T@    tx    = sx * cross;
        const @T@    ty    = sy * cross;

        cx       += tx;
        cy       += ty;
        area_sum += cross;
    }

    // no area: no centre to weigh
    if (area_sum == (@T@)0)
    {
        return false;
    }

    {
        const @T@ den = (@T@)3 * area_sum;

        _out[0] = cx / den;
        _out[1] = cy / den;
    }

    return true;
}

// d_internal_plane_@S@_moments
//   what the polygon's edges come to (section 1.1), its moments only where
// _center.
D_MATH_FN_KERNEL struct dj_internal_plane_moments_ldbl
d_internal_plane_@S@_moments(
    const @T@* _xy,
    size_t     _n,
    bool       _center
)
{
    struct dj_internal_plane_moments_ldbl result =
        { { { 0.0L, 0.0L }, 0.0L }, { { 0.0L, 0.0L }, 0.0L },
          { { 0.0L, 0.0L }, 0.0L }, true };
    const long double first[2] = { (long double)_xy[0], (long double)_xy[1] };
    long double       a[2]     = { 0.0L, 0.0L };
    long double       b[2]     = { 0.0L, 0.0L };
    size_t            i        = 0u;

    result.within = d_internal_math_within_ldbl(first, 2);

    // the edges that meet at the first corner sweep nothing about it
    for (i = 1u; i < _n; ++i)
    {
        b[0]          = (long double)_xy[2u * i];
        b[1]          = (long double)_xy[(2u * i) + 1u];
        result.within = ( (result.within) &&
                          (d_internal_math_within_ldbl(b, 2)) );

        if (!result.within)
        {
            return result;
        }

        if (i > 1u)
        {
            d_internal_plane_edge_ldbl(&result, first, a, b, _center);
        }

        a[0] = b[0];
        a[1] = b[1];
    }

    return result;
}

@LONG{@
// d_internal_plane_@S@_add
//   an exact sum's terms, each times _by 2^_scale: of _what 0 or 1, six times
// the polygon's moment of x or of y about the origin, and of 2 twice its area,
// three times where _three.
D_MATH_FN_COLD void
d_internal_plane_@S@_add(
    struct dj_internal_math_sum* _sum,
    const @T@*                   _xy,
    size_t                       _n,
    int                          _what,
    bool                         _three,
    long double                  _by,
    int                          _scale
)
{
    size_t i = 0u;

    for (i = 0u; i < _n; ++i)
    {
        const @T@*        a  = _xy + (2u * i);
        const @T@*        b  = _xy + (2u * ((i + 1u) % _n));
        const long double ax = (long double)a[0];
        const long double ay = (long double)a[1];
        const long double bx = (long double)b[0];
        const long double by = (long double)b[1];
        const long double s  = (_what < 2) ? (long double)a[_what]
                                           : (_three ? 3.0L : 1.0L);

        d_internal_math_sum_add_ldbl(_sum, s, ax, by, _by, _scale);
        d_internal_math_sum_add_ldbl(_sum, -s, bx, ay, _by, _scale);

        if (_what < 2)
        {
            const long double t = (long double)b[_what];

            d_internal_math_sum_add_ldbl(_sum, t, ax, by, _by, _scale);
            d_internal_math_sum_add_ldbl(_sum, -t, bx, ay, _by, _scale);
        }
    }

    return;
}

// d_internal_plane_@S@_sum
//   the sum of those terms, as they are, its value to 2^-_bits of itself.
D_MATH_FN_COLD struct dj_internal_math_sum
d_internal_plane_@S@_sum(
    const @T@* _xy,
    size_t     _n,
    int        _what,
    bool       _three,
    int        _bits
)
{
    struct dj_internal_math_sum sum = d_internal_math_sum_of_nothing();

    while (d_internal_math_sum_again(&sum, _bits))
    {
        d_internal_plane_@S@_add(&sum, _xy, _n, _what, _three, 1.0L, 0);
    }

    return sum;
}

// d_internal_plane_@S@_by_sum
//   of _what 0 or 1, the center's x or y, and of 2 the polygon's signed area,
// rounded once, by exact sums, each corner finite and, for a center, the area
// not 0.
D_MATH_FN_COLD @T@
d_internal_plane_@S@_by_sum(
    const @T@* _xy,
    size_t     _n,
    int        _what
)
{
    const struct dj_internal_math_sum u =
        d_internal_plane_@S@_sum(_xy, _n, _what, false, 240);
    const struct dj_internal_math_sum n =
        (_what < 2) ? d_internal_plane_@S@_sum(_xy, _n, 2, true, 240)
                    : d_internal_math_sum_of_nothing();
    struct dj_internal_math_sum     left   = d_internal_math_sum_of_nothing();
    struct dj_internal_math_big_dbl middle = { { 0 }, 0, false };
    struct dj_internal_math_big_dbl q      = { { 0 }, 0, false };
    @T@                             end[2] = { (@T@)0, (@T@)0 };
    const int                       sign   =
        (_what < 2) ? d_internal_math_sum_sign(&n) : 1;

    if (d_internal_math_sum_sign(&u) == 0)
    {
        return (@T@)0;
    }

    q = (_what < 2)
            ? d_internal_math_big_div_dbl(d_internal_math_sum_value_dbl(&u),
                                          d_internal_math_sum_value_dbl(&n))
            : d_internal_math_big_scale_dbl(d_internal_math_sum_value_dbl(&u),
                                            -1);

    if (!d_internal_math_@S@_big_ends(end, &middle, q))
    {
        return end[0];
    }

    {
        const struct dj_internal_math_halves_ldbl m =
            d_internal_math_@S@_halves(end);
        int k = 0;

        while (d_internal_math_sum_again(&left, 0))
        {
            d_internal_plane_@S@_add(&left, _xy, _n, _what, false, 1.0L,
                                     (_what < 2) ? 0 : -1);

            for (k = 0; k < 2; ++k)
            {
                if (_what < 2)
                {
                    d_internal_plane_@S@_add(&left, _xy, _n, 2, true,
                                             -m.part[k], m.scale[k]);
                }
                else
                {
                    d_internal_math_sum_add_ldbl(&left, -m.part[k], 1.0L, 1.0L,
                                                 1.0L, m.scale[k]);
                }
            }
        }
    }

    return d_internal_math_@S@_big_chosen(
        end, middle, d_internal_math_sum_sign(&left) * sign, q.negative);
}
@}LONG@

// d_plane_@S@_polygon_area_exact
//   |Σ cross(v_i, v_(i+1))| / 2, the shoelace formula, rounded once.
D_MATH_FN_KERNEL @T@
d_plane_@S@_polygon_area_exact(
    const @T@* _xy,
    size_t     _n
)
{
    @T@ result = (@T@)0;

    // no polygon of two corners has an area
    if (_n < 3u)
    {
        return (@T@)0;
    }

    {
        const struct dj_internal_plane_moments_ldbl m =
            d_internal_plane_@S@_moments(_xy, _n, false);
        const struct dj_internal_math_pair_ldbl half =
            d_internal_math_pair_of_ldbl(0.5L * m.area.value.high,
                                         0.5L * m.area.value.low);

        if ( (m.within) &&
             (d_internal_math_@S@_suffices(
                 half, d_internal_math_near_spare_ldbl(
                           m.area, (long double)_n + 2.0L))) )
        {
            result = d_internal_math_@S@_round_pair(half.high, half.low);
        }
        else if (d_internal_plane_@S@_finite(_xy, 2u * _n))
        {
            result = d_internal_plane_@S@_by_sum(_xy, _n, 2);
        }
        else
        {
            result = d_plane_@S@_polygon_area_fast(_xy, _n);
        }
    }

    return (result < (@T@)0) ? -result : result;
}

// d_plane_@S@_polygon_centroid_exact
//   the polygon's centroid into _out, Σ (v_i + v_(i+1)) cross / (3 Σ
// cross) per coordinate, each rounded once; false, _out untouched, where the
// area is zero, exactly.
D_MATH_FN_KERNEL bool
d_plane_@S@_polygon_centroid_exact(
    @T@*       _out,
    const @T@* _xy,
    size_t     _n
)
{
    @T@ center[2] = { (@T@)0, (@T@)0 };
    int k         = 0;

    if (_n < 3u)
    {
        return false;
    }

    {
        const struct dj_internal_plane_moments_ldbl m =
            d_internal_plane_@S@_moments(_xy, _n, true);
        const long double edges = (long double)_n;

        if ( (!m.within) &&
             (!d_internal_plane_@S@_finite(_xy, 2u * _n)) )
        {
            return d_plane_@S@_polygon_centroid_fast(_out, _xy, _n);
        }

        // no area: no centre to weigh
        if ( ( (!m.within) ||
               (d_internal_math_near_sign_ldbl(m.area, edges + 2.0L) == 0) ) &&
             (d_internal_plane_@S@_flat(_xy, _n)) )
        {
            return false;
        }

        for (k = 0; k < 2; ++k)
        {
            long double spare = 2.0L;
            const struct dj_internal_math_pair_ldbl c =
                d_internal_plane_mean_ldbl((k == 0) ? m.x : m.y, m.area, edges,
                                           (long double)_xy[k], &spare);

            center[k] =
                ( (m.within) &&
                  (d_internal_math_@S@_suffices(c, spare)) )
                    ? d_internal_math_@S@_round_pair(c.high, c.low)
                    : d_internal_plane_@S@_by_sum(_xy, _n, k);
        }
    }

    _out[0] = center[0];
    _out[1] = center[1];

    return true;
}
"""

# the same of either form of the crossing
PLANE_CONTAINS = r"""// d_plane_@S@_polygon_contains@FORM@
@SAID@
D_CONSTEXPR_CPP14_INLINE bool
d_plane_@S@_polygon_contains@FORM@(
    const @T@* _xy,
    size_t     _n,
    const @T@* _p
)
{
    size_t crossings = 0u;
    size_t i         = 0u;
    size_t j         = _n - 1u;

    for (i = 0u; i < _n; j = i++)
    {
        // edge i -> j: one more crossing where the ray meets it
        if (d_plane_@S@_ray_crosses@FORM@(_p, _xy + (2u * i), _xy + (2u * j)))
        {
            ++crossings;
        }
    }

    return ((crossings % 2u) == 1u);
}
"""
PLANE_TEMPLATE = PLANE_TEMPLATE.replace(
    "@CONTAINS@\n",
    PLANE_CONTAINS.replace("@FORM@", "_exact").replace(
        "@SAID@",
        "//   whether _p lies inside the polygon: the +x ray from it crosses "
        "an odd\n// number of edges, each edge taken from vertex i to the one "
        "before it. Of two\n// polygons that share an edge a point near it "
        "lies in one.") + "\n" +
    PLANE_CONTAINS.replace("@FORM@", "_fast").replace(
        "@SAID@",
        "//   the same by d_plane_ray_crosses_fast_@S@.") + "\n")
# whether the area is 0 is a sign alone
PLANE_TEMPLATE = PLANE_TEMPLATE.replace(
    "// d_internal_plane_@S@_by_sum\n",
    r"""// d_internal_plane_@S@_flat
//   whether the polygon's area is 0, exactly, each corner finite.
D_MATH_FN_COLD bool
d_internal_plane_@S@_flat(
    const @T@* _xy,
    size_t     _n
)
{
    const struct dj_internal_math_sum sum =
        d_internal_plane_@S@_sum(_xy, _n, 2, false, 0);

    return (d_internal_math_sum_sign(&sum) == 0);
}

// d_internal_plane_@S@_by_sum
""")

_CP = lambda n: ("const @T@*", n)
PLANE_TEMPLATE += """
// @SECTION@.3    The plain names
//------------------------------------------------------------------------------

""" + by_knob([
    ("@T@", "d_plane_@S@_cross", [_CP("_a"), _CP("_b")]),
    ("bool", "d_plane_@S@_ray_crosses", [_CP("_p"), _CP("_a"), _CP("_b")]),
    ("bool", "d_plane_@S@_polygon_contains",
     [_CP("_xy"), ("size_t", "_n"), _CP("_p")]),
    ("@T@", "d_plane_@S@_polygon_area", [_CP("_xy"), ("size_t", "_n")]),
    ("bool", "d_plane_@S@_polygon_centroid",
     [("@T@*", "_out"), _CP("_xy"), ("size_t", "_n")]),
])

PLANE_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS (long double and double)
    ------------------------------------
    1.  An edge
    2.  An edge, in double
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  A segment, and the +x ray
    2.  A polygon
    3.  The plain names
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  A segment, and the +x ray
    2.  A polygon
    3.  The plain names
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  A segment, and the +x ray
    2.  A polygon
    3.  The plain names
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_GEOMETRY_PLANE_H
#define DJINTERP_C_MATH_GEOMETRY_PLANE_H 1

// std
#include <float.h>             // LDBL_MIN, LDBL_EPSILON
#include <stddef.h>            // size_t
// djinterp
#include "../config/c/cfg_geometry.h"  // D_CFG_MATH_GEOMETRY
#include "./big_functions.h"   // d_internal_math_suffices_*
#include "./exact_sum.h"       // d_internal_math_near_*, _sum_*
#include "./math_common.h"     // D_CONSTEXPR_CPP14_INLINE
"""

PLANE_TAIL = r"""

#endif  // DJINTERP_C_MATH_GEOMETRY_PLANE_H
"""

_PC = lambda n: ("const @T@*", n)
_X14 = "D_CONSTEXPR_CPP14_INLINE"
PLANE_OVERLOADS = []
for _f in ("", "_exact", "_fast"):
    PLANE_OVERLOADS += [
        (_X14, "@T@", "d_plane_cross" + _f + "_dbl", [_PC("_a"), _PC("_b")]),
        (_X14, "bool", "d_plane_ray_crosses" + _f + "_dbl",
         [_PC("_p"), _PC("_a"), _PC("_b")]),
        (_X14, "bool", "d_plane_polygon_contains" + _f + "_dbl",
         [_PC("_xy"), ("size_t", "_n"), _PC("_p")]),
        (_X14, "@T@", "d_plane_polygon_area" + _f + "_dbl",
         [_PC("_xy"), ("size_t", "_n")]),
        (_X14, "bool", "d_plane_polygon_centroid" + _f + "_dbl",
         [("@T@*", "_out"), _PC("_xy"), ("size_t", "_n")]),
    ]


def plane():
    # (a blank line before it, its text): each wrapped to 72 columns
    paragraphs = [
        (False,
         "The plane: the C core of the 2D shape header's algorithms - the +x "
         "ray's crossing test, and a polygon's containment, area and centroid "
         "- for float, double and long double."),
        (False,
         "GENERATED by scripts/gen_c_math_float.py from one text for the "
         "three families: edit the generator, not this file."),
        (True,
         "Points are a caller's (x, y) pairs and a polygon's vertices "
         "interleaved, the faces' vectors' storage converted to Cartesian. "
         "Each kernel is a constant expression from C++14."),
        (True,
         "On which side of a line a point lies is the sign of a sum of "
         "products, and that sign is exact here: in the family's own "
         "arithmetic where its roundings cannot change it, in pairs where "
         "they may, and by an exact sum (precision/exact_sum.h) where the "
         "point is on the line or as good as on it. An area and a centroid "
         "are the exact ones rounded once, wherever the polygon lies. These "
         "are the _exact forms; the _fast ones are the plain formulas, for "
         "whoever needs the time more, and D_CFG_MATH_GEOMETRY picks which a "
         "plain name calls."),
    ]
    lines = []
    for n, (blank, paragraph) in enumerate(paragraphs):
        lead = "" if n == 0 else "  "
        lines += ([""] if blank else []) + textwrap.wrap(
            lead + paragraph, 72, break_long_words=False,
            break_on_hyphens=False)
    text = banner("plane.h", lines, DATE, "2026.12.31")
    text += "\n" + PLANE_HEAD + PLANE_KERNELS.rstrip("\n")
    text += "\n\n" + where_narrow(in_double(
        PLANE_KERNELS[PLANE_KERNELS.index("// 1.1    "):]).replace(
            "// 1.1    An edge", "// 1.2    An edge, in double"))
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        body = (PLANE_TEMPLATE.replace("@SECTION@", str(i + 2))
                .replace("@UPPER@", prose.upper()))
        text += in_columns(instantiate(body, suffix, ctype, prefix, prose,
                                       True))
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", PLANE_OVERLOADS)
    text += PLANE_TAIL
    return text
