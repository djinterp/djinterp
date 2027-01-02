"""gen_c_math.coord - the text of coord.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

import textwrap

from .common import (DATE, FAMILIES, auto_section, banner, instantiate,
                     overload_section)
from .coord_big import (COORD_BIG, COORD_BIG_ARGS)
from .coord_text import COORD_KERNELS
from .in_double import (in_columns, in_double, in_sections, where_narrow)


# -----------------------------------------------------------------------------
# coord.h
# -----------------------------------------------------------------------------

COORD_TEMPLATE = r"""
//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================
// A point is a caller's array: polar (r, theta), cylindrical (rho, phi, z),
// spherical (r, theta, phi) with theta the polar angle from +z. An output may be
// the input.


// @SECTION@.1    Helpers
//------------------------------------------------------------------------------

// d_internal_coord_@S@_widen
//   _out = _v's first _n parts, 3 at most, as long doubles, exactly, and 0 for
// what is left of the three; returned, whether each is finite.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_coord_@S@_widen(
    long double* _out,
    const @T@*   _v,
    int          _n
)
{
    bool finite = true;
    int  i      = 0;

    for (i = 0; i < 3; ++i)
    {
        _out[i] = (i < _n) ? (long double)_v[i] : 0.0L;
        finite  = ( (finite)              &&
                    (_out[i] <= LDBL_MAX) &&
                    (_out[i] >= -LDBL_MAX) );
    }

    return finite;
}

// d_internal_coord_@S@_settled_long
//   the part _i of the function _which of _a and _b, _b NULL where it takes one
// point, worked out in 256 bits (section 1.4) and rounded once to the family: a
// root by the exact sign of what its terms leave where it lies at a midpoint.
D_MATH_FN_COLD @T@
d_internal_coord_@S@_settled_long(
    enum dj_internal_coord_big _which,
    int                        _i,
    const long double*         _a,
    const long double*         _b
)
{
    const struct dj_internal_coord_big_args_ldbl args =
        d_internal_coord_args_of_ldbl(_a, _b);
    const struct dj_internal_math_big_dbl value =
        d_internal_coord_big_value_ldbl(_which, _i, args.a, args.b);
    struct dj_internal_math_big_dbl middle = value;
    @T@ end[2] = { (@T@)0, (@T@)0 };

    if ( (_which < D_INTERNAL_COORD_BIG_NORM)       ||
         (d_internal_math_big_is_zero_dbl(value))  ||
         (!d_internal_math_@S@_big_ends(end, &middle, value)) )
    {
        return d_internal_math_@S@_big_rounded(value);
    }

    return d_internal_math_@S@_big_chosen(
        end, middle,
        d_internal_coord_big_left_ldbl(_which, args.a, args.b, middle), false);
}

// d_internal_coord_@S@_settled
//   _p, the part _i of the function _which of _a and _b, rounded once to the
// family: as it is where that tells which of two values is the nearer
// (d_internal_complex_part_suffices_@TAG@), and otherwise worked out again
// (settled_long, above).
D_MATH_FN_KERNEL @T@
d_internal_coord_@S@_settled(
    struct dj_internal_coord_term_ldbl _p,
    enum dj_internal_coord_big         _which,
    int                                _i,
    const long double*                 _a,
    const long double*                 _b
)
{
    if (d_internal_complex_part_suffices_@TAG@(_p.part, _p.spare))
    {
        return d_internal_complex_part_rounded_@TAG@(_p.part);
    }

    return d_internal_coord_@S@_settled_long(_which, _i, _a, _b);
}

// d_internal_coord_@S@_in_turn
//   whether _v lies below 2 pi.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_coord_@S@_in_turn(
    @T@ _v
)
{
    const struct dj_internal_math_pair_ldbl turn =
        d_internal_complex_quarter_turns_ldbl(4);

    return (((long double)_v - turn.high) < turn.low);
}

// d_internal_coord_@S@_turned
//   _t, or -_t where _back, and _halves half turns, less whole turns: the angle
// in [0, 2 pi), rounded once, and where that is 2 pi or more the value below;
// _t itself where nothing turns it and it is there already, a zero's sign kept;
// a NaN of an infinity.
D_MATH_FN_KERNEL @T@
d_internal_coord_@S@_turned(
    @T@  _t,
    bool _back,
    int  _halves
)
{
    long double t[3]  = { 0.0L, 0.0L, 0.0L };
    @T@         value = (@T@)0;

    if (!d_internal_coord_@S@_widen(t, &_t, 1))
    {
        return _t - _t;
    }

    if ( (!_back)        &&
         (_halves == 0)  &&
         (_t >= (@T@)0)  &&
         (d_internal_coord_@S@_in_turn(_t)) )
    {
        return _t;
    }

    value = d_internal_coord_@S@_settled(
        d_internal_coord_canonical_ldbl(t[0], _back, _halves),
        D_INTERNAL_COORD_BIG_CANONICAL, (_back ? 1 : 0) + (2 * _halves), t,
        NULL);

    return d_internal_coord_@S@_in_turn(value) ? value
                                               : d_math_@S@_next_down(value);
}

// @SECTION@.2    Angles and canonical forms
//------------------------------------------------------------------------------
// Each angle less whole turns, and half ones, is the exact one rounded once: a
// turn is 2 pi, not the family's value nearest it, however many are taken away.
// So one form serves, a constant expression from C++14.

// d_coord_@S@_normalize_angle
//   _angle less whole turns, in [0, 2 pi).
D_CONSTEXPR_CPP14_INLINE @T@
d_coord_@S@_normalize_angle(
    @T@ _angle
)
{
    return d_internal_coord_@S@_turned(_angle, false, 0);
}

