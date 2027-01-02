"""gen_c_math.isect - the text of isect.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

import textwrap

from .common import (DATE, FAMILIES, banner, by_knob, instantiate,
                     overload_section)
from .in_double import in_columns, in_double, where_narrow


# -----------------------------------------------------------------------------
# isect.h
# -----------------------------------------------------------------------------

ISECT_KERNELS = r"""

//==============================================================================
// 1.  THE KERNELS (long double and double)
//==============================================================================
// A ray from o along d meets the plane of a triangle a b c at t = ((a - o) .
// n) / (d . n), n = (b - a) x (c - a), and inside it where it passes each edge
// on the same side: where d . ((p - o) x (q - o)) is of one sign, or 0, for the
// edges p q = a b, b c and c a. Each of the three is a sum of products of the
// edge's own two corners, so that two triangles that share an edge are told the
// same of it.

// 1.1    A side and a plane
//------------------------------------------------------------------------------

// dj_internal_isect_plane_ldbl
//   struct: (a - o) . n and d . n, above, each five steps from what is exact.
struct dj_internal_isect_plane_ldbl
{
    struct dj_internal_math_near_ldbl rise;
    struct dj_internal_math_near_ldbl slope;
};

// d_internal_isect_order_ldbl
//   1 where _a lies before _b, -1 where after it, each off by no more than three
// roundings of itself, and 0 where that cannot be told, or where either's square
// leaves the range.
D_CONSTEXPR_CPP14_INLINE int
d_internal_isect_order_ldbl(
    long double _a,
    long double _b
)
{
#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_ALWAYS)
    (void)_a;
    (void)_b;

    return 0;
#else
    const long double by  = _b - _a;
    // (3 epsilon (|a| + |b|))^2, and what is lost below the normal numbers
    const long double off = (((_a * _a) + (_b * _b)) *
                             (18.0L * (LDBL_EPSILON * LDBL_EPSILON))) +
                            (d_internal_math_slack_ldbl() *
                             d_internal_math_slack_ldbl());

    return (!((by * by) > off)) ? 0 : ((by > 0.0L) ? 1 : -1);
#endif
}

// d_internal_isect_dot_ldbl
//   _a . _b, three parts each, three steps further off than any two of them
// together.
D_MATH_FN_KERNEL struct dj_internal_math_near_ldbl
d_internal_isect_dot_ldbl(
    const struct dj_internal_math_near_ldbl* _a,
    const struct dj_internal_math_near_ldbl* _b
)
{
    return d_internal_math_near_sum_ldbl(
        d_internal_math_near_sum_ldbl(
            d_internal_math_near_product_ldbl(_a[0], _b[0]),
            d_internal_math_near_product_ldbl(_a[1], _b[1])),
        d_internal_math_near_product_ldbl(_a[2], _b[2]));
}

// d_internal_isect_square_ldbl
//   _v . _v.
D_MATH_FN_KERNEL long double
d_internal_isect_square_ldbl(
    const long double* _v
)
{
    return ((_v[0] * _v[0]) + (_v[1] * _v[1])) + (_v[2] * _v[2]);
}

// d_internal_isect_triple_ldbl
//   _d . (_p x _q) in one number: off by no more than 8 epsilons of sqrt(2) |_d|
// |_p| |_q|, and what is lost below the normal numbers, each part of _p and of
// _q being a difference rounded once; for its terms' magnitudes add up to no
// more than that.
D_MATH_FN_KERNEL long double
d_internal_isect_triple_ldbl(
    const long double* _d,
    const long double* _p,
    const long double* _q
)
{
    const long double x = (_p[1] * _q[2]) - (_p[2] * _q[1]);
    const long double y = (_p[2] * _q[0]) - (_p[0] * _q[2]);
    const long double z = (_p[0] * _q[1]) - (_p[1] * _q[0]);

    return ((_d[0] * x) + (_d[1] * y)) + (_d[2] * z);
}

// d_internal_isect_side_of_ldbl
//   the sign of _d . (_p x _q), as -1 or 1, where its roundings cannot change
// it, and otherwise 2. _squares is the product of the three vectors' squares:
// past the range where a part is out of reach, and then nothing is told.
D_MATH_FN_KERNEL int
d_internal_isect_side_of_ldbl(
    const long double* _d,
    const long double* _p,
    const long double* _q,
    long double        _squares
)
{
    const long double sum = d_internal_isect_triple_ldbl(_d, _p, _q);
    // (8 sqrt(2) epsilon)^2 and some more
    const long double off = (_squares * (132.0L * (LDBL_EPSILON *
                                                   LDBL_EPSILON))) +
                            (d_internal_math_slack_ldbl() *
                             d_internal_math_slack_ldbl());

    if (!((sum * sum) > off))
    {
        return 2;
    }

    return (sum > 0.0L) ? 1 : -1;
}

// d_internal_isect_grid_side_ldbl
//   the sign of _d . ((_a - _o) x (_b - _o)), as -1, 0 or 1, where one number is
// exact for it, as of points of a grid, and otherwise 2.
D_MATH_FN_KERNEL int
d_internal_isect_grid_side_ldbl(
    const long double* _o,
    const long double* _d,
    const long double* _a,
    const long double* _b
)
{
    long double p[3] = { 0.0L, 0.0L, 0.0L };
    long double q[3] = { 0.0L, 0.0L, 0.0L };
    long double sum  = 0.0L;
    int         i    = 0;

    for (i = 0; i < 3; ++i)
    {
        const struct dj_internal_math_pair_ldbl to_a =
            d_internal_math_two_sum_ldbl(_a[i], -_o[i]);
        const struct dj_internal_math_pair_ldbl to_b =
            d_internal_math_two_sum_ldbl(_b[i], -_o[i]);

        if ( (to_a.low != 0.0L) ||
             (to_b.low != 0.0L) )
        {
            return 2;
        }

        p[i] = to_a.high;
        q[i] = to_b.high;
    }

    if ( (!d_internal_math_coarse_ldbl(_d, 3))  ||
         (!d_internal_math_coarse_ldbl(p, 3))   ||
         (!d_internal_math_coarse_ldbl(q, 3)) )
    {
        return 2;
    }

    sum = d_internal_isect_triple_ldbl(_d, p, q);

    // its terms may have lost what lies below the normal numbers
    if (!(((d_internal_isect_square_ldbl(_d) *
            d_internal_isect_square_ldbl(p)) *
           d_internal_isect_square_ldbl(q)) >
          (d_internal_math_slack_ldbl() * d_internal_math_slack_ldbl())))
    {
        return 2;
    }

    return (sum > 0.0L) ? 1 : ((sum < 0.0L) ? -1 : 0);
}

// d_internal_isect_about_ldbl
//   where the ray along _d meets the plane of the corners _a, _b and _c, in one
// number, _p being _a less its origin, rounded once; and in *_off how far off it
// may be: 2^-31 of itself, or anything, an infinity, where the ray is as good as
// along the plane or a part is out of reach.
D_MATH_FN_KERNEL long double
d_internal_isect_about_ldbl(
    const long double* _d,
    const long double* _a,
    const long double* _b,
    const long double* _c,
    const long double* _p,
    long double*       _off
)
{
    const long double ab[3]   = { _b[0] - _a[0], _b[1] - _a[1],
                                  _b[2] - _a[2] };
    const long double ac[3]   = { _c[0] - _a[0], _c[1] - _a[1],
                                  _c[2] - _a[2] };
    const long double rise    = d_internal_isect_triple_ldbl(_p, ab, ac);
    const long double slope   = d_internal_isect_triple_ldbl(_d, ab, ac);
    const long double squares = d_internal_isect_square_ldbl(ab) *
                                d_internal_isect_square_ldbl(ac);
    // each of the two is off by 2^-32 of itself at most where its square is
    // this much of the squares: (8 sqrt(2) epsilon 2^32)^2 and some more
    const long double least   = 132.0L * ((LDBL_EPSILON * 4294967296.0L) *
                                          (LDBL_EPSILON * 4294967296.0L));
    const long double slack   = d_internal_math_slack_ldbl() *
                                d_internal_math_slack_ldbl();
    const long double t       = rise / slope;

    *_off = ( ((rise * rise) >
                   (((d_internal_isect_square_ldbl(_p) * squares) * least) +
                    slack))  &&
              ((slope * slope) >
                   (((d_internal_isect_square_ldbl(_d) * squares) * least) +
                    slack)) )
                ? (((t < 0.0L) ? -t : t) * 4.656612873077392578125e-10L)
                : (long double)HUGE_VAL;

    return t;
}