// d_coord_@S@_polar_canonicalize
//   _out = _p with r >= 0 (a negative r turned a half turn) and theta in
// [0, 2 pi).
D_CONSTEXPR_CPP14_INLINE void
d_coord_@S@_polar_canonicalize(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@  r     = _p[0];
    const @T@  t     = _p[1];
    // a negative radius: the same point a half turn round
    const bool minus = (r < (@T@)0);

    _out[0] = minus ? -r : r;
    _out[1] = d_internal_coord_@S@_turned(t, false, minus ? 1 : 0);

    return;
}

// d_coord_@S@_cylindrical_canonicalize
//   _out = _p with rho >= 0 and phi in [0, 2 pi).
D_CONSTEXPR_CPP14_INLINE void
d_coord_@S@_cylindrical_canonicalize(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ z = _p[2];

    d_coord_@S@_polar_canonicalize(_out, _p);
    _out[2] = z;

    return;
}

// d_coord_@S@_spherical_canonicalize
//   _out = _p with r >= 0, theta in [0, pi] and phi in [0, 2 pi): a negative
// r turned through the origin, theta to pi - theta and phi a half turn round,
// and a theta past pi folded back with phi a half turn round; the family's
// value nearest pi is a theta of its own.
D_MATH_FN_KERNEL void
d_coord_@S@_spherical_canonicalize(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@   r     = _p[0];
    const @T@   t     = _p[1];
    const @T@   f     = _p[2];
    const bool  minus = (r < (@T@)0);
    const bool  as_is = ( (!minus)       &&
                          (t >= (@T@)0)  &&
                          (t <= (@T@)3.14159265358979323846L) );
    // whether phi goes half way round
    bool        round = minus;
    long double p[3]  = { 0.0L, 0.0L, 0.0L };

    // past the south pole: back, and half way round
    if ( (!as_is) &&
         (d_internal_coord_@S@_widen(p, &t, 1)) )
    {
        const struct dj_internal_math_reduced_ldbl a =
            d_internal_math_reduce_ldbl(p[0]);

        if ( (a.quadrant == 3)                       ||
             ( (a.quadrant == 2) && (a.r > 0.0L) )  ||
             ( (a.quadrant == 0) && (a.r < 0.0L) ) )
        {
            round = (!round);
        }
    }

    _out[0] = minus ? -r : r;
    _out[1] = as_is ? t : d_internal_coord_@S@_turned(t, round,
                                                      minus ? 1 : 0);
    _out[2] = d_internal_coord_@S@_turned(f, false, round ? 1 : 0);

    return;
}

// @SECTION@.3    Conversions, distances, measures
//------------------------------------------------------------------------------
// Each needs a root, a sine or an arc-tangent, and has two bodies: the pure body
// the kernels' (section 1), each value the exact one rounded once, a constant
// expression from C++14; the library one the same formulas in the family's type
// on the C library's, or ours where the type would not do, within a few steps.
// An infinite part or a NaN gives what the formula as written gives; an infinite
// radius or height beside a finite one is infinitely far.
@FORMS@"""

COORD_PURE = r"""
// d_internal_coord_@S@_plane_c
//   *_x = _r cos _t and *_y = _r sin _t.
D_MATH_FN_KERNEL void
d_internal_coord_@S@_plane_c(
    @T@* _x,
    @T@* _y,
    @T@  _r,
    @T@  _t
)
{
    const @T@   v[2] = { _r, _t };
    long double p[3] = { 0.0L, 0.0L, 0.0L };
    struct dj_internal_coord_term_ldbl x = { { { 0.0L, 0.0L }, 0 }, 0.0L };
    struct dj_internal_coord_term_ldbl y = { { { 0.0L, 0.0L }, 0 }, 0.0L };

    if (!d_internal_coord_@S@_widen(p, v, 2))
    {
        *_x = _r * d_math_@S@_cos_c(_t);
        *_y = _r * d_math_@S@_sin_c(_t);

        return;
    }

    d_internal_coord_plane_parts_ldbl(&x, &y, p[0], p[1]);
    *_x = d_internal_coord_@S@_settled(x, D_INTERNAL_COORD_BIG_PLANE, 0, p,
                                       NULL);
    *_y = d_internal_coord_@S@_settled(y, D_INTERNAL_COORD_BIG_PLANE, 1, p,
                                       NULL);

    return;
}

// d_internal_coord_@S@_distance_c
//   the distance _which, D_INTERNAL_COORD_BIG_FLAT or _ROUND, between _a and _b,
// of _n parts each.
D_MATH_FN_KERNEL @T@
d_internal_coord_@S@_distance_c(
    enum dj_internal_coord_big _which,
    const @T@*                 _a,
    const @T@*                 _b,
    int                        _n
)
{
    const bool  flat = (_which == D_INTERNAL_COORD_BIG_FLAT);
    long double a[3] = { 0.0L, 0.0L, 0.0L };
    long double b[3] = { 0.0L, 0.0L, 0.0L };
    const bool  one  = d_internal_coord_@S@_widen(a, _a, _n);
    const bool  two  = d_internal_coord_@S@_widen(b, _b, _n);

    // an infinite difference of radii or of heights, or a NaN
    if ( (!one) ||
         (!two) )
    {
        const long double radii = d_internal_complex_abs_ldbl(a[0]) -
                                  d_internal_complex_abs_ldbl(b[0]);
        const long double last  = a[2] - b[2];
        const long double angle = (a[1] - b[1]) * 0.0L;

        return (@T@)(((radii * radii) + angle) +
                     (flat ? (last * last) : (last * 0.0L)));
    }

    return d_internal_coord_@S@_settled(
        flat ? d_internal_coord_flat_ldbl(a, b)
             : d_internal_coord_round_ldbl(a, b), _which, 0, a, b);
}

// d_coord_@S@_polar_to_cartesian_c
//   _out = (r cos theta, r sin theta).
D_MATH_FN_KERNEL void
d_coord_@S@_polar_to_cartesian_c(
    @T@*       _out,
    const @T@* _p
)
{
    d_internal_coord_@S@_plane_c(&_out[0], &_out[1], _p[0], _p[1]);

    return;
}

// d_coord_@S@_polar_from_cartesian_c
//   _out = (sqrt(x^2 + y^2), atan2(y, x)).
D_MATH_FN_KERNEL void
d_coord_@S@_polar_from_cartesian_c(
    @T@*       _out,
    const @T@* _c
)
{
    const @T@ x = _c[0];
    const @T@ y = _c[1];

    _out[0] = d_math_@S@_hypot_c(x, y);
    _out[1] = d_math_@S@_atan2_c(y, x);

    return;
}

// d_coord_@S@_polar_distance_c
//   the distance between two points of the plane: sqrt((r - s)^2 + 4 r s
// sin^2(d / 2)), d the difference of their angles.
D_MATH_FN_KERNEL @T@
d_coord_@S@_polar_distance_c(
    const @T@* _a,
    const @T@* _b
)
{
    return d_internal_coord_@S@_distance_c(D_INTERNAL_COORD_BIG_FLAT, _a, _b,
                                           2);
}

// d_coord_@S@_cylindrical_to_cartesian_c
//   _out = (rho cos phi, rho sin phi, z).
D_MATH_FN_KERNEL void
d_coord_@S@_cylindrical_to_cartesian_c(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ z = _p[2];

    d_internal_coord_@S@_plane_c(&_out[0], &_out[1], _p[0], _p[1]);
    _out[2] = z;

    return;
}

// d_coord_@S@_cylindrical_from_cartesian_c
//   _out = (sqrt(x^2 + y^2), atan2(y, x), z).
D_MATH_FN_KERNEL void
d_coord_@S@_cylindrical_from_cartesian_c(
    @T@*       _out,
    const @T@* _c
)
{
    const @T@ z = _c[2];

    d_coord_@S@_polar_from_cartesian_c(_out, _c);
    _out[2] = z;

    return;
}

// d_coord_@S@_cylindrical_to_spherical_c
//   _out = (sqrt(rho^2 + z^2), atan2(rho, z), phi).
D_MATH_FN_KERNEL void
d_coord_@S@_cylindrical_to_spherical_c(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r = _p[0];
    const @T@ f = _p[1];
    const @T@ z = _p[2];

    _out[0] = d_math_@S@_hypot_c(r, z);
    _out[1] = d_math_@S@_atan2_c(r, z);
    _out[2] = f;

    return;
}

// d_coord_@S@_spherical_to_cylindrical_c
//   _out = (r sin theta, phi, r cos theta).
D_MATH_FN_KERNEL void
d_coord_@S@_spherical_to_cylindrical_c(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ f = _p[2];

    d_internal_coord_@S@_plane_c(&_out[2], &_out[0], _p[0], _p[1]);
    _out[1] = f;

    return;
}

// d_coord_@S@_cylindrical_distance_c
//   the distance between two points: d_coord_@S@_polar_distance_c's, and the
// heights' difference.
D_MATH_FN_KERNEL @T@
d_coord_@S@_cylindrical_distance_c(
    const @T@* _a,
    const @T@* _b
)
{
    return d_internal_coord_@S@_distance_c(D_INTERNAL_COORD_BIG_FLAT, _a, _b,
                                           3);
}

// d_coord_@S@_cylindrical_norm_c
//   sqrt(rho^2 + z^2), the distance from the origin.
D_MATH_FN_KERNEL @T@
d_coord_@S@_cylindrical_norm_c(
    const @T@* _p
)
{
    return d_math_@S@_hypot_c(_p[0], _p[2]);
}

// d_coord_@S@_spherical_to_cartesian_c
//   _out = (r sin theta cos phi, r sin theta sin phi, r cos theta).
D_MATH_FN_KERNEL void
d_coord_@S@_spherical_to_cartesian_c(
    @T@*       _out,
    const @T@* _p
)
{
    long double p[3] = { 0.0L, 0.0L, 0.0L };
    struct dj_internal_coord_term_ldbl c[3] =
        { { { { 0.0L, 0.0L }, 0 }, 0.0L },
          { { { 0.0L, 0.0L }, 0 }, 0.0L },
          { { { 0.0L, 0.0L }, 0 }, 0.0L } };
    int i = 0;

    if (!d_internal_coord_@S@_widen(p, _p, 3))
    {
        const @T@ r   = _p[0];
        const @T@ t   = _p[1];
        const @T@ f   = _p[2];
        const @T@ rst = r * d_math_@S@_sin_c(t);

        _out[0] = rst * d_math_@S@_cos_c(f);
        _out[1] = rst * d_math_@S@_sin_c(f);
        _out[2] = r * d_math_@S@_cos_c(t);

        return;
    }

    d_internal_coord_space_parts_ldbl(c, p);

    for (i = 0; i < 3; ++i)
    {
        _out[i] = d_internal_coord_@S@_settled(c[i], D_INTERNAL_COORD_BIG_SPACE,
                                               i, p, NULL);
    }

    return;
}

// d_coord_@S@_spherical_from_cartesian_c
//   _out = (r, atan2(sqrt(x^2 + y^2), z), atan2(y, x)), r = sqrt(x^2 + y^2 +
// z^2); the origin for the origin. The polar angle is an arc-tangent, not
// acos(z / r): near a pole acos's slope is unbounded, and a float point a
// thousandth of a radian from the pole lost two percent of its angle.
D_MATH_FN_KERNEL void
d_coord_@S@_spherical_from_cartesian_c(
    @T@*       _out,
    const @T@* _c
)
{
    const @T@   x    = _c[0];
    const @T@   y    = _c[1];
    const @T@   z    = _c[2];
    long double c[3] = { 0.0L, 0.0L, 0.0L };

    if (!d_internal_coord_@S@_widen(c, _c, 3))
    {
        const @T@ rho = d_math_@S@_hypot_c(x, y);

        _out[0] = d_math_@S@_hypot_c(rho, z);
        _out[1] = d_math_@S@_atan2_c(rho, z);
        _out[2] = d_math_@S@_atan2_c(y, x);

        return;
    }

    // the origin has no angles: the origin
    if ( (x == (@T@)0) &&
         (y == (@T@)0) &&
         (z == (@T@)0) )
    {
        _out[0] = (@T@)0;
        _out[1] = (@T@)0;
        _out[2] = (@T@)0;

        return;
    }

    _out[0] = d_internal_coord_@S@_settled(
        d_internal_coord_norm_ldbl(c), D_INTERNAL_COORD_BIG_NORM, 0, c, NULL);
    _out[1] = d_internal_coord_@S@_settled(
        d_internal_coord_polar_angle_ldbl(c),
        D_INTERNAL_COORD_BIG_POLAR, 0, c, NULL);
    _out[2] = d_math_@S@_atan2_c(y, x);

    return;
}