// d_internal_isect_plane_ldbl
//   what the ray from _o along _d has to do with the plane of _a _b _c, every
// number within reach.
D_MATH_FN_KERNEL struct dj_internal_isect_plane_ldbl
d_internal_isect_plane_ldbl(
    const long double* _o,
    const long double* _d,
    const long double* _a,
    const long double* _b,
    const long double* _c
)
{
    const struct dj_internal_math_near_ldbl zero = { { 0.0L, 0.0L }, 0.0L };
    struct dj_internal_isect_plane_ldbl     result = { { { 0.0L, 0.0L }, 0.0L },
                                                       { { 0.0L, 0.0L },
                                                         0.0L } };
    struct dj_internal_math_near_ldbl       n[3]  = { zero, zero, zero };
    struct dj_internal_math_near_ldbl       d[3]  = { zero, zero, zero };
    struct dj_internal_math_near_ldbl       up[3] = { zero, zero, zero };
    struct dj_internal_math_near_ldbl       ab[3] = { zero, zero, zero };
    struct dj_internal_math_near_ldbl       ac[3] = { zero, zero, zero };
    int                                     i     = 0;

    for (i = 0; i < 3; ++i)
    {
        ab[i] = d_internal_math_near_less_ldbl(_b[i], _a[i]);
        ac[i] = d_internal_math_near_less_ldbl(_c[i], _a[i]);
        up[i] = d_internal_math_near_less_ldbl(_a[i], _o[i]);
        d[i]  = d_internal_math_near_of_ldbl(
            d_internal_math_pair_of_ldbl(_d[i], 0.0L));
    }

    for (i = 0; i < 3; ++i)
    {
        n[i] = d_internal_math_near_cross_ldbl(
            ab[(i + 1) % 3], ab[(i + 2) % 3], ac[(i + 1) % 3], ac[(i + 2) % 3]);
    }

    result.rise  = d_internal_isect_dot_ldbl(up, n);
    result.slope = d_internal_isect_dot_ldbl(d, n);

    return result;
}
"""

ISECT_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================
// Rays are an origin and a direction, 3-vectors. Whether a ray meets a box or a
// triangle is answered exactly, and where it does is the exact parameter
// rounded once: by pairs (section 1), and where those cannot tell by an exact
// sum of products. The _fast forms, one operation per statement in the family's
// own type, have neither. Each is a constant expression from C++14.


// @SECTION@.1    A ray against a box
//------------------------------------------------------------------------------

// d_internal_isect_@S@_finite
//   whether each of the three numbers at _x is finite.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_isect_@S@_finite(
    const @T@* _x
)
{
    return ( (_x[0] <= @MAX@)   &&
             (_x[0] >= -@MAX@)  &&
             (_x[1] <= @MAX@)   &&
             (_x[1] >= -@MAX@)  &&
             (_x[2] <= @MAX@)   &&
             (_x[2] >= -@MAX@) );
}

@LONG{@
// d_internal_isect_@S@_term
//   _a _b _c.
D_CONSTEXPR_CPP14_INLINE struct dj_internal_math_product_ldbl
d_internal_isect_@S@_term(
    @T@ _a,
    @T@ _b,
    @T@ _c
)
{
    struct dj_internal_math_product_ldbl result = { { 0.0L, 0.0L, 0.0L } };

    result.factor[0] = (long double)_a;
    result.factor[1] = (long double)_b;
    result.factor[2] = (long double)_c;

    return result;
}

// d_internal_isect_@S@_at_by_sum
//   (_f - _o) / _d, each finite and _d not 0, rounded once, by exact sums.
D_MATH_FN_COLD @T@
d_internal_isect_@S@_at_by_sum(
    @T@ _f,
    @T@ _o,
    @T@ _d
)
{
    const struct dj_internal_math_product_ldbl zero = { { 0.0L, 0.0L, 0.0L } };
    struct dj_internal_math_product_ldbl       u[2] = { zero, zero };
    struct dj_internal_math_product_ldbl       n    = zero;

    u[0] = d_internal_isect_@S@_term(_f, (@T@)1, (@T@)1);
    u[1] = d_internal_isect_@S@_term(-_o, (@T@)1, (@T@)1);
    n    = d_internal_isect_@S@_term(_d, (@T@)1, (@T@)1);

    return d_internal_math_@S@_sum_quotient(u, 2, &n, 1);
}

// d_internal_isect_@S@_before_by_sum
//   the sign of (_f - _o) _e - (_g - _p) _d, each finite, as -1, 0 or 1, by an
// exact sum.
D_MATH_FN_COLD int
d_internal_isect_@S@_before_by_sum(
    @T@ _f,
    @T@ _o,
    @T@ _d,
    @T@ _g,
    @T@ _p,
    @T@ _e
)
{
    const long double d = (long double)_d;
    const long double e = (long double)_e;
    struct dj_internal_math_sum sum = d_internal_math_sum_of_nothing();

    while (d_internal_math_sum_again(&sum, 0))
    {
        d_internal_math_sum_add_ldbl(&sum, (long double)_f, e, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, -(long double)_o, e, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, -(long double)_g, d, 1.0L, 1.0L, 0);
        d_internal_math_sum_add_ldbl(&sum, (long double)_p, d, 1.0L, 1.0L, 0);
    }

    return d_internal_math_sum_sign(&sum);
}
@}LONG@

// d_internal_isect_@S@_at
//   (_f - _o) / _d rounded once, _o and _d finite and _d not 0: where the ray
// meets a slab's face; an infinity where the face is at one.
D_MATH_FN_KERNEL @T@
d_internal_isect_@S@_at(
    @T@ _f,
    @T@ _o,
    @T@ _d
)
{
    const long double part[3] = { (long double)_f, (long double)_o,
                                  (long double)_d };

    // 0 of its sign, and a face that is nowhere
    if ( (_f == _o)                 ||
         (!( (_f <= @MAX@) &&
             (_f >= -@MAX@) )) )
    {
        return (_f - _o) / _d;
    }

    // enough for a family that is narrower: two roundings off
    if (@P@ < LDBL_MANT_DIG)
    {
        const long double t     = (part[0] - part[1]) / part[2];
        @T@               value = (@T@)0;

        if (d_internal_math_@S@_alike(
                t, ((t < 0.0L) ? -t : t) * (2.0L * LDBL_EPSILON), &value))
        {
            return value;
        }
    }

    if (d_internal_math_within_ldbl(part, 3))
    {
        const struct dj_internal_math_near_ldbl u =
            d_internal_math_near_less_ldbl(part[0], part[1]);
        const struct dj_internal_math_near_ldbl n =
            d_internal_math_near_of_ldbl(
                d_internal_math_pair_of_ldbl(part[2], 0.0L));
        long double spare = 2.0L;
        const struct dj_internal_math_pair_ldbl t =
            d_internal_math_near_quotient_ldbl(
                u, d_internal_math_near_spare_ldbl(u, 0.0L), n,
                d_internal_math_near_spare_ldbl(n, 0.0L), &spare);

        if (d_internal_math_@S@_suffices(t, spare))
        {
            return d_internal_math_@S@_round_pair(t.high, t.low);
        }
    }

    return d_internal_isect_@S@_at_by_sum(_f, _o, _d);
}

// d_internal_isect_@S@_before
//   whether the ray, _o and _d of it along one axis and _p and _e along another,
// meets the face _f of the first before the face _g of the second: (_f - _o) /
// _d below (_g - _p) / _e, exactly, where the two in one number each, _first and
// _second, cannot tell it.
D_MATH_FN_COLD bool
d_internal_isect_@S@_before(
    long double _first,
    long double _second,
    @T@         _f,
    @T@         _o,
    @T@         _d,
    @T@         _g,
    @T@         _p,
    @T@         _e
)
{
    // a face at infinity: before, or after, every other that is not
    if (!( (_f <= @MAX@) &&
           (_f >= -@MAX@) ))
    {
        return (_first < ( ( (_g <= @MAX@) &&
                             (_g >= -@MAX@) ) ? 0.0L : _second ));
    }

    if (!( (_g <= @MAX@) &&
           (_g >= -@MAX@) ))
    {
        return (_second > 0.0L);
    }

#if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER)
    (void)_o;
    (void)_d;
    (void)_p;
    (void)_e;

    return (_first < _second);
#else
    #if (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEEDED)
    {
        const long double part[6] = { (long double)_f, (long double)_o,
                                      (long double)_d, (long double)_g,
                                      (long double)_p, (long double)_e };
        const struct dj_internal_math_near_ldbl u =
            d_internal_math_near_less_ldbl(part[0], part[1]);
        const struct dj_internal_math_near_ldbl v =
            d_internal_math_near_less_ldbl(part[3], part[4]);

        // at an edge, as a ray along a grid may be: both differences exact,
        // and the two products the same
        if ( (d_internal_math_within_ldbl(part, 6))  &&
             (u.value.low == 0.0L)                   &&
             (v.value.low == 0.0L)                   &&
             (d_internal_math_near_same_ldbl(
                 d_internal_math_near_times_ldbl(u.value.high, part[5]),
                 d_internal_math_near_times_ldbl(v.value.high, part[2]))) )
        {
            return false;
        }
    }
    #endif

    {
        const int less =
            d_internal_isect_@S@_before_by_sum(_f, _o, _d, _g, _p, _e);

        // times the two directions' parts
        return (((_d < (@T@)0) == (_e < (@T@)0)) ? (less < 0) : (less > 0));
    }
#endif
}

// d_isect_@S@_ray_aabb_exact
//   whether the ray from _origin along _dir meets the box [_box_min,
// _box_max], its faces and edges among it, at a parameter that is not negative,
// by Kay and Kajiya's slabs; if so, *_t_near and *_t_far are where it enters
// and leaves (an origin inside the box enters behind it), each rounded once. A
// ray with no part along an axis lies between that axis's faces or misses. All
// of it exactly, whatever the box's size and place; a face may be at infinity.
D_MATH_FN_KERNEL bool
d_isect_@S@_ray_aabb_exact(
    const @T@* _origin,
    const @T@* _dir,
    const @T@* _box_min,
    const @T@* _box_max,
    @T@*       _t_near,
    @T@*       _t_far
)
{
    @T@         enter    = (@T@)0;   // the face that is met last going in
    @T@         leave    = (@T@)0;   // and the one first going out
    long double in       = 0.0L;     // about where
    long double out      = 0.0L;
    int         order    = 0;
    int         enter_at = -1;       // the axis of each
    int         leave_at = -1;
    int         i        = 0;

    // a part that is infinite, or no number: nowhere that could be met
    if ( (!d_internal_isect_@S@_finite(_origin)) ||
         (!d_internal_isect_@S@_finite(_dir)) )
    {
        return false;
    }

    for (i = 0; i < 3; ++i)
    {
        const bool turned = (_box_min[i] > _box_max[i]);
        const @T@  lo     = turned ? _box_max[i] : _box_min[i];
        const @T@  hi     = turned ? _box_min[i] : _box_max[i];

        // a face that is no number; or along the slab, and outside it
        if ( (!(lo <= hi)) ||
             ( (_dir[i] == (@T@)0) &&
               ( (_origin[i] < lo) ||
                 (_origin[i] > hi) ) ) )
        {
            return false;
        }

        // along it, and inside
        if (_dir[i] == (@T@)0)
        {
            continue;
        }

        {
            // the near face first
            const @T@         first   = (_dir[i] > (@T@)0) ? lo : hi;
            const @T@         last    = (_dir[i] > (@T@)0) ? hi : lo;
            const long double o       = (long double)_origin[i];
            const long double inv     = 1.0L / (long double)_dir[i];
            const long double near_at = ((long double)first - o) * inv;
            const long double far_at  = ((long double)last - o) * inv;

            order = (enter_at < 0) ? 1
                                   : d_internal_isect_order_ldbl(in, near_at);

            if ( (order == 1) ||
                 ( (order == 0) &&
                   (d_internal_isect_@S@_before(
                       in, near_at, enter, _origin[enter_at], _dir[enter_at],
                       first, _origin[i], _dir[i])) ) )
            {
                enter    = first;
                in       = near_at;
                enter_at = i;
            }

            order = (leave_at < 0) ? 1
                                   : d_internal_isect_order_ldbl(far_at, out);

            if ( (order == 1) ||
                 ( (order == 0) &&
                   (d_internal_isect_@S@_before(
                       far_at, out, last, _origin[i], _dir[i], leave,
                       _origin[leave_at], _dir[leave_at])) ) )
            {
                leave    = last;
                out      = far_at;
                leave_at = i;
            }
        }
    }

    // no direction at all, inside: there from ever to ever
    if (enter_at < 0)
    {
        *_t_near = -d_internal_math_@S@_infinity();
        *_t_far  = d_internal_math_@S@_infinity();

        return true;
    }

    order = d_internal_isect_order_ldbl(out, in);

    // the box is behind the ray, or the slabs' intervals do not overlap
    if ( ((_dir[leave_at] > (@T@)0) ? (leave < _origin[leave_at])
                                    : (leave > _origin[leave_at]))  ||
         (order == 1)                                               ||
         ( (order == 0) &&
           (d_internal_isect_@S@_before(
               out, in, leave, _origin[leave_at], _dir[leave_at], enter,
               _origin[enter_at], _dir[enter_at])) ) )
    {
        return false;
    }

    *_t_near = d_internal_isect_@S@_at(enter, _origin[enter_at],
                                       _dir[enter_at]);
    *_t_far  = d_internal_isect_@S@_at(leave, _origin[leave_at],
                                       _dir[leave_at]);

    return true;
}

// d_isect_@S@_ray_aabb_fast
//   d_isect_ray_aabb_exact_@S@ in the family's own arithmetic, each parameter a few
// steps off: a ray that only grazes the box may be told wrong, and a direction's
// part within 1e-12 of zero is taken for 0.
D_CONSTEXPR_CPP14_INLINE bool
d_isect_@S@_ray_aabb_fast(
    const @T@* _origin,
    const @T@* _dir,
    const @T@* _box_min,
    const @T@* _box_max,
    @T@*       _t_near,
    @T@*       _t_far
)
{
    @T@    t_min = -d_internal_math_@S@_infinity();
    @T@    t_max = d_internal_math_@S@_infinity();
    size_t i     = 0u;

    for (i = 0u; i < 3u; ++i)
    {
        const @T@ o = _origin[i];
        const @T@ d = _dir[i];

        // parallel to the slab: inside it, or no hit
        if ( (d > -(@T@)1e-12) &&
             (d < (@T@)1e-12) )
        {
            if ( (o < _box_min[i]) ||
                 (o > _box_max[i]) )
            {
                return false;
            }

            continue;
        }

        {
            const @T@ inv   = (@T@)1 / d;
            const @T@ to_lo = _box_min[i] - o;
            const @T@ to_hi = _box_max[i] - o;
            @T@       t1    = to_lo * inv;
            @T@       t2    = to_hi * inv;

            // the near face first
            if (t1 > t2)
            {
                const @T@ tmp = t1;

                t1 = t2;
                t2 = tmp;
            }

            if (t1 > t_min)
            {
                t_min = t1;
            }

            if (t2 < t_max)
            {
                t_max = t2;
            }

            // the slabs' intervals no longer overlap: no hit
            if (t_min > t_max)
            {
                return false;
            }
        }
    }

    // the box is behind the ray
    if (t_max < (@T@)0)
    {
        return false;
    }

    *_t_near = t_min;
    *_t_far  = t_max;

    return true;
}

// @SECTION@.2    A ray against a triangle
//------------------------------------------------------------------------------

@LONG{@
// d_internal_isect_@S@_cross_terms
//   _v . (_p x _q), or less that where _less, as the six terms at _out; the
// number after the last.
D_MATH_FN_COLD int
d_internal_isect_@S@_cross_terms(
    struct dj_internal_math_product_ldbl* _out,
    int                                   _at,
    const @T@*                            _v,
    const @T@*                            _p,
    const @T@*                            _q,
    bool                                  _less
)
{
    int i = 0;

    for (i = 0; i < 3; ++i)
    {
        const int j = (i + 1) % 3;
        const int k = (i + 2) % 3;
        const @T@ v = _less ? -_v[i] : _v[i];

        _out[_at + (2 * i)]       = d_internal_isect_@S@_term(v, _p[j], _q[k]);
        _out[(_at + (2 * i)) + 1] = d_internal_isect_@S@_term(-v, _p[k], _q[j]);
    }

    return _at + 6;
}

// d_internal_isect_@S@_side_by_sum
//   the sign of _d . ((_p - _o) x (_q - _o)), as -1, 0 or 1, by an exact sum:
// of _d . (_p x _q - _p x _o - _o x _q).
D_MATH_FN_COLD int
d_internal_isect_@S@_side_by_sum(
    const @T@* _o,
    const @T@* _d,
    const @T@* _p,
    const @T@* _q
)
{
    const struct dj_internal_math_product_ldbl zero = { { 0.0L, 0.0L, 0.0L } };
    struct dj_internal_math_product_ldbl       term[18] = { zero };
    struct dj_internal_math_sum                sum =
        d_internal_math_sum_of_nothing();
    int n = 0;

    n   = d_internal_isect_@S@_cross_terms(term, n, _d, _p, _q, false);
    n   = d_internal_isect_@S@_cross_terms(term, n, _d, _p, _o, true);
    n   = d_internal_isect_@S@_cross_terms(term, n, _d, _o, _q, true);
    sum = d_internal_math_sum_of_terms_ldbl(term, n, 0);

    return d_internal_math_sum_sign(&sum);
}

// d_internal_isect_@S@_plane_terms
//   the terms of d . n at _slope and of (a - o) . n at _rise, n = (b - a) x (c -
// a) = b x c - b x a - a x c: 18 and, as a . n = a . (b x c), 24.
D_MATH_FN_COLD void
d_internal_isect_@S@_plane_terms(
    struct dj_internal_math_product_ldbl* _slope,
    struct dj_internal_math_product_ldbl* _rise,
    const @T@*                            _o,
    const @T@*                            _d,
    const @T@*                            _a,
    const @T@*                            _b,
    const @T@*                            _c
)
{
    int n = 0;

    n = d_internal_isect_@S@_cross_terms(_slope, 0, _d, _b, _c, false);
    n = d_internal_isect_@S@_cross_terms(_slope, n, _d, _b, _a, true);
    n = d_internal_isect_@S@_cross_terms(_slope, n, _d, _a, _c, true);
    n = d_internal_isect_@S@_cross_terms(_rise, 0, _o, _b, _c, true);
    n = d_internal_isect_@S@_cross_terms(_rise, n, _o, _b, _a, false);
    n = d_internal_isect_@S@_cross_terms(_rise, n, _o, _a, _c, false);
    n = d_internal_isect_@S@_cross_terms(_rise, n, _a, _b, _c, false);
    (void)n;

    return;
}

// d_internal_isect_@S@_past_by_sum
//   by exact sums, each part finite: of _what 0 the sign of the parameter less
// _epsilon, as -1, 0 or 1; of 1 the parameter itself, rounded once, is put in
// *_t, and its sign given; of 2 the sign of (a - o) . n.
D_MATH_FN_COLD int
d_internal_isect_@S@_past_by_sum(
    int        _what,
    const @T@* _o,
    const @T@* _d,
    const @T@* _a,
    const @T@* _b,
    const @T@* _c,
    @T@        _epsilon,
    @T@*       _t
)
{
    const struct dj_internal_math_product_ldbl zero = { { 0.0L, 0.0L, 0.0L } };
    struct dj_internal_math_product_ldbl       slope[18] = { zero };
    struct dj_internal_math_product_ldbl       rise[24]  = { zero };
    struct dj_internal_math_sum                sum =
        d_internal_math_sum_of_nothing();
    int                                        sign = 0;

    d_internal_isect_@S@_plane_terms(slope, rise, _o, _d, _a, _b, _c);

    if (_what == 2)
    {
        sum = d_internal_math_sum_of_terms_ldbl(rise, 24, 0);

        return d_internal_math_sum_sign(&sum);
    }

    sum  = d_internal_math_sum_of_terms_ldbl(slope, 18, 0);
    sign = d_internal_math_sum_sign(&sum);

    if (_what == 1)
    {
        *_t = d_internal_math_@S@_sum_quotient(rise, 24, slope, 18);

        return (*_t > (@T@)0) ? 1 : ((*_t < (@T@)0) ? -1 : 0);
    }

    sum = d_internal_math_sum_of_nothing();

    while (d_internal_math_sum_again(&sum, 0))
    {
        d_internal_math_sum_add_terms_ldbl(&sum, rise, 24, 1.0L, 0);
        d_internal_math_sum_add_terms_ldbl(&sum, slope, 18,
                                           -(long double)_epsilon, 0);
    }

    return d_internal_math_sum_sign(&sum) * sign;
}
@}LONG@

// d_internal_isect_@S@_side
//   the sign of _dir . ((_v - _origin) x (_w - _origin)), as -1, 0 or 1, exact:
// on which side of the edge _v _w the ray passes. _ray is the origin and the
// direction, _a and _b the corners, and _p and _q the same less the origin,
// rounded once, and _squares the product of the squares of those two and of the
// direction.
D_MATH_FN_KERNEL int
d_internal_isect_@S@_side(
    const @T@*         _origin,
    const @T@*         _dir,
    const @T@*         _v,
    const @T@*         _w,
    const long double* _ray,
    const long double* _a,
    const long double* _b,
    const long double* _p,
    const long double* _q,
    long double        _squares
)
{
#if (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_ALWAYS)
    int side = d_internal_isect_side_of_ldbl(_ray + 3, _p, _q, _squares);

    if ( (side == 2)                              &&
         (d_internal_math_within_ldbl(_ray, 6))   &&
         (d_internal_math_within_ldbl(_a, 3))     &&
         (d_internal_math_within_ldbl(_b, 3)) )
    {
        side = d_internal_isect_grid_side_ldbl(_ray, _ray + 3, _a, _b);
    }

    if ( (side != 2) ||
         (D_CFG_MATH_LAST_PHASE == D_CFG_MATH_LAST_PHASE_NEVER) )
    {
        return (side == 2) ? 0 : side;
    }
#else
    (void)_ray;
    (void)_a;
    (void)_b;
    (void)_p;
    (void)_q;
    (void)_squares;
#endif

    // a part that is infinite, or no number, is past no edge
    if ( (!d_internal_isect_@S@_finite(_origin))  ||
         (!d_internal_isect_@S@_finite(_dir))     ||
         (!d_internal_isect_@S@_finite(_v))       ||
         (!d_internal_isect_@S@_finite(_w)) )
    {
        return 0;
    }

    return d_internal_isect_@S@_side_by_sum(_origin, _dir, _v, _w);
}

// d_isect_@S@_ray_triangle_exact
//   whether the ray from _origin along _dir meets the triangle (_v0, _v1,
// _v2), its edges and corners among it, at a parameter above _epsilon; if so,
// *_t_out is the parameter, rounded once. All of it exactly, however small the
// triangle and however near its plane the ray: of two triangles that share an
// edge, a ray that passes from the one to the other meets one, or on the edge
// itself both. A ray along the plane, or a triangle of no area, is a miss.
D_MATH_FN_KERNEL bool
d_isect_@S@_ray_triangle_exact(
    const @T@* _origin,
    const @T@* _dir,
    const @T@* _v0,
    const @T@* _v1,
    const @T@* _v2,
    @T@        _epsilon,
    @T@*       _t_out
)
{
    long double       at[3][3]     = { { 0.0L } };   // corners less the origin
    long double       corner[3][3] = { { 0.0L } };
    long double       ray[6]       = { 0.0L };       // the origin, the direction
    long double       square[3]    = { 0.0L, 0.0L, 0.0L };
    long double       along        = 0.0L;
    int               side[3]      = { 0, 0, 0 };
    bool              down         = false;
    int               i            = 0;

    for (i = 0; i < 3; ++i)
    {
        ray[i]       = (long double)_origin[i];
        ray[i + 3]   = (long double)_dir[i];
        corner[0][i] = (long double)_v0[i];
        corner[1][i] = (long double)_v1[i];
        corner[2][i] = (long double)_v2[i];
        at[0][i]     = corner[0][i] - ray[i];
        at[1][i]     = corner[1][i] - ray[i];
        at[2][i]     = corner[2][i] - ray[i];
    }

    along     = d_internal_isect_square_ldbl(ray + 3);
    square[0] = d_internal_isect_square_ldbl(at[0]);
    square[1] = d_internal_isect_square_ldbl(at[1]);
    square[2] = d_internal_isect_square_ldbl(at[2]);
    side[0]   = d_internal_isect_@S@_side(_origin, _dir, _v0, _v1, ray,
                                          corner[0], corner[1], at[0], at[1],
                                          (along * square[0]) * square[1]);
    side[1]   = d_internal_isect_@S@_side(_origin, _dir, _v1, _v2, ray,
                                          corner[1], corner[2], at[1], at[2],
                                          (along * square[1]) * square[2]);

    // past two edges on different sides: outside
    if ((side[0] * side[1]) < 0)
    {
        return false;
    }

    side[2] = d_internal_isect_@S@_side(_origin, _dir, _v2, _v0, ray,
                                        corner[2], corner[0], at[2], at[0],
                                        (along * square[2]) * square[0]);

    // and so for the others; or along the plane, past each at 0
    if ( ((side[0] * side[2]) < 0)  ||
         ((side[1] * side[2]) < 0)  ||
         ( (side[0] == 0)  &&
           (side[1] == 0)  &&
           (side[2] == 0) ) )
    {
        return false;
    }

    // the slope's sign, which the sides have told
    down = ((side[0] + (side[1] + side[2])) < 0);

    {
        const long double epsilon = (long double)_epsilon;
        int               past    = 0;

#if (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_ALWAYS)
        {
            long double       off = 0.0L;
            const long double t   = d_internal_isect_about_ldbl(
                ray + 3, corner[0], corner[1], corner[2], at[0], &off);
            const long double by  = t - epsilon;

            // only ahead of the origin: by more than both may be off
            if (by < -((2.0L * off) + LDBL_MIN))
            {
                return false;
            }

            past = (by > ((2.0L * off) + LDBL_MIN)) ? 1 : 0;

            // enough for a family that is narrower
            if ( (past == 1)               &&
                 (@P@ < LDBL_MANT_DIG)  &&
                 (d_internal_math_@S@_alike(t, off, _t_out)) )
            {
                return true;
            }
        }
#endif

        // in pairs
        if ( (d_internal_math_within_ldbl(ray, 6))        &&
             (d_internal_math_within_ldbl(corner[0], 3))  &&
             (d_internal_math_within_ldbl(corner[1], 3))  &&
             (d_internal_math_within_ldbl(corner[2], 3))  &&
             (d_internal_math_within_ldbl(&epsilon, 1)) )
        {
            const struct dj_internal_isect_plane_ldbl plane =
                d_internal_isect_plane_ldbl(ray, ray + 3, corner[0], corner[1],
                                            corner[2]);

            // the rise less epsilon times the slope
            if (past == 0)
            {
                past = d_internal_math_near_sign_ldbl(
                           d_internal_math_near_sum_ldbl(
                               plane.rise,
                               d_internal_math_near_product_ldbl(
                                   plane.slope, d_internal_math_near_less_ldbl(
                                                    0.0L, epsilon))), 7.0L) *
                       (down ? -1 : 1);
            }

            if (past == 1)
            {
                long double spare = 2.0L;
                const struct dj_internal_math_pair_ldbl t =
                    d_internal_math_near_quotient_ldbl(
                        plane.rise,
                        d_internal_math_near_spare_ldbl(plane.rise, 5.0L),
                        plane.slope,
                        d_internal_math_near_spare_ldbl(plane.slope, 5.0L),
                        &spare);

                if (d_internal_math_@S@_suffices(t, spare))
                {
                    *_t_out = d_internal_math_@S@_round_pair(t.high, t.low);

                    return true;
                }
            }
        }

        // a part that is infinite, or no number: nowhere that could be met
        if ( (!d_internal_isect_@S@_finite(_origin))  ||
             (!d_internal_isect_@S@_finite(_dir))     ||
             (!d_internal_isect_@S@_finite(_v0))      ||
             (!d_internal_isect_@S@_finite(_v1))      ||
             (!d_internal_isect_@S@_finite(_v2))      ||
             (!( (_epsilon <= @MAX@) &&
                 (_epsilon >= -@MAX@) )) )
        {
            return false;
        }

        if ( (past == 0) &&
             (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER) )
        {
            past = d_internal_isect_@S@_past_by_sum(
                0, _origin, _dir, _v0, _v1, _v2, _epsilon, _t_out);
        }

        if (past <= 0)
        {
            return false;
        }
    }

    (void)d_internal_isect_@S@_past_by_sum(1, _origin, _dir, _v0, _v1, _v2,
                                          _epsilon, _t_out);

    return true;
}

// d_isect_@S@_ray_triangle_fast
//   d_isect_ray_triangle_exact_@S@ in the family's own arithmetic, by Moller and
// Trumbore's method: of two triangles that share an edge, a ray at it may miss
// both.
D_CONSTEXPR_CPP14_INLINE bool
d_isect_@S@_ray_triangle_fast(
    const @T@* _origin,
    const @T@* _dir,
    const @T@* _v0,
    const @T@* _v1,
    const @T@* _v2,
    @T@        _epsilon,
    @T@*       _t_out
)
{
    @T@ edge1[3] = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ edge2[3] = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ h[3]     = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ s[3]     = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ q[3]     = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ a        = (@T@)0;

    d_vec_@S@_sub(edge1, _v1, _v0, 3u);
    d_vec_@S@_sub(edge2, _v2, _v0, 3u);
    d_vec_@S@_cross_fast(h, _dir, edge2);
    a = d_vec_@S@_dot_fast(edge1, h, 3u);

    // parallel to the triangle's plane
    if ( (a > -_epsilon) &&
         (a < _epsilon) )
    {
        return false;
    }

    {
        const @T@ f = (@T@)1 / a;
        @T@       u = (@T@)0;
        @T@       v = (@T@)0;
        @T@       t = (@T@)0;

        d_vec_@S@_sub(s, _origin, _v0, 3u);
        u = f * d_vec_@S@_dot_fast(s, h, 3u);

        // outside the edge opposite v2 or v1
        if ( (u < (@T@)0) ||
             (u > (@T@)1) )
        {
            return false;
        }

        d_vec_@S@_cross_fast(q, s, edge1);
        v = f * d_vec_@S@_dot_fast(_dir, q, 3u);

        // outside the remaining edges
        if ( (v < (@T@)0) ||
             ((u + v) > (@T@)1) )
        {
            return false;
        }

        t = f * d_vec_@S@_dot_fast(edge2, q, 3u);

        // only ahead of the origin
        if (t > _epsilon)
        {
            *_t_out = t;

            return true;
        }
    }

    return false;
}
"""

ISECT_TEMPLATE += r"""
// @SECTION@.3    A closed surface's count
//------------------------------------------------------------------------------

// d_isect_@S@_ray_crosses_triangle_fast
//   d_isect_ray_crosses_triangle_exact_@S@ by the plain test above, at a
// parameter above 1e-9: a ray at an edge that two triangles share may count
// twice, or not at all, and of a surface of some 1e-5 across none counts.
D_CONSTEXPR_CPP14_INLINE bool
d_isect_@S@_ray_crosses_triangle_fast(
    const @T@* _p,
    const @T@* _v0,
    const @T@* _v1,
    const @T@* _v2
)
{
    const @T@ dir[3] = { (@T@)1, (@T@)0, (@T@)0 };
    @T@       t      = (@T@)0;

    return d_isect_@S@_ray_triangle_fast(_p, dir, _v0, _v1, _v2, (@T@)1e-9, &t);
}

// d_isect_@S@_ray_crosses_triangle_exact
//   whether the ray from _p along +x crosses the triangle, for a count over a
// closed surface: _p lies inside it where the count is odd. A ray at an edge or
// a corner, and a point on the surface, are counted as if _p lay a hair further
// along z, more than that along y and more again along x, which
// d_plane_ray_crosses_exact_@S@'s half-open rule is, seen along x: so the count
// is right whatever the ray meets, and every point of space lies in just one of
// the solids that fill it.
D_MATH_FN_KERNEL bool
d_isect_@S@_ray_crosses_triangle_exact(
    const @T@* _p,
    const @T@* _v0,
    const @T@* _v1,
    const @T@* _v2
)
{
    // along x a point is its y and z
    const @T@* p = _p + 1;
    const @T@* a = _v0 + 1;
    const @T@* b = _v1 + 1;
    const @T@* c = _v2 + 1;
    // inside the triangle as it is seen from there: past an odd number of edges
    const bool within = ((d_plane_@S@_ray_crosses_exact(p, a, b) !=
                          d_plane_@S@_ray_crosses_exact(p, b, c)) !=
                         d_plane_@S@_ray_crosses_exact(p, c, a));
    int        toward = 0;
    int        ahead  = 0;

    if (!within)
    {
        return false;
    }

    // which way it is wound there, and on which side of its plane _p lies
    toward = d_internal_plane_@S@_side(c, a, b);

    {
        const long double at[3][3] = {
            { (long double)_v0[0], (long double)_v0[1], (long double)_v0[2] },
            { (long double)_v1[0], (long double)_v1[1], (long double)_v1[2] },
            { (long double)_v2[0], (long double)_v2[1], (long double)_v2[2] } };
        const long double ray[6] = { (long double)_p[0], (long double)_p[1],
                                     (long double)_p[2], 1.0L, 0.0L, 0.0L };

        if ( (d_internal_math_within_ldbl(ray, 6))    &&
             (d_internal_math_within_ldbl(at[0], 3))  &&
             (d_internal_math_within_ldbl(at[1], 3))  &&
             (d_internal_math_within_ldbl(at[2], 3)) )
        {
            const struct dj_internal_isect_plane_ldbl plane =
                d_internal_isect_plane_ldbl(ray, ray + 3, at[0], at[1], at[2]);

            ahead = d_internal_math_near_sign_ldbl(plane.rise, 5.0L);
        }
    }

    if ( (ahead == 0)                                                  &&
         (D_CFG_MATH_LAST_PHASE != D_CFG_MATH_LAST_PHASE_NEVER)        &&
         (d_internal_isect_@S@_finite(_p))                             &&
         (d_internal_isect_@S@_finite(_v0))                            &&
         (d_internal_isect_@S@_finite(_v1))                            &&
         (d_internal_isect_@S@_finite(_v2)) )
    {
        const @T@ dir[3] = { (@T@)1, (@T@)0, (@T@)0 };
        @T@       t      = (@T@)0;

        ahead = d_internal_isect_@S@_past_by_sum(2, _p, dir, _v0, _v1, _v2,
                                                 (@T@)0, &t);
    }

    return ((toward * ahead) > 0);
}
"""