// d_coord_@S@_spherical_distance_c
//   the distance between two points: sqrt((r - s)^2 + 4 r s sin^2(g / 2)), g
// the angle between their directions.
D_MATH_FN_KERNEL @T@
d_coord_@S@_spherical_distance_c(
    const @T@* _a,
    const @T@* _b
)
{
    return d_internal_coord_@S@_distance_c(D_INTERNAL_COORD_BIG_ROUND, _a, _b,
                                           3);
}

// d_coord_@S@_spherical_angular_distance_c
//   the angle between two directions, in [0, pi]: 2 atan2(sqrt h, sqrt(1 - h)),
// h the square of the sine of its half, as good near 0 as near pi.
D_MATH_FN_KERNEL @T@
d_coord_@S@_spherical_angular_distance_c(
    const @T@* _a,
    const @T@* _b
)
{
    long double a[3] = { 0.0L, 0.0L, 0.0L };
    long double b[3] = { 0.0L, 0.0L, 0.0L };
    const bool  one  = d_internal_coord_@S@_widen(a, _a + 1, 2);
    const bool  two  = d_internal_coord_@S@_widen(b, _b + 1, 2);

    if ( (!one) ||
         (!two) )
    {
        return d_internal_math_@S@_nan();
    }

    return d_internal_coord_@S@_settled(d_internal_coord_between_ldbl(a, b),
                                        D_INTERNAL_COORD_BIG_BETWEEN, 0, a, b);
}

// d_coord_@S@_spherical_scale_factors_c
//   _out = (1, r, r sin theta), the Lame coefficients.
D_MATH_FN_KERNEL void
d_coord_@S@_spherical_scale_factors_c(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r = _p[0];

    d_internal_coord_@S@_plane_c(&_out[0], &_out[2], _p[0], _p[1]);
    _out[0] = (@T@)1;
    _out[1] = r;

    return;
}

// d_coord_@S@_spherical_jacobian_c
//   r^2 sin theta, the volume element.
D_MATH_FN_KERNEL @T@
d_coord_@S@_spherical_jacobian_c(
    const @T@* _p
)
{
    long double p[3] = { 0.0L, 0.0L, 0.0L };

    if (!d_internal_coord_@S@_widen(p, _p, 2))
    {
        return (_p[0] * _p[0]) * d_math_@S@_sin_c(_p[1]);
    }

    return d_internal_coord_@S@_settled(
        d_internal_coord_element_ldbl(p[0], p[1]),
        D_INTERNAL_COORD_BIG_JACOBIAN, 0, p, NULL);
}

// d_coord_@S@_spherical_gradient_scale_c
//   _out = (1, 1 / r, 1 / (r sin theta)), 0 where the denominator is.
D_MATH_FN_KERNEL void
d_coord_@S@_spherical_gradient_scale_c(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@   r     = _p[0];
    const @T@   t     = _p[1];
    long double p[3]  = { 0.0L, 0.0L, 0.0L };
    const bool  plain = d_internal_coord_@S@_widen(p, _p, 2);

    _out[0] = (@T@)1;
    _out[1] = (@T@)0;
    _out[2] = (@T@)0;

    if (r == (@T@)0)
    {
        return;
    }

    if (!plain)
    {
        _out[1] = (@T@)1 / r;
        _out[2] = (t == (@T@)0) ? (@T@)0
                                : ((@T@)1 / (r * d_math_@S@_sin_c(t)));

        return;
    }

    _out[1] = d_internal_coord_@S@_settled(
        d_internal_coord_inverse_ldbl(d_internal_coord_exact_ldbl(p[0])),
        D_INTERNAL_COORD_BIG_INVERSE, 1, p, NULL);

    // sin theta is 0 where theta is, alone
    if (t != (@T@)0)
    {
        _out[2] = d_internal_coord_@S@_settled(
            d_internal_coord_across_ldbl(p[0], p[1]),
            D_INTERNAL_COORD_BIG_INVERSE, 2, p, NULL);
    }

    return;
}
"""

COORD_LIB = r"""
// d_internal_coord_@S@_ordinary
//   whether _s, a sum of squares, is a normal number and lost nothing of them
// below those.
D_INLINE bool
d_internal_coord_@S@_ordinary(
    @T@ _s
)
{
    return ( (_s >= (@MIN@ / @EPS@)) &&
             (_s <= @MAX@) );
}

// d_internal_coord_@S@_alike
//   whether two radii have one sign, a zero's being that of a positive one.
D_INLINE bool
d_internal_coord_@S@_alike(
    @T@ _r,
    @T@ _s
)
{
    return ((_r < (@T@)0) == (_s < (@T@)0));
}

// d_internal_coord_@S@_plain_norm
//   sqrt(_x^2 + _y^2): by hypot where the squares leave the normal numbers.
D_INLINE @T@
d_internal_coord_@S@_plain_norm(
    @T@ _x,
    @T@ _y
)
{
    const @T@ xx  = _x * _x;
    const @T@ yy  = _y * _y;
    const @T@ sum = xx + yy;

    return d_internal_coord_@S@_ordinary(sum) ? d_math_@S@_sqrt(sum)
                                              : d_math_@S@_hypot(_x, _y);
}