_CV = lambda n: ("const @T@*", n)
ISECT_TEMPLATE += """
// @SECTION@.4    The plain names
//------------------------------------------------------------------------------

""" + by_knob([
    ("bool", "d_isect_@S@_ray_aabb",
     [_CV("_origin"), _CV("_dir"), _CV("_box_min"), _CV("_box_max"),
      ("@T@*", "_t_near"), ("@T@*", "_t_far")]),
    ("bool", "d_isect_@S@_ray_triangle",
     [_CV("_origin"), _CV("_dir"), _CV("_v0"), _CV("_v1"), _CV("_v2"),
      ("@T@", "_epsilon"), ("@T@*", "_t_out")]),
    ("bool", "d_isect_@S@_ray_crosses_triangle",
     [_CV("_p"), _CV("_v0"), _CV("_v1"), _CV("_v2")]),
])

ISECT_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS (long double and double)
    ------------------------------------
    1.  A side and a plane
    2.  A side and a plane, in double
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  A ray against a box
    2.  A ray against a triangle
    3.  A closed surface's count
    4.  The plain names
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  A ray against a box
    2.  A ray against a triangle
    3.  A closed surface's count
    4.  The plain names
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  A ray against a box
    2.  A ray against a triangle
    3.  A closed surface's count
    4.  The plain names
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_GEOMETRY_ISECT_H
#define DJINTERP_C_MATH_GEOMETRY_ISECT_H 1