// d_internal_coord_@S@_half_turn
//   the sine of half of _a + _b, or its cosine where _cosine: of the sum
// rounded, and turned by what that lost, to the first order; a NaN where that
// is too much for the first order, or takes the most of it away, and where the
// half lies below the normal numbers.
D_INLINE @T@
d_internal_coord_@S@_half_turn(
    @T@  _a,
    @T@  _b,
    bool _cosine
)
{
    const struct dj_internal_math_pair_ldbl sum =
        d_internal_math_two_sum_ldbl((long double)_a, (long double)_b);
    const @T@ whole = (@T@)sum.high;
    const @T@ lost  = (@T@)((sum.high - (long double)whole) + sum.low) /
                      (@T@)2;
    const @T@ half  = whole / (@T@)2;
    const @T@ value = _cosine ? d_math_@S@_cos(half)
                              : d_math_@S@_sin(half);

    if ( (d_internal_cplx_@S@_abs(half) < @MIN@) &&
         (whole != (@T@)0) )
    {
        return d_internal_math_@S@_nan();
    }

    // nothing lost, or under a quarter of a step of it
    if ( (lost == (@T@)0) ||
         ( (whole <= (@T@)1) && (whole >= (@T@)-1) ) )
    {
        return value;
    }

    {
        const @T@ turn = _cosine ? (-lost * d_math_@S@_sin(half))
                                 : (lost * d_math_@S@_cos(half));
        const @T@ sure = d_internal_cplx_@S@_abs(value);

        return ( ((lost * lost) <= @EPS@) &&
                 (sure >= ((@T@)8 * d_internal_cplx_@S@_abs(turn))) )
                   ? (value + turn)
                   : d_internal_math_@S@_nan();
    }
}

// d_internal_coord_@S@_plain_arc
//   _r _s sin^2(g / 2), or _r _s cos^2(g / 2) where _other, g the angle between
// the directions _a and _b, (theta, phi) each: the sum of section 1.3's two
// terms, _r and _s in their factors before these meet.
D_INLINE @T@
d_internal_coord_@S@_plain_arc(
    const @T@* _a,
    const @T@* _b,
    @T@        _r,
    @T@        _s,
    bool       _other
)
{
    const @T@  sa       = d_math_@S@_sin(_a[0]);
    const @T@  sb       = d_math_@S@_sin(_b[0]);
    const bool opposite = ( ( (sa < (@T@)0) && (sb > (@T@)0) ) ||
                            ( (sa > (@T@)0) && (sb < (@T@)0) ) );
    const bool less     = (_other == opposite);
    const @T@  along    = d_internal_coord_@S@_half_turn(
        _a[0], less ? -_b[0] : _b[0], _other);
    const @T@  across   = d_internal_coord_@S@_half_turn(_a[1], -_b[1],
                                                         (!less));
    const @T@  first    = (_r * along) * (_s * along);
    const @T@  second   = ((_r * d_internal_cplx_@S@_abs(sa)) * across) *
                          ((_s * d_internal_cplx_@S@_abs(sb)) * across);

    return first + second;
}

// d_coord_@S@_polar_to_cartesian
//   _out = (r cos theta, r sin theta).
D_INLINE void
d_coord_@S@_polar_to_cartesian(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r = _p[0];
    const @T@ c = d_math_@S@_cos(_p[1]);
    const @T@ s = d_math_@S@_sin(_p[1]);

    _out[0] = r * c;
    _out[1] = r * s;

    return;
}

// d_coord_@S@_polar_from_cartesian
//   _out = (sqrt(x^2 + y^2), atan2(y, x)).
D_INLINE void
d_coord_@S@_polar_from_cartesian(
    @T@*       _out,
    const @T@* _c
)
{
    const @T@ x = _c[0];
    const @T@ y = _c[1];

    _out[0] = d_internal_coord_@S@_plain_norm(x, y);
    _out[1] = d_math_@S@_atan2(y, x);

    return;
}

// d_coord_@S@_polar_distance
//   the distance between two points of the plane, as the pure body has it.
D_INLINE @T@
d_coord_@S@_polar_distance(
    const @T@* _a,
    const @T@* _b
)
{
    const @T@  r     = d_internal_cplx_@S@_abs(_a[0]);
    const @T@  s     = d_internal_cplx_@S@_abs(_b[0]);
    const bool one   = d_internal_coord_@S@_alike(_a[0], _b[0]);
    const @T@  w     = d_internal_coord_@S@_half_turn(_a[1], -_b[1], (!one));
    const @T@  radii = r - s;
    const @T@  turn  = (((@T@)2 * r) * w) * (((@T@)2 * s) * w);
    const @T@  sum   = (radii * radii) + turn;

    return d_internal_coord_@S@_ordinary(sum)
               ? d_math_@S@_sqrt(sum)
               : d_coord_@S@_polar_distance_c(_a, _b);
}

// d_coord_@S@_cylindrical_to_cartesian
//   _out = (rho cos phi, rho sin phi, z).
D_INLINE void
d_coord_@S@_cylindrical_to_cartesian(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ z = _p[2];

    d_coord_@S@_polar_to_cartesian(_out, _p);
    _out[2] = z;

    return;
}

// d_coord_@S@_cylindrical_from_cartesian
//   _out = (sqrt(x^2 + y^2), atan2(y, x), z).
D_INLINE void
d_coord_@S@_cylindrical_from_cartesian(
    @T@*       _out,
    const @T@* _c
)
{
    const @T@ z = _c[2];

    d_coord_@S@_polar_from_cartesian(_out, _c);
    _out[2] = z;

    return;
}

// d_coord_@S@_cylindrical_to_spherical
//   _out = (sqrt(rho^2 + z^2), atan2(rho, z), phi).
D_INLINE void
d_coord_@S@_cylindrical_to_spherical(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r = _p[0];
    const @T@ f = _p[1];
    const @T@ z = _p[2];

    _out[0] = d_internal_coord_@S@_plain_norm(r, z);
    _out[1] = d_math_@S@_atan2(r, z);
    _out[2] = f;

    return;
}

// d_coord_@S@_spherical_to_cylindrical
//   _out = (r sin theta, phi, r cos theta).
D_INLINE void
d_coord_@S@_spherical_to_cylindrical(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r = _p[0];
    const @T@ s = d_math_@S@_sin(_p[1]);
    const @T@ c = d_math_@S@_cos(_p[1]);
    const @T@ f = _p[2];

    _out[0] = r * s;
    _out[1] = f;
    _out[2] = r * c;

    return;
}

// d_coord_@S@_cylindrical_distance
//   the distance between two points, as the pure body has it.
D_INLINE @T@
d_coord_@S@_cylindrical_distance(
    const @T@* _a,
    const @T@* _b
)
{
    const @T@  r     = d_internal_cplx_@S@_abs(_a[0]);
    const @T@  s     = d_internal_cplx_@S@_abs(_b[0]);
    const bool one   = d_internal_coord_@S@_alike(_a[0], _b[0]);
    const @T@  w     = d_internal_coord_@S@_half_turn(_a[1], -_b[1], (!one));
    const @T@  radii = r - s;
    const @T@  rise  = _a[2] - _b[2];
    const @T@  turn  = (((@T@)2 * r) * w) * (((@T@)2 * s) * w);
    const @T@  sum   = ((radii * radii) + turn) + (rise * rise);

    return d_internal_coord_@S@_ordinary(sum)
               ? d_math_@S@_sqrt(sum)
               : d_coord_@S@_cylindrical_distance_c(_a, _b);
}

// d_coord_@S@_cylindrical_norm
//   sqrt(rho^2 + z^2), the distance from the origin.
D_INLINE @T@
d_coord_@S@_cylindrical_norm(
    const @T@* _p
)
{
    return d_internal_coord_@S@_plain_norm(_p[0], _p[2]);
}

// d_coord_@S@_spherical_to_cartesian
//   _out = (r sin theta cos phi, r sin theta sin phi, r cos theta).
D_INLINE void
d_coord_@S@_spherical_to_cartesian(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r   = _p[0];
    const @T@ st  = d_math_@S@_sin(_p[1]);
    const @T@ ct  = d_math_@S@_cos(_p[1]);
    const @T@ cp  = d_math_@S@_cos(_p[2]);
    const @T@ sp  = d_math_@S@_sin(_p[2]);
    const @T@ rst = r * st;

    _out[0] = rst * cp;
    _out[1] = rst * sp;
    _out[2] = r * ct;

    return;
}

// d_coord_@S@_spherical_from_cartesian
//   _out = (r, atan2(sqrt(x^2 + y^2), z), atan2(y, x)), as the pure body has it.
D_INLINE void
d_coord_@S@_spherical_from_cartesian(
    @T@*       _out,
    const @T@* _c
)
{
    const @T@ x   = _c[0];
    const @T@ y   = _c[1];
    const @T@ z   = _c[2];
    const @T@ xx  = x * x;
    const @T@ yy  = y * y;
    const @T@ zz  = z * z;
    const @T@ xy  = xx + yy;
    const @T@ sum = xy + zz;
    const @T@ rho = d_internal_coord_@S@_plain_norm(x, y);
    const @T@ r   = d_internal_coord_@S@_ordinary(sum)
                        ? d_math_@S@_sqrt(sum)
                        : d_math_@S@_hypot(rho, z);

    // the origin has no angles: the origin
    if (r == (@T@)0)
    {
        _out[0] = (@T@)0;
        _out[1] = (@T@)0;
        _out[2] = (@T@)0;

        return;
    }

    // rho below the normal numbers has lost what its angle needs: ours
    if ( (rho < @MIN@) &&
         (rho > (@T@)0) )
    {
        d_coord_@S@_spherical_from_cartesian_c(_out, _c);

        return;
    }

    _out[0] = r;
    _out[1] = d_math_@S@_atan2(rho, z);
    _out[2] = d_math_@S@_atan2(y, x);

    return;
}

// d_coord_@S@_spherical_distance
//   the distance between two points, as the pure body has it.
D_INLINE @T@
d_coord_@S@_spherical_distance(
    const @T@* _a,
    const @T@* _b
)
{
    const @T@  r     = d_internal_cplx_@S@_abs(_a[0]);
    const @T@  s     = d_internal_cplx_@S@_abs(_b[0]);
    const bool one   = d_internal_coord_@S@_alike(_a[0], _b[0]);
    const @T@  radii = r - s;
    const @T@  sum   = (radii * radii) + d_internal_coord_@S@_plain_arc(
        _a + 1, _b + 1, (@T@)2 * r, (@T@)2 * s, (!one));

    return d_internal_coord_@S@_ordinary(sum)
               ? d_math_@S@_sqrt(sum)
               : d_coord_@S@_spherical_distance_c(_a, _b);
}

// d_coord_@S@_spherical_angular_distance
//   the angle between two directions, in [0, pi]: twice the arc-sine of the
// root of h (the pure body's), or past a quarter turn pi less that of 1 - h.
D_INLINE @T@
d_coord_@S@_spherical_angular_distance(
    const @T@* _a,
    const @T@* _b
)
{
    const @T@ h = d_internal_coord_@S@_plain_arc(_a + 1, _b + 1, (@T@)1,
                                                 (@T@)1, false);

    if (!d_internal_coord_@S@_ordinary(h))
    {
        return d_coord_@S@_spherical_angular_distance_c(_a, _b);
    }

    if (h <= (@T@)0.5)
    {
        return (@T@)2 * d_math_@S@_asin(d_math_@S@_sqrt(h));
    }

    {
        const @T@ rest = d_internal_coord_@S@_plain_arc(
            _a + 1, _b + 1, (@T@)1, (@T@)1, true);

        // a NaN where the type would not do
        if (!(rest >= (@T@)0))
        {
            return d_coord_@S@_spherical_angular_distance_c(_a, _b);
        }

        return (@T@)3.14159265358979323846L -
               ((@T@)2 * d_math_@S@_asin(d_math_@S@_sqrt(rest)));
    }
}