// std
#include <float.h>             // LDBL_MIN, LDBL_EPSILON
#include <math.h>              // HUGE_VAL
#include <stddef.h>            // size_t
// djinterp
#include "../config/c/cfg_geometry.h"  // D_CFG_MATH_GEOMETRY
#include "./big_functions.h"   // d_internal_math_suffices_*
#include "./exact_sum.h"       // d_internal_math_near_*, _sum_*
#include "./exponential.h"     // d_internal_math_infinity_*
#include "./math_common.h"     // D_CONSTEXPR_CPP14_INLINE
#include "./plane.h"           // d_plane_ray_crosses_exact_*
#include "./vector.h"          // d_vector_sub_*, _cross_fast_*, _dot_fast_*
"""

ISECT_TAIL = r"""

#endif  // DJINTERP_C_MATH_GEOMETRY_ISECT_H
"""

_IC = lambda n: ("const @T@*", n)
ISECT_OVERLOADS = []
for _f in ("", "_exact", "_fast"):
    ISECT_OVERLOADS += [
        ("D_CONSTEXPR_CPP14_INLINE", "bool", "d_isect_ray_aabb" + _f + "_dbl",
         [_IC("_origin"), _IC("_dir"), _IC("_box_min"), _IC("_box_max"),
          ("@T@*", "_t_near"), ("@T@*", "_t_far")]),
        ("D_CONSTEXPR_CPP14_INLINE", "bool",
         "d_isect_ray_triangle" + _f + "_dbl",
         [_IC("_origin"), _IC("_dir"), _IC("_v0"), _IC("_v1"), _IC("_v2"),
          ("@T@", "_epsilon"), ("@T@*", "_t_out")]),
        ("D_CONSTEXPR_CPP14_INLINE", "bool",
         "d_isect_ray_crosses_triangle" + _f + "_dbl",
         [_IC("_p"), _IC("_v0"), _IC("_v1"), _IC("_v2")]),
    ]


def isect():
    # (a blank line before it, its text): each wrapped to 72 columns
    paragraphs = [
        (False,
         "Intersections: the C core of the geometry headers' ray tests - a "
         "ray against an axis-aligned box and against a triangle - for float, "
         "double and long double."),
        (False,
         "GENERATED by scripts/gen_c_math_float.py from one text for the "
         "three families: edit the generator, not this file."),
        (True,
         "Points and directions are a caller's 3-arrays, the faces' vectors' "
         "storage. Each test is a constant expression from C++14."),
        (True,
         "Whether a ray meets a box or a triangle is answered exactly: a sign "
         "is told by the family's own arithmetic where its roundings cannot "
         "change it, by pairs where they may, and by an exact sum "
         "(precision/exact_sum.h) where the ray is at an edge or as good as "
         "at it. So no ray passes between two triangles that share an edge. "
         "Where it meets them is the exact parameter rounded once. These are "
         "the _exact forms; the _fast ones are the plain formulas, for "
         "whoever needs the time more, and D_CFG_MATH_GEOMETRY picks which a "
         "plain name calls."),
    ]
    lines = []
    for n, (blank, paragraph) in enumerate(paragraphs):
        lead = "" if n == 0 else "  "
        lines += ([""] if blank else []) + textwrap.wrap(
            lead + paragraph, 72, break_long_words=False,
            break_on_hyphens=False)
    text = banner("isect.h", lines, DATE, "2026.12.31")
    text += "\n" + ISECT_HEAD + ISECT_KERNELS.rstrip("\n")
    text += "\n\n" + where_narrow(in_double(
        ISECT_KERNELS[ISECT_KERNELS.index("// 1.1    "):]).replace(
            "// 1.1    A side and a plane",
            "// 1.2    A side and a plane, in double"))
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        body = (ISECT_TEMPLATE.replace("@SECTION@", str(i + 2))
                .replace("@UPPER@", prose.upper()))
        text += in_columns(instantiate(body, suffix, ctype, prefix, prose,
                                       True))
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", ISECT_OVERLOADS)
    text += ISECT_TAIL
    return text