// d_coord_@S@_spherical_scale_factors
//   _out = (1, r, r sin theta), the Lame coefficients.
D_INLINE void
d_coord_@S@_spherical_scale_factors(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r  = _p[0];
    const @T@ st = d_math_@S@_sin(_p[1]);

    _out[0] = (@T@)1;
    _out[1] = r;
    _out[2] = r * st;

    return;
}

// d_coord_@S@_spherical_jacobian
//   r^2 sin theta, the volume element: of an r whose square leaves the normal
// numbers r (r sin theta).
D_INLINE @T@
d_coord_@S@_spherical_jacobian(
    const @T@* _p
)
{
    const @T@ r  = _p[0];
    const @T@ st = d_math_@S@_sin(_p[1]);
    const @T@ rr = r * r;

    return d_internal_coord_@S@_ordinary(rr) ? (rr * st)
                                             : ((r * st) * r);
}

// d_coord_@S@_spherical_gradient_scale
//   _out = (1, 1 / r, 1 / (r sin theta)), 0 where the denominator is.
D_INLINE void
d_coord_@S@_spherical_gradient_scale(
    @T@*       _out,
    const @T@* _p
)
{
    const @T@ r  = _p[0];
    const @T@ t  = _p[1];
    const @T@ st = d_math_@S@_sin(t);
    const @T@ rs = r * st;

    // r sin theta below the normal numbers: ours
    if ( (d_internal_cplx_@S@_abs(rs) < @MIN@) &&
         (r != (@T@)0)                         &&
         (t != (@T@)0) )
    {
        d_coord_@S@_spherical_gradient_scale_c(_out, _p);

        return;
    }

    _out[0] = (@T@)1;
    _out[1] = (r == (@T@)0) ? (@T@)0 : ((@T@)1 / r);
    // unless either factor is zero
    _out[2] = ( (r == (@T@)0) ||
                (st == (@T@)0) ) ? (@T@)0 : ((@T@)1 / rs);

    return;
}
"""

COORD_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS (long double and double)
    ------------------------------------
    1.  Terms
    2.  Points
    3.  Distances
    4.  The functions in 256 bits
    5.  Terms, in double
    6.  Points, in double
    7.  Distances, in double
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  Helpers
    2.  Angles and canonical forms
    3.  Conversions, distances, measures
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  Helpers
    2.  Angles and canonical forms
    3.  Conversions, distances, measures
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  Helpers
    2.  Angles and canonical forms
    3.  Conversions, distances, measures
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
6.  ONE NAME FOR EVERY LEVEL, AND ANY TYPE (C++)
    --------------------------------------------
*/

#ifndef DJINTERP_C_MATH_GEOMETRY_COORD_H
#define DJINTERP_C_MATH_GEOMETRY_COORD_H 1

// std
#include <float.h>   // LDBL_MAX, LDBL_MANT_DIG, FLT_MIN, ...
#include <stddef.h>  // NULL

// djinterp
#include "./big_functions.h"         // d_internal_math_big_*, the 256 bits
#include "./circular.h"              // d_math_sin_dbl, _cos_dbl and ours,
                                     // double's
#include "./complex_kernels_pure.h"  // d_internal_complex_part_*, _cis_of_*,
                                     // _arg_of_*, _quarter_turns_*
#include "./elementary.h"            // d_math_sqrt_*, _sin_*, _cos_*, _asin_*
                                     // and ours
#include "./float_order.h"           // d_math_next_down_*
#include "./math_common.h"           // D_CONSTEXPR_CPP14_INLINE,
                                     // D_MATH_FN_KERNEL, D_MATH_FN_COLD
#include "./power.h"                 // d_math_hypot_* and ours, the pairs
#include "./tangent.h"               // d_math_atan2_* and ours
"""

COORD_TAIL = r"""

#endif  // DJINTERP_C_MATH_GEOMETRY_COORD_H
"""

_CO = ("@T@*", "_out")
_CP = ("const @T@*", "_p")
_CC = ("const @T@*", "_c")
_CA = ("const @T@*", "_a")
_CB = ("const @T@*", "_b")
COORD_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_coord_normalize_angle_dbl", [("@T@", "_angle")]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_coord_polar_canonicalize_dbl", [_CO, _CP]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_coord_cylindrical_canonicalize_dbl", [_CO, _CP]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_coord_spherical_canonicalize_dbl", [_CO, _CP]),
]
for _f, _m in (("_c", "D_CONSTEXPR_CPP14_INLINE"), ("", "D_INLINE")):
    COORD_OVERLOADS += [
        (_m, "void", "d_coord_polar_to_cartesian" + _f + "_dbl", [_CO, _CP]),
        (_m, "void", "d_coord_polar_from_cartesian" + _f + "_dbl", [_CO, _CC]),
        (_m, "@T@", "d_coord_polar_distance" + _f + "_dbl", [_CA, _CB]),
        (_m, "void", "d_coord_cylindrical_to_cartesian" + _f + "_dbl", [_CO, _CP]),
        (_m, "void", "d_coord_cylindrical_from_cartesian" + _f + "_dbl", [_CO, _CC]),
        (_m, "void", "d_coord_cylindrical_to_spherical" + _f + "_dbl", [_CO, _CP]),
        (_m, "void", "d_coord_spherical_to_cylindrical" + _f + "_dbl", [_CO, _CP]),
        (_m, "@T@", "d_coord_cylindrical_distance" + _f + "_dbl", [_CA, _CB]),
        (_m, "@T@", "d_coord_cylindrical_norm" + _f + "_dbl", [_CP]),
        (_m, "void", "d_coord_spherical_to_cartesian" + _f + "_dbl", [_CO, _CP]),
        (_m, "void", "d_coord_spherical_from_cartesian" + _f + "_dbl", [_CO, _CC]),
        (_m, "@T@", "d_coord_spherical_distance" + _f + "_dbl", [_CA, _CB]),
        (_m, "@T@", "d_coord_spherical_angular_distance" + _f + "_dbl", [_CA, _CB]),
        (_m, "void", "d_coord_spherical_scale_factors" + _f + "_dbl", [_CO, _CP]),
        (_m, "@T@", "d_coord_spherical_jacobian" + _f + "_dbl", [_CP]),
        (_m, "void", "d_coord_spherical_gradient_scale" + _f + "_dbl", [_CO, _CP]),
    ]


_A2 = lambda n: ("const @T@*", n, 2)
_A3 = lambda n: ("const @T@*", n, 3)
_O2 = ("@T@*", "_out", 2)
_O3 = ("@T@*", "_out", 3)
COORD_AUTO = [
    ("void", "d_coord_polar_to_cartesian_dbl", [_O2, _A2("_p")]),
    ("void", "d_coord_polar_from_cartesian_dbl", [_O2, _A2("_c")]),
    ("@T@", "d_coord_polar_distance_dbl", [_A2("_a"), _A2("_b")]),
    ("void", "d_coord_cylindrical_to_cartesian_dbl", [_O3, _A3("_p")]),
    ("void", "d_coord_cylindrical_from_cartesian_dbl", [_O3, _A3("_c")]),
    ("void", "d_coord_cylindrical_to_spherical_dbl", [_O3, _A3("_p")]),
    ("void", "d_coord_spherical_to_cylindrical_dbl", [_O3, _A3("_p")]),
    ("@T@", "d_coord_cylindrical_distance_dbl", [_A3("_a"), _A3("_b")]),
    ("@T@", "d_coord_cylindrical_norm_dbl", [_A3("_p")]),
    ("void", "d_coord_spherical_to_cartesian_dbl", [_O3, _A3("_p")]),
    ("void", "d_coord_spherical_from_cartesian_dbl", [_O3, _A3("_c")]),
    ("@T@", "d_coord_spherical_distance_dbl", [_A3("_a"), _A3("_b")]),
    ("@T@", "d_coord_spherical_angular_distance_dbl", [_A3("_a"), _A3("_b")]),
    ("void", "d_coord_spherical_scale_factors_dbl", [_O3, _A3("_p")]),
    ("@T@", "d_coord_spherical_jacobian_dbl", [_A3("_p")]),
    ("void", "d_coord_spherical_gradient_scale_dbl", [_O3, _A3("_p")]),
]
COORD_EXACT = [
    ("@T@", "d_coord_normalize_angle_dbl", [("@T@", "_angle", None)]),
    ("void", "d_coord_polar_canonicalize_dbl", [_O2, _A2("_p")]),
    ("void", "d_coord_cylindrical_canonicalize_dbl", [_O3, _A3("_p")]),
    ("void", "d_coord_spherical_canonicalize_dbl", [_O3, _A3("_p")]),
]


def coord():
    # (a blank line before it, its text): each wrapped to 72 columns
    paragraphs = [
        (False,
         "Coordinate systems: the C core of the math/coordinate headers - "
         "polar, cylindrical and spherical conversions, distances, measures "
         "and canonical forms - for float, double and long double."),
        (False,
         "GENERATED by scripts/gen_c_math_float.py from one text for the "
         "three families: edit the generator, not this file."),
        (True,
         "A point here is a caller's array; the faces' point type is "
         "linalg::vector, whose storage it is. What needs a root, a sine or "
         "an arc-tangent has two bodies, as the elementary functions do: the "
         "pure body a constant expression from C++14, the library one on the "
         "C library's. The angles' canonical forms need none of these and "
         "have one."),
        (True,
         "Each value of a pure body, and each angle of a canonical form, is "
         "the exact one correctly rounded, the same bits whatever long "
         "double is: computed as a pair, in double for float and double and "
         "in long double for long double (math_common.h, section 4.3), and "
         "where that leaves in doubt which of two values is the nearer in "
         "256 bits (S838). A distance takes no difference of two nearly "
         "equal products, so that two points that lie close together have "
         "every digit of theirs: it is sqrt((r - s)^2 + 4 r s sin^2(g / 2)), "
         "g the angle between their directions, whose sin^2(g / 2) is a sum "
         "of two terms that are not negative. The library bodies are the "
         "same formulas in the family's type, or ours where a square or a "
         "difference of angles leaves what the type holds: within a few "
         "steps at any point."),
    ]
    lines = []
    for n, (blank, paragraph) in enumerate(paragraphs):
        # each paragraph wrapped, the first flush, the rest indented two
        # spaces as the banners' paragraphs are
        lead = "" if n == 0 else "  "
        lines += ([""] if blank else []) + textwrap.wrap(
            lead + paragraph, 72, break_long_words=False,
            break_on_hyphens=False)
    text = banner("coord.h", lines, DATE, "2026.12.31")
    text += "\n" + COORD_HEAD
    text += COORD_KERNELS.rstrip("\n")
    text += COORD_BIG.replace("@ARGS@\n",
                              COORD_BIG_ARGS + "\n" + in_double(COORD_BIG_ARGS))
    text += "\n\n" + where_narrow(in_sections(
        COORD_KERNELS[COORD_KERNELS.index("// 1.1    "):], {1: 5, 2: 6, 3: 7}))
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        body = COORD_TEMPLATE.replace("@FORMS@", COORD_PURE + COORD_LIB)
        body = (body.replace("@SECTION@", str(i + 2))
                .replace("@UPPER@", prose.upper()))
        text += in_columns(instantiate(body, suffix, ctype, prefix, prose,
                                       True))
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)", COORD_OVERLOADS)
    text += auto_section("6.  ONE NAME FOR EVERY LEVEL, AND ANY TYPE (C++)", COORD_AUTO, COORD_EXACT)
    text += COORD_TAIL
    return text
