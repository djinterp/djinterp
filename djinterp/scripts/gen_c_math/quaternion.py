"""gen_c_math.quaternion - the text of quaternion.h (S439).

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

from .common import (FAMILIES, banner, instantiate, overload_section,
                     textwrap)
from .quaternion_text import (QUAT_KERNELS_FUNCTIONS, QUAT_KERNELS_PURE,
                              QUAT_KERNELS_ROOT)


# -----------------------------------------------------------------------------
# quaternion.h
# -----------------------------------------------------------------------------

QUAT_FAMILY = r"""

//==============================================================================
// @SECTION@.  THE @UPPER@ FAMILY (_@S@)
//==============================================================================
// A quaternion is a caller's array [x, y, z, w]: x i + y j + z k + w. Each
// accurate function widens its operands to long double, exactly, takes
// section 1's kernel and rounds each part once; the _fast forms are the
// former formulas in the family's own type, for a renderer's inner loops; the
// library bodies of what takes a sine or a cosine are the same algorithms in the
// family's type on the C library's, and of what takes a square root alone
// the kernel on the library's root, which gives the same bits. _out may be
// an operand everywhere.


// @SECTION@.1    Helpers
//------------------------------------------------------------------------------

// d_internal_quat_@S@_widen
//   _out = _v's _n parts as long doubles, exactly.
D_CONSTEXPR_CPP14_INLINE void
d_internal_quat_@S@_widen(
    long double* _out,
    const @T@*   _v,
    size_t       _n
)
{
    size_t i = 0u;

    // each part, exactly
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = (long double)_v[i];
    }

    return;
}

// d_internal_quat_@S@_rounded
//   _out = each of _p's _n parts rounded once to the family
// (d_internal_complex_part_rounded_@TAG@).
D_MATH_FN_KERNEL void
d_internal_quat_@S@_rounded(
    @T@*                                        _out,
    const struct dj_internal_complex_part_ldbl* _p,
    size_t                                      _n
)
{
    size_t i = 0u;

    // each part, rounded once
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = d_internal_complex_part_rounded_@TAG@(_p[i]);
    }

    return;
}

// d_internal_quat_@S@_all_finite
//   whether each of _v's _n parts is finite.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_quat_@S@_all_finite(
    const @T@* _v,
    size_t     _n
)
{
    size_t i = 0u;

    // a NaN or an infinity among the parts
    for (i = 0u; i < _n; ++i)
    {
        if ( (_v[i] != _v[i]) ||
             (d_internal_cplx_@S@_is_inf(_v[i])) )
        {
            return false;
        }
    }

    return true;
}

// d_internal_quat_@S@_all_zero
//   whether each of _v's _n parts is 0, of either sign.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_quat_@S@_all_zero(
    const @T@* _v,
    size_t     _n
)
{
    size_t i = 0u;

    // a part that is not 0
    for (i = 0u; i < _n; ++i)
    {
        if (_v[i] != (@T@)0)
        {
            return false;
        }
    }

    return true;
}

#if @D2@
// d_internal_quat_@S@_widen_d2
//   _out = _v's _n parts as doubles, exactly.
D_CONSTEXPR_CPP14_INLINE void
d_internal_quat_@S@_widen_d2(
    double*    _out,
    const @T@* _v,
    size_t     _n
)
{
    size_t i = 0u;

    // each part, exactly
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = (double)_v[i];
    }

    return;
}

@NARROW_D2@
#endif  // @D2@

// d_internal_quat_@S@_nans
//   _out = _n NaNs.
D_CONSTEXPR_CPP14_INLINE void
d_internal_quat_@S@_nans(
    @T@*   _out,
    size_t _n
)
{
    size_t i = 0u;

    // every part a NaN
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = d_internal_math_@S@_nan();
    }

    return;
}

// d_internal_quat_@S@_any_nan
//   whether any of _v's _n parts is a NaN.
D_CONSTEXPR_CPP14_INLINE bool
d_internal_quat_@S@_any_nan(
    const @T@* _v,
    size_t     _n
)
{
    size_t i = 0u;

    // a NaN among the parts
    for (i = 0u; i < _n; ++i)
    {
        if (_v[i] != _v[i])
        {
            return true;
        }
    }

    return false;
}

// d_internal_quat_@S@_part_along
//   _u _s, a zero where _u is 0, its sign _u's times _s's
// (d_internal_quaternion_along_ldbl).
D_CONSTEXPR_CPP14_INLINE @T@
d_internal_quat_@S@_part_along(
    @T@ _u,
    @T@ _s
)
{
    const @T@ zero = (@T@)0;
    const @T@ one  = (@T@)1;

    // a zero part: a zero, of the product's sign
    if (_u == zero)
    {
        const @T@ signed_zero = d_internal_cplx_@S@_copysign(zero, _s);

        return (d_internal_cplx_@S@_copysign(one, _u) < zero) ?
                   -signed_zero : signed_zero;
    }

    return _u * _s;
}

// dj_internal_quat_@S@_plain_plane
//   a quaternion's plane in the family (section 1.7), for the library bodies.
struct dj_internal_quat_@S@_plain_plane
{
    @T@ w;
    @T@ r;
    @T@ u[3];
};

// d_internal_quat_@S@_plain_plane_of
//   _q's plane, its vector part not 0 and no part a NaN: r = |v| by vector.h's
// scaled norm, u = v / r; a part of v infinite, r +inf and u the direction of
// v's infinities (d_internal_quaternion_direction_ldbl).
D_INLINE struct dj_internal_quat_@S@_plain_plane
d_internal_quat_@S@_plain_plane_of(
    const @T@* _q
)
{
    struct dj_internal_quat_@S@_plain_plane result = {
        (@T@)0, (@T@)0,
        { (@T@)0, (@T@)0, (@T@)0 } };
    long double v[3] = { 0.0L, 0.0L, 0.0L };
    long double u[3] = { 0.0L, 0.0L, 0.0L };
    size_t      i    = 0u;

    d_internal_quat_@S@_widen(v, _q, 3u);
    result.w = _q[3];

    // an infinite part of v: an infinite r along v's infinities
    if (d_internal_quaternion_has_inf_ldbl(v, 3u))
    {
        d_internal_quaternion_direction_ldbl(u, v, 3u);
        result.r = d_internal_math_@S@_infinity();

        for (i = 0u; i < 3u; ++i)
        {
            result.u[i] = (@T@)u[i];
        }

        return result;
    }

    result.r = d_vec_@S@_norm(_q, 3u);

    // u = v / |v|
    for (i = 0u; i < 3u; ++i)
    {
        result.u[i] = _q[i] / result.r;
    }

    return result;
}


// @SECTION@.2    Algebra
//------------------------------------------------------------------------------
// Each part of the product, the inverse and the quotients is a pair's sum
// rounded once, as accurate as twice the pairs' precision: double's pairs
// where double is evaluated in its own type (section 1.3), a float's
// products exact in them; long double's for long double, and for float and
// double where double is evaluated wider, as on a 32-bit x87 (section 1.2).

// d_quat_@S@_multiply_fast
//   _out = _a _b by the formula, x = w x' + x w' + y z' - z y' and so on, 16
// products and 12 sums in the family's type, in order: for a renderer's inner
// loops, each part's error unbounded where its products cancel.
D_CONSTEXPR_CPP14_INLINE void
d_quat_@S@_multiply_fast(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b
)
{
    const @T@ ax = _a[0], ay = _a[1], az = _a[2], aw = _a[3];
    const @T@ bx = _b[0], by = _b[1], bz = _b[2], bw = _b[3];
    // x: wx' + xw' + yz' - zy'
    const @T@ x1 = aw * bx;
    const @T@ x2 = ax * bw;
    const @T@ x3 = ay * bz;
    const @T@ x4 = az * by;
    const @T@ x12 = x1 + x2;
    const @T@ x123 = x12 + x3;
    // y: wy' - xz' + yw' + zx'
    const @T@ y1 = aw * by;
    const @T@ y2 = ax * bz;
    const @T@ y3 = ay * bw;
    const @T@ y4 = az * bx;
    const @T@ y12 = y1 - y2;
    const @T@ y123 = y12 + y3;
    // z: wz' + xy' - yx' + zw'
    const @T@ z1 = aw * bz;
    const @T@ z2 = ax * by;
    const @T@ z3 = ay * bx;
    const @T@ z4 = az * bw;
    const @T@ z12 = z1 + z2;
    const @T@ z123 = z12 - z3;
    // w: ww' - xx' - yy' - zz'
    const @T@ w1 = aw * bw;
    const @T@ w2 = ax * bx;
    const @T@ w3 = ay * by;
    const @T@ w4 = az * bz;
    const @T@ w12 = w1 - w2;
    const @T@ w123 = w12 - w3;

    _out[0] = x123 - x4;
    _out[1] = y123 + y4;
    _out[2] = z123 + z4;
    _out[3] = w123 - w4;

    return;
}

// d_quat_@S@_multiply
//   _out = _a _b, Hamilton's product: the rotation _b, then _a. Each part
// the sum of its four products as Dot2 sums them, rounded once: in double's
// pairs where double is evaluated in its own type (section 1.3), long
// double's otherwise (section 1.2); where an operand has an infinite or NaN
// part, the formula as written (d_quat_@S@_multiply_fast).
D_MATH_FN_KERNEL void
d_quat_@S@_multiply(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b
)
{
    // an infinity or a NaN: the formula as written
    if ( (!d_internal_quat_@S@_all_finite(_a, 4u)) ||
         (!d_internal_quat_@S@_all_finite(_b, 4u)) )
    {
        d_quat_@S@_multiply_fast(_out, _a, _b);

        return;
    }

#if @D2@
    // factors whose products double's pairs hold
    {
        double                         a[4] = { 0.0, 0.0, 0.0, 0.0 };
        double                         b[4] = { 0.0, 0.0, 0.0, 0.0 };
        struct dj_internal_math_pair_dbl r[4] = { { 0.0, 0.0 }, { 0.0, 0.0 },
                                                { 0.0, 0.0 }, { 0.0, 0.0 } };

        d_internal_quat_@S@_widen_d2(a, _a, 4u);
        d_internal_quat_@S@_widen_d2(b, _b, 4u);

        if ( (d_internal_quat_d2_safe(a, 4u)) &&
             (d_internal_quat_d2_safe(b, 4u)) )
        {
            d_internal_quat_d2_hamilton(r, a, b);
            d_internal_quat_@S@_narrow_d2(_out, r, 4u);

            return;
        }
    }
#endif  // @D2@

    {
        long double a[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
        long double b[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
        struct dj_internal_complex_part_ldbl r[4] =
            { { { 0.0L, 0.0L }, 0 },
              { { 0.0L, 0.0L }, 0 },
              { { 0.0L, 0.0L }, 0 },
              { { 0.0L, 0.0L }, 0 } };

        d_internal_quat_@S@_widen(a, _a, 4u);
        d_internal_quat_@S@_widen(b, _b, 4u);
        d_internal_quaternion_hamilton_ldbl(r, a, b);
        d_internal_quat_@S@_rounded(_out, r, 4u);
    }

    return;
}

// d_quat_@S@_conjugate
//   _out = (-x, -y, -z, w): the inverse of a unit quaternion.
D_CONSTEXPR_CPP14_INLINE void
d_quat_@S@_conjugate(
    @T@*       _out,
    const @T@* _q
)
{
    _out[0] = -_q[0];
    _out[1] = -_q[1];
    _out[2] = -_q[2];
    _out[3] = _q[3];

    return;
}

// d_internal_quat_@S@_quotient
//   _out = _p / _q where _right, q^-1 p otherwise, and q's inverse where _p
// is NULL, both finite and q not 0: each part the kernel's pair rounded
// once, in double's pairs or long double's as d_quat_@S@_multiply takes
// them.
D_MATH_FN_KERNEL void
d_internal_quat_@S@_quotient(
    @T@*       _out,
    const @T@* _p,
    const @T@* _q,
    bool       _right
)
{
#if @D2@
    // factors whose products double's pairs hold
    {
        double                         p[4] = { 0.0, 0.0, 0.0, 0.0 };
        double                         q[4] = { 0.0, 0.0, 0.0, 0.0 };
        struct dj_internal_math_pair_dbl r[4] = { { 0.0, 0.0 }, { 0.0, 0.0 },
                                                { 0.0, 0.0 }, { 0.0, 0.0 } };

        d_internal_quat_@S@_widen_d2(q, _q, 4u);

        if (_p != NULL)
        {
            d_internal_quat_@S@_widen_d2(p, _p, 4u);
        }

        if ( (d_internal_quat_d2_safe(p, 4u)) &&
             (d_internal_quat_d2_safe(q, 4u)) &&
             (d_internal_quat_d2_divide(r, (_p == NULL) ? NULL : p, q,
                                        _right)) )
        {
            d_internal_quat_@S@_narrow_d2(_out, r, 4u);

            return;
        }
    }
#endif  // @D2@

    {
        long double p[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
        long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
        struct dj_internal_complex_part_ldbl r[4] =
            { { { 0.0L, 0.0L }, 0 },
              { { 0.0L, 0.0L }, 0 },
              { { 0.0L, 0.0L }, 0 },
              { { 0.0L, 0.0L }, 0 } };

        d_internal_quat_@S@_widen(q, _q, 4u);

        // the inverse: no numerator
        if (_p == NULL)
        {
            d_internal_quaternion_inverse_ldbl(r, q);
        }
        else
        {
            d_internal_quat_@S@_widen(p, _p, 4u);
            d_internal_quaternion_divide_ldbl(r, p, q, _right);
        }

        d_internal_quat_@S@_rounded(_out, r, 4u);
    }

    return;
}

// d_quat_@S@_inverse
//   _out = 1 / _q = q* / |q|^2, each part the kernel's pair rounded once
// (d_internal_quat_@S@_quotient). q = 0: a NaN in each part, the formula's 0
// / 0; a NaN part: NaNs; an infinite part, none a NaN: the zeros of q*'s
// parts' signs, as 1 / inf is 0.
D_MATH_FN_KERNEL void
d_quat_@S@_inverse(
    @T@*       _out,
    const @T@* _q
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    size_t      i    = 0u;

    d_internal_quat_@S@_widen(q, _q, 4u);

    // a NaN, or 0: no inverse
    if ( (d_internal_quaternion_has_nan_ldbl(q, 4u)) ||
         (d_internal_quaternion_is_zero_ldbl(q, 4u)) )
    {
        d_internal_quat_@S@_nans(_out, 4u);

        return;
    }

    // an infinity: the conjugate's zeros
    if (d_internal_quaternion_has_inf_ldbl(q, 4u))
    {
        for (i = 0u; i < 4u; ++i)
        {
            const long double part = (i < 3u) ? -q[i] : q[i];

            _out[i] = (@T@)d_internal_complex_copysign_ldbl(0.0L, part);
        }

        return;
    }

    d_internal_quat_@S@_quotient(_out, NULL, _q, true);

    return;
}

// d_quat_@S@_divide
//   _out = _a / _b = a b^-1, the quotient on the right (S277): a b* / |b|^2,
// the numerator's parts as pairs over |b|^2's, each rounded once
// (d_internal_quat_@S@_quotient). Where an operand has an infinite or NaN
// part, or b is 0, a times b's inverse (d_quat_@S@_inverse), the product as
// written.
D_MATH_FN_KERNEL void
d_quat_@S@_divide(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b
)
{
    // finite, b not 0: the kernel
    if ( (d_internal_quat_@S@_all_finite(_a, 4u)) &&
         (d_internal_quat_@S@_all_finite(_b, 4u)) &&
         (!d_internal_quat_@S@_all_zero(_b, 4u)) )
    {
        d_internal_quat_@S@_quotient(_out, _a, _b, true);

        return;
    }

    {
        const @T@ left[4]  = { _a[0], _a[1], _a[2], _a[3] };
        @T@       right[4] = { (@T@)0, (@T@)0,
                               (@T@)0, (@T@)0 };

        d_quat_@S@_inverse(right, _b);
        d_quat_@S@_multiply_fast(_out, left, right);
    }

    return;
}

// d_quat_@S@_left_divide
//   _out = _a \ _b = a^-1 b, the quotient on the left: a* b / |a|^2, as
// d_quat_@S@_divide computes its own; where an operand has an infinite or
// NaN part, or a is 0, a's inverse times b, the product as written.
D_MATH_FN_KERNEL void
d_quat_@S@_left_divide(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b
)
{
    // finite, a not 0: the kernel
    if ( (d_internal_quat_@S@_all_finite(_a, 4u)) &&
         (d_internal_quat_@S@_all_finite(_b, 4u)) &&
         (!d_internal_quat_@S@_all_zero(_a, 4u)) )
    {
        d_internal_quat_@S@_quotient(_out, _b, _a, false);

        return;
    }

    {
        const @T@ right[4] = { _b[0], _b[1], _b[2], _b[3] };
        @T@       left[4]  = { (@T@)0, (@T@)0,
                               (@T@)0, (@T@)0 };

        d_quat_@S@_inverse(left, _a);
        d_quat_@S@_multiply_fast(_out, left, right);
    }

    return;
}


// @SECTION@.3    Norms
//------------------------------------------------------------------------------

// d_quat_@S@_norm_c, d_quat_@S@_norm
//   function: |q|, the kernel's rounded once
// (d_internal_quaternion_norm_c_ldbl), so that it overflows only where |q| does;
// +inf where a part is
// infinite, NaN where one is a NaN. The pure body a constant expression from
// C++14, the library one on the C library's square root, the same value.
D_MATH_FN_KERNEL @T@
d_quat_@S@_norm_c(
    const @T@* _q
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };

    d_internal_quat_@S@_widen(q, _q, 4u);

    return d_internal_complex_part_rounded_@TAG@(
        d_internal_quaternion_norm_c_ldbl(q, 4u));
}

D_INLINE @T@
d_quat_@S@_norm(
    const @T@* _q
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };

    d_internal_quat_@S@_widen(q, _q, 4u);

    return d_internal_complex_part_rounded_@TAG@(
        d_internal_quaternion_norm_ldbl(q, 4u));
}

// d_quat_@S@_normalize_c, d_quat_@S@_normalize
//   _out = _q / |q|, each part the kernel's pair rounded once
// (d_internal_quaternion_normalize_c_ldbl), q scaled so that nothing overflows. A
// zero q is left as it is, signs of zero included; a NaN part gives NaNs, an
// infinite one the direction of q's infinities. The pure body a constant
// expression from C++14, the library one on the C library's square root, the
// same value.
D_MATH_FN_KERNEL void
d_quat_@S@_normalize_c(
    @T@*       _out,
    const @T@* _q
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(q, _q, 4u);
    d_internal_quaternion_normalize_c_ldbl(r, q);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

D_INLINE void
d_quat_@S@_normalize(
    @T@*       _out,
    const @T@* _q
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(q, _q, 4u);
    d_internal_quaternion_normalize_ldbl(r, q);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

// d_quat_@S@_normalize_fast
//   _out = _q times 1 / sqrt(x^2 + y^2 + z^2 + w^2), the reciprocal square
// root a renderer's normalization takes, in the family's type and unscaled:
// for |q|^2 within the type's range. A zero q is left as it is.
D_INLINE void
d_quat_@S@_normalize_fast(
    @T@*       _out,
    const @T@* _q
)
{
    const @T@ xx  = _q[0] * _q[0];
    const @T@ yy  = _q[1] * _q[1];
    const @T@ zz  = _q[2] * _q[2];
    const @T@ ww  = _q[3] * _q[3];
    const @T@ xy  = xx + yy;
    const @T@ xyz = xy + zz;
    const @T@ sum = xyz + ww;
    size_t    i   = 0u;

    // a zero quaternion: left as it is
    if (sum == (@T@)0)
    {
        for (i = 0u; i < 4u; ++i)
        {
            _out[i] = _q[i];
        }

        return;
    }

    {
        const @T@ s = (@T@)1 / d_math_@S@_sqrt(sum);

        // each part by the reciprocal root
        for (i = 0u; i < 4u; ++i)
        {
            _out[i] = _q[i] * s;
        }
    }

    return;
}


// @SECTION@.4    Rotation
//------------------------------------------------------------------------------
// A rotation is q v q^-1, active and right-handed, as glTF's, Eigen's and
// GLM's (S276): for a unit q, q v q*. The accurate forms take any q not 0,
// as its norm cancels; the _fast forms assume a unit q, as before.

// d_quat_@S@_rotate_fast
//   _out = _v rotated by the unit quaternion _q, v + w t + u x t with u the
// vector part and t = 2 (u x v), in the family's type, without building a
// matrix.
D_CONSTEXPR_CPP14_INLINE void
d_quat_@S@_rotate_fast(
    @T@*       _out,
    const @T@* _q,
    const @T@* _v
)
{
    @T@ t[3]  = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ wt[3] = { (@T@)0, (@T@)0, (@T@)0 };
    @T@ ut[3] = { (@T@)0, (@T@)0, (@T@)0 };

    d_vec_@S@_cross_fast(t, _q, _v);
    d_vec_@S@_scale(t, t, (@T@)2, 3u);
    d_vec_@S@_scale(wt, t, _q[3], 3u);
    d_vec_@S@_cross_fast(ut, _q, t);
    d_vec_@S@_add(_out, _v, wt, 3u);
    d_vec_@S@_add(_out, _out, ut, 3u);

    return;
}

// d_quat_@S@_rotate
//   _out = q v q^-1, the 3-vector _v turned by the rotation _q names, for any
// q not 0: each part the kernel's pair rounded once
// (d_internal_quaternion_rotate_ldbl). v = 0 is left as it is; q = 0, or a NaN or
// infinite part, gives a NaN in each part.
D_MATH_FN_KERNEL void
d_quat_@S@_rotate(
    @T@*       _out,
    const @T@* _q,
    const @T@* _v
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    long double v[3] = { 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[3] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };
    size_t      i    = 0u;

    d_internal_quat_@S@_widen(q, _q, 4u);
    d_internal_quat_@S@_widen(v, _v, 3u);

    // no rotation: a zero q, a NaN or an infinity
    if ( (!d_internal_quaternion_finite_ldbl(q, 4u)) ||
         (!d_internal_quaternion_finite_ldbl(v, 3u)) ||
         (d_internal_quaternion_is_zero_ldbl(q, 4u)) )
    {
        d_internal_quat_@S@_nans(_out, 3u);

        return;
    }

    // the zero vector: as it is
    if (d_internal_quaternion_is_zero_ldbl(v, 3u))
    {
        for (i = 0u; i < 3u; ++i)
        {
            _out[i] = _v[i];
        }

        return;
    }

    d_internal_quaternion_rotate_ldbl(r, q, v);
    d_internal_quat_@S@_rounded(_out, r, 3u);

    return;
}

// d_quat_@S@_to_matrix3_fast
//   _out (3 x 3, by rows) = the rotation matrix of the unit quaternion _q, 1
// - 2 (y^2 + z^2) and so on, in the family's type.
D_CONSTEXPR_CPP14_INLINE void
d_quat_@S@_to_matrix3_fast(
    @T@*       _out,
    const @T@* _q
)
{
    const @T@ x  = _q[0];
    const @T@ y  = _q[1];
    const @T@ z  = _q[2];
    const @T@ w  = _q[3];
    const @T@ xx = x * x;
    const @T@ yy = y * y;
    const @T@ zz = z * z;
    const @T@ xy = x * y;
    const @T@ xz = x * z;
    const @T@ yz = y * z;
    const @T@ wx = w * x;
    const @T@ wy = w * y;
    const @T@ wz = w * z;
    // the sums and differences the entries double
    const @T@ yy_zz = yy + zz;
    const @T@ xx_zz = xx + zz;
    const @T@ xx_yy = xx + yy;
    const @T@ xy_m  = xy - wz;
    const @T@ xy_p  = xy + wz;
    const @T@ xz_p  = xz + wy;
    const @T@ xz_m  = xz - wy;
    const @T@ yz_m  = yz - wx;
    const @T@ yz_p  = yz + wx;
    const @T@ d00   = (@T@)2 * yy_zz;
    const @T@ d11   = (@T@)2 * xx_zz;
    const @T@ d22   = (@T@)2 * xx_yy;

    _out[0] = (@T@)1 - d00;
    _out[1] = (@T@)2 * xy_m;
    _out[2] = (@T@)2 * xz_p;
    _out[3] = (@T@)2 * xy_p;
    _out[4] = (@T@)1 - d11;
    _out[5] = (@T@)2 * yz_m;
    _out[6] = (@T@)2 * xz_m;
    _out[7] = (@T@)2 * yz_p;
    _out[8] = (@T@)1 - d22;

    return;
}

// d_quat_@S@_to_matrix3
//   _out (3 x 3, by rows) = the rotation matrix of _q, any q not 0, each
// entry the kernel's pair rounded once (d_internal_quaternion_to_matrix3_ldbl). q =
// 0, or a NaN or infinite part, gives NaN entries.
D_MATH_FN_KERNEL void
d_quat_@S@_to_matrix3(
    @T@*       _out,
    const @T@* _q
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[9] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(q, _q, 4u);

    // no rotation: a zero q, a NaN or an infinity
    if ( (!d_internal_quaternion_finite_ldbl(q, 4u)) ||
         (d_internal_quaternion_is_zero_ldbl(q, 4u)) )
    {
        d_internal_quat_@S@_nans(_out, 9u);

        return;
    }

    d_internal_quaternion_to_matrix3_ldbl(r, q);
    d_internal_quat_@S@_rounded(_out, r, 9u);

    return;
}

// d_quat_@S@_to_matrix4_fast, d_quat_@S@_to_matrix4
//   _out (4 x 4, by rows) = the homogeneous rotation matrix: the 3 x 3 of
// d_quat_@S@_to_matrix3_fast or d_quat_@S@_to_matrix3 in its upper left, the
// identity's last row and column.
D_CONSTEXPR_CPP14_INLINE void
d_quat_@S@_to_matrix4_fast(
    @T@*       _out,
    const @T@* _q
)
{
    @T@    r[9] = { (@T@)0, (@T@)0, (@T@)0,
                    (@T@)0, (@T@)0, (@T@)0,
                    (@T@)0, (@T@)0, (@T@)0 };
    size_t i    = 0u;

    d_quat_@S@_to_matrix3_fast(r, _q);
    d_mat_@S@_identity(_out, 4u);

    // the 3 x 3 into the upper left
    for (i = 0u; i < 3u; ++i)
    {
        size_t j = 0u;

        for (j = 0u; j < 3u; ++j)
        {
            _out[(i * 4u) + j] = r[(i * 3u) + j];
        }
    }

    return;
}

D_MATH_FN_KERNEL void
d_quat_@S@_to_matrix4(
    @T@*       _out,
    const @T@* _q
)
{
    @T@    r[9] = { (@T@)0, (@T@)0, (@T@)0,
                    (@T@)0, (@T@)0, (@T@)0,
                    (@T@)0, (@T@)0, (@T@)0 };
    size_t i    = 0u;

    d_quat_@S@_to_matrix3(r, _q);
    d_mat_@S@_identity(_out, 4u);

    // the 3 x 3 into the upper left
    for (i = 0u; i < 3u; ++i)
    {
        size_t j = 0u;

        for (j = 0u; j < 3u; ++j)
        {
            _out[(i * 4u) + j] = r[(i * 3u) + j];
        }
    }

    return;
}

// d_quat_@S@_from_matrix3_c, d_quat_@S@_from_matrix3
//   _out = the unit quaternion, w >= 0, of the rotation matrix _m (3 x 3, by
// rows), by Shepperd's method (d_internal_quaternion_from_matrix3_c_ldbl), each part
// rounded once: to_matrix3's inverse, q or -q. A NaN or infinite entry gives
// NaNs. The pure body a constant expression from C++14, the library one on the C
// library's square root, the same value.
D_MATH_FN_KERNEL void
d_quat_@S@_from_matrix3_c(
    @T@*       _out,
    const @T@* _m
)
{
    long double m[9] = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L,
                         0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(m, _m, 9u);
    d_internal_quaternion_from_matrix3_c_ldbl(r, m);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

D_INLINE void
d_quat_@S@_from_matrix3(
    @T@*       _out,
    const @T@* _m
)
{
    long double m[9] = { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L,
                         0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(m, _m, 9u);
    d_internal_quaternion_from_matrix3_ldbl(r, m);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

// d_quat_@S@_from_matrix4_c, d_quat_@S@_from_matrix4
//   _out = the unit quaternion of the 4 x 4 matrix _m's upper-left 3 x 3
// (d_quat_@S@_from_matrix3_c).
D_MATH_FN_KERNEL void
d_quat_@S@_from_matrix4_c(
    @T@*       _out,
    const @T@* _m
)
{
    const @T@ m[9] = { _m[0], _m[1], _m[2],
                       _m[4], _m[5], _m[6],
                       _m[8], _m[9], _m[10] };

    d_quat_@S@_from_matrix3_c(_out, m);

    return;
}

D_INLINE void
d_quat_@S@_from_matrix4(
    @T@*       _out,
    const @T@* _m
)
{
    const @T@ m[9] = { _m[0], _m[1], _m[2],
                       _m[4], _m[5], _m[6],
                       _m[8], _m[9], _m[10] };

    d_quat_@S@_from_matrix3(_out, m);

    return;
}

// d_quat_@S@_from_two_vectors_c, d_quat_@S@_from_two_vectors
//   _out = the unit quaternion of the shortest rotation turning the direction
// of the 3-vector _a into _b's (d_internal_quaternion_from_two_vectors_c_ldbl), each
// part rounded once: exactly opposed, a half turn about an axis
// perpendicular to a; a zero vector, the identity; a NaN or infinite part,
// NaNs. The pure body a constant expression from C++14, the library one on the C
// library's square root, the same value.
D_MATH_FN_KERNEL void
d_quat_@S@_from_two_vectors_c(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b
)
{
    long double a[3] = { 0.0L, 0.0L, 0.0L };
    long double b[3] = { 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(a, _a, 3u);
    d_internal_quat_@S@_widen(b, _b, 3u);
    d_internal_quaternion_from_two_vectors_c_ldbl(r, a, b);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

D_INLINE void
d_quat_@S@_from_two_vectors(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b
)
{
    long double a[3] = { 0.0L, 0.0L, 0.0L };
    long double b[3] = { 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(a, _a, 3u);
    d_internal_quat_@S@_widen(b, _b, 3u);
    d_internal_quaternion_from_two_vectors_ldbl(r, a, b);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}


// @SECTION@.5    Construction and interpolation
//------------------------------------------------------------------------------
// What needs a sine or a cosine has two bodies, as the elementary functions do:
// the pure body a constant expression from C++14, the library one on the C
// library's.
@TRIG_FORMS@
// d_quat_@S@_nlerp_c, d_quat_@S@_nlerp
//   _out = the normalized linear interpolation from _a (t = 0) to _b (t = 1),
// along the shorter arc (d_internal_quaternion_nlerp_c_ldbl), each part rounded once:
// the cheap curve between two rotations, whose speed varies along it. A NaN
// or infinite part, of t too, gives NaNs. The pure body a constant expression
// from C++14, the library one on the C library's square root, the same value.
D_MATH_FN_KERNEL void
d_quat_@S@_nlerp_c(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b,
    @T@        _t
)
{
    long double a[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    long double b[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(a, _a, 4u);
    d_internal_quat_@S@_widen(b, _b, 4u);
    d_internal_quaternion_nlerp_c_ldbl(r, a, b, (long double)_t);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

D_INLINE void
d_quat_@S@_nlerp(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b,
    @T@        _t
)
{
    long double a[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    long double b[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(a, _a, 4u);
    d_internal_quat_@S@_widen(b, _b, 4u);
    d_internal_quaternion_nlerp_ldbl(r, a, b, (long double)_t);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

// d_quat_@S@_slerp_c
//   _out = the spherical linear interpolation from _a (t = 0) to _b (t = 1),
// both unit quaternions, along the shorter arc at a constant speed
// (d_internal_quaternion_slerp_c_ldbl), each part rounded once: the angle from
// atan2 of the chords, accurate near 0, and a at t = 0, b or -b at t = 1,
// exactly. A NaN or infinite part, of t too, gives NaNs.
D_MATH_FN_KERNEL void
d_quat_@S@_slerp_c(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b,
    @T@        _t
)
{
    long double a[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    long double b[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    d_internal_quat_@S@_widen(a, _a, 4u);
    d_internal_quat_@S@_widen(b, _b, 4u);
    d_internal_quaternion_slerp_c_ldbl(r, a, b, (long double)_t);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

// d_quat_@S@_slerp
//   the same algorithm in the family's type on the C library's: theta = 2
// atan2(|a - b|, |a + b|) by vector.h's scaled norms, the sines the library's,
// each part the sum of the two products; NaNs where the arithmetic gives
// them.
D_INLINE void
d_quat_@S@_slerp(
    @T@*       _out,
    const @T@* _a,
    const @T@* _b,
    @T@        _t
)
{
    const @T@ zero    = (@T@)0;
    const @T@ one     = (@T@)1;
    @T@       b[4]    = { zero, zero, zero, zero };
    @T@       diff[4] = { zero, zero, zero, zero };
    @T@       sum[4]  = { zero, zero, zero, zero };
    const @T@ d       = d_vec_@S@_dot(_a, _b, 4u);
    const @T@ flip    = (d < zero) ? -one : one;
    size_t    i       = 0u;

    // the shorter arc's end, and the chords to it and through it
    for (i = 0u; i < 4u; ++i)
    {
        b[i]    = flip * _b[i];
        diff[i] = _a[i] - b[i];
        sum[i]  = _a[i] + b[i];
    }

    {
        const @T@ chord = d_vec_@S@_norm(diff, 4u);
        const @T@ other = d_vec_@S@_norm(sum, 4u);
        const @T@ theta = (one + one) * d_math_@S@_atan2(chord, other);
        @T@       s_a   = one - _t;
        @T@       s_b   = _t;

        // an angle: the arc's sines
        if (theta != zero)
        {
            const @T@ s    = d_math_@S@_sin(theta);
            const @T@ rest = one - _t;

            s_a = d_math_@S@_sin(rest * theta) / s;
            s_b = d_math_@S@_sin(_t * theta) / s;
        }

        // each part of the arc
        for (i = 0u; i < 4u; ++i)
        {
            const @T@ from = s_a * _a[i];
            const @T@ to   = s_b * b[i];

            _out[i] = from + to;
        }
    }

    return;
}


// @SECTION@.6    Exponential, logarithm and powers
//------------------------------------------------------------------------------
// The complex functions in q's plane (section 1.7), principal values (S275):
// for a vector part along im alone - y and z 0 - the complex function of w
// + x i, complex_number.h's in the same form, y and z as they are, so that a complex
// number's is its own bit for bit; otherwise the pure body the kernel rounded
// once, the library one the same in the family's type on complex_number.h's
// functions by their plain names. A NaN part, there, gives NaNs.
@EXP_FORMS@"""


QUAT_TRIG = r"""
// d_quat_@S@_from_axis_angle@F@
//   _out = the rotation of _angle radians about _axis, which need not be a
// unit vector: (axis sin(a/2) / |axis|, cos(a/2)). A zero axis names no
// rotation: the identity.
@FNQ@ void
d_quat_@S@_from_axis_angle@F@(
    @T@*       _out,
    const @T@* _axis,
    @T@        _angle
)
{
    const @T@ length = d_vec_@S@_norm_c(_axis, 3u);

    // a zero axis names no rotation
    if (length == (@T@)0)
    {
        _out[0] = (@T@)0;
        _out[1] = (@T@)0;
        _out[2] = (@T@)0;
        _out[3] = (@T@)1;
    }
    else
    {
        const @T@ half = _angle / (@T@)2;
        const @T@ sine = d_math_@S@_sin@F@(half);
        const @T@ s    = sine / length;

        _out[0] = _axis[0] * s;
        _out[1] = _axis[1] * s;
        _out[2] = _axis[2] * s;
        _out[3] = d_math_@S@_cos@F@(half);
    }

    return;
}

// d_quat_@S@_from_unit_axis_angle@F@
//   _out = (axis sin(a/2), cos(a/2)) for an axis the caller normalized (a
// zero one gives (0, 0, 0, cos(a/2))).
@FNQ@ void
d_quat_@S@_from_unit_axis_angle@F@(
    @T@*       _out,
    const @T@* _axis,
    @T@        _angle
)
{
    const @T@ half = _angle / (@T@)2;
    const @T@ s    = d_math_@S@_sin@F@(half);

    _out[0] = _axis[0] * s;
    _out[1] = _axis[1] * s;
    _out[2] = _axis[2] * s;
    _out[3] = d_math_@S@_cos@F@(half);

    return;
}
"""


# one of the four functions of section @SECTION@.6, in both bodies: @FN@ the
# name, @DOC@ its line, @ARGS@ and @PARAMS@ its extra argument, @KARGS@ the
# kernel's, @CPLX_EXTRA@ the complex function's.
QUAT_EXP = r"""
// d_quat_@S@_@FN@_c, d_quat_@S@_@FN@
//   _out = @DOC@
D_MATH_FN_KERNEL void
d_quat_@S@_@FN@_c(
    @T@*       _out,
    const @T@* _q@PARAMS@
)
{
    long double q[4] = { 0.0L, 0.0L, 0.0L, 0.0L };
    struct dj_internal_complex_part_ldbl r[4] =
        { { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 },
          { { 0.0L, 0.0L }, 0 } };

    // along im alone: the complex function
    if ( (_q[1] == (@T@)0) &&
         (_q[2] == (@T@)0) )
    {
        const struct dj_cplx_@S@ c = d_cplx_@S@_@FN@_c(
            d_cplx_@S@_make(_q[3], _q[0])@CPLX_EXTRA@);

        _out[0] = c.part[1];
        _out[1] = _q[1];
        _out[2] = _q[2];
        _out[3] = c.part[0];

        return;
    }

    d_internal_quat_@S@_widen(q, _q, 4u);

    // a NaN: NaNs
    if ( (d_internal_quaternion_has_nan_ldbl(q, 4u))@NAN_EXTRA@ )
    {
        d_internal_quat_@S@_nans(_out, 4u);

        return;
    }

    d_internal_quat_ld_@FN@_c(r, q@KARGS@);
    d_internal_quat_@S@_rounded(_out, r, 4u);

    return;
}

D_INLINE void
d_quat_@S@_@FN@(
    @T@*       _out,
    const @T@* _q@PARAMS@
)
{
    @T@    r[4] = { (@T@)0, (@T@)0,
                    (@T@)0, (@T@)0 };
    size_t i    = 0u;

    // along im alone: the complex function
    if ( (_q[1] == (@T@)0) &&
         (_q[2] == (@T@)0) )
    {
        const struct dj_cplx_@S@ c = d_cplx_@S@_@FN@(
            d_cplx_@S@_make(_q[3], _q[0])@CPLX_EXTRA@);

        _out[0] = c.part[1];
        _out[1] = _q[1];
        _out[2] = _q[2];
        _out[3] = c.part[0];

        return;
    }

    // a NaN: NaNs
    if ( (d_internal_quat_@S@_any_nan(_q, 4u))@NAN_EXTRA@ )
    {
        d_internal_quat_@S@_nans(_out, 4u);

        return;
    }

    {
        const struct dj_internal_quat_@S@_plain_plane p =
            d_internal_quat_@S@_plain_plane_of(_q);
        const struct dj_cplx_@S@ c = d_cplx_@S@_@FN@(
            d_cplx_@S@_make(p.w, p.r)@CPLX_EXTRA@);
@PLAIN_BODY@
        r[3] = c.part[0];
    }

    // the parts, after every read of _q
    for (i = 0u; i < 4u; ++i)
    {
        _out[i] = r[i];
    }

    return;
}
"""

QUAT_EXP_ALONG = r"""
        // the imaginary part along u
        for (i = 0u; i < 3u; ++i)
        {
            r[i] = d_internal_quat_@S@_part_along(p.u[i], c.part[1]);
        }
"""

QUAT_LOG_PLAIN = r"""
        const @T@ tiny =
            d_internal_math_@S@_pow2(-((@P@ / 2) + 2));

        // r far below w > 0: v / w, atan2(r, w) / r being 1 / w
        if ( (p.w > (@T@)0) &&
             (!d_internal_cplx_@S@_is_inf(p.w)) &&
             (p.r < (p.w * tiny)) )
        {
            for (i = 0u; i < 3u; ++i)
            {
                r[i] = _q[i] / _q[3];
            }
        }
        else
        {
            for (i = 0u; i < 3u; ++i)
            {
                r[i] = d_internal_quat_@S@_part_along(p.u[i], c.part[1]);
            }
        }
"""

QUAT_SQRT_PLAIN = r"""
        // the real part the larger, q finite: v / (2 Re), as 2 Re Im = r
        if ( (!d_internal_cplx_@S@_is_inf(p.r)) &&
             (!d_internal_cplx_@S@_is_inf(p.w)) &&
             (c.part[0] >= c.part[1]) &&
             (c.part[0] > (@T@)0) )
        {
            const @T@ twice = (@T@)2 * c.part[0];

            for (i = 0u; i < 3u; ++i)
            {
                r[i] = _q[i] / twice;
            }
        }
        else
        {
            for (i = 0u; i < 3u; ++i)
            {
                r[i] = d_internal_quat_@S@_part_along(p.u[i], c.part[1]);
            }
        }
"""

QUAT_EXP_SPECS = [
    # name, doc, params, kernel args, complex extra, nan extra, plain body
    ("exp", "e^q = e^w (cos |v| + u sin |v|), u = v / |v|.",
     "", "", "", "", QUAT_EXP_ALONG),
    ("log", "log q = log |q| + u atan2(|v|, w), the principal logarithm,\n"
            "// u = im where v is 0, so that log(-1) is pi im (S275).",
     "", "", "", "", QUAT_LOG_PLAIN),
    ("sqrt", "sqrt q, the principal square root, its real part >= 0: the\n"
             "// complex root of w + |v| i, its imaginary part along u.",
     "", "", "", "", QUAT_SQRT_PLAIN),
    ("pow", "q^_p = exp(p log q) for a real p, the principal power: the\n"
            "// complex one of w + |v| i, its imaginary part along u.",
     ",\n    @T@        _p", ", (long double)_p",
     ",\n            d_cplx_@S@_make(_p, (@T@)0)", " ||\n         (_p != _p)",
     QUAT_EXP_ALONG),
]


QUAT_HEAD = r"""
/*
TABLE OF CONTENTS
=================
1.  THE KERNELS
    -----------
    1.  Pairs and scaling
    2.  The algebra
    3.  The algebra in double
    4.  Rotation
    5.  Roots: the pure bodies'
    6.  Roots: the library bodies'
    7.  The pure bodies' functions
2.  THE FLOAT FAMILY (_f)
    ---------------------
    1.  Helpers
    2.  Algebra
    3.  Norms
    4.  Rotation
    5.  Construction and interpolation
    6.  Exponential, logarithm and powers
3.  THE DOUBLE FAMILY (_d)
    ----------------------
    1.  Helpers
    2.  Algebra
    3.  Norms
    4.  Rotation
    5.  Construction and interpolation
    6.  Exponential, logarithm and powers
4.  THE LONG DOUBLE FAMILY (_ld)
    ----------------------------
    1.  Helpers
    2.  Algebra
    3.  Norms
    4.  Rotation
    5.  Construction and interpolation
    6.  Exponential, logarithm and powers
5.  ONE NAME FOR EVERY FAMILY (C++)
    -------------------------------
*/

#ifndef DJINTERP_C_MATH_QUATERNION_H
#define DJINTERP_C_MATH_QUATERNION_H 1

// std
#include <float.h>           // LDBL_MANT_DIG, LDBL_MIN, LDBL_MIN_EXP, ...
#include <stddef.h>          // size_t
// djinterp
#include "./circular.h"        // d_math_sin_dbl, _cos_dbl and ours, double's
#include "./complex_number.h"  // d_complex_exp_*, _log_*, _sqrt_*, _pow_*,
                               // their kernels
#include "./elementary.h"      // d_math_sin_*, _cos_*, _sqrt_*, the pairs,
                               // d_internal_math_round_pair_*
#include "./exponential.h"     // d_internal_math_infinity_*
#include "./float_order.h"     // d_internal_math_pow2_*
#include "./matrix.h"          // d_matrix_identity_*
#include "./math_common.h"     // D_CONSTEXPR_CPP14_INLINE, D_MATH_FN_KERNEL, D_INLINE
#include "./power.h"           // d_internal_math_pair_sum_ldbl,
                               // _pair_product_ldbl
#include "./tangent.h"         // d_math_atan2_* and ours
#include "./vector.h"          // d_vector_cross_*, _dot_*, _norm_*,
                               // _scale_*, _add_*
"""

QUAT_TAIL = r"""

#endif  // DJINTERP_C_MATH_QUATERNION_H
"""

QUAT_ROOT_FORMS = (
    (5, "_c", "D_MATH_FN_KERNEL", "d_math_sqrt_c_ldbl", "Roots: the pure bodies'",
     "What takes a square root and no other real function, on the core's\n"
     "// _c root: a constant expression from C++14."),
    (6, "", "D_INLINE", "d_math_sqrt_ldbl", "Roots: the library bodies'",
     "The same, on the C library's square root, correctly rounded as the\n"
     "// _c root is: the same bits, faster."),
)

_QO = ("@T@*", "_out")
_QQ = ("const @T@*", "_q")
_QA = ("const @T@*", "_a")
_QB = ("const @T@*", "_b")
_QV = ("const @T@*", "_v")
_QM = ("const @T@*", "_m")
QUAT_OVERLOADS = [
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_multiply_fast_dbl", [_QO, _QA, _QB]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_multiply_dbl", [_QO, _QA, _QB]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_conjugate_dbl", [_QO, _QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_inverse_dbl", [_QO, _QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_divide_dbl", [_QO, _QA, _QB]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_left_divide_dbl", [_QO, _QA, _QB]),
    ("D_CONSTEXPR_CPP14_INLINE", "@T@", "d_quaternion_norm_c_dbl", [_QQ]),
    ("D_INLINE", "@T@", "d_quaternion_norm_dbl", [_QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_normalize_c_dbl", [_QO, _QQ]),
    ("D_INLINE", "void", "d_quaternion_normalize_dbl", [_QO, _QQ]),
    ("D_INLINE", "void", "d_quaternion_normalize_fast_dbl", [_QO, _QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_rotate_fast_dbl", [_QO, _QQ, _QV]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_rotate_dbl", [_QO, _QQ, _QV]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_to_matrix3_fast_dbl", [_QO, _QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_to_matrix3_dbl", [_QO, _QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_to_matrix4_fast_dbl", [_QO, _QQ]),
    ("D_CONSTEXPR_CPP14_INLINE", "void", "d_quaternion_to_matrix4_dbl", [_QO, _QQ]),
]
for _f, _m in (("_c", "D_CONSTEXPR_CPP14_INLINE"), ("", "D_INLINE")):
    QUAT_OVERLOADS += [
        (_m, "void", "d_quaternion_from_matrix3" + _f + "_dbl", [_QO, _QM]),
        (_m, "void", "d_quaternion_from_matrix4" + _f + "_dbl", [_QO, _QM]),
        (_m, "void", "d_quaternion_from_two_vectors" + _f + "_dbl", [_QO, _QA, _QB]),
        (_m, "void", "d_quaternion_from_axis_angle" + _f + "_dbl", [_QO, ("const @T@*", "_axis"), ("@T@", "_angle")]),
        (_m, "void", "d_quaternion_from_unit_axis_angle" + _f + "_dbl", [_QO, ("const @T@*", "_axis"), ("@T@", "_angle")]),
        (_m, "void", "d_quaternion_nlerp" + _f + "_dbl", [_QO, _QA, _QB, ("@T@", "_t")]),
        (_m, "void", "d_quaternion_slerp" + _f + "_dbl", [_QO, _QA, _QB, ("@T@", "_t")]),
        (_m, "void", "d_quaternion_exp" + _f + "_dbl", [_QO, _QQ]),
        (_m, "void", "d_quaternion_log" + _f + "_dbl", [_QO, _QQ]),
        (_m, "void", "d_quaternion_sqrt" + _f + "_dbl", [_QO, _QQ]),
        (_m, "void", "d_quaternion_pow" + _f + "_dbl", [_QO, _QQ, ("@T@", "_p")]),
    ]


def quaternion():
    # (a blank line before it, its text): each wrapped to 72 columns
    paragraphs = [
        (False,
         'Quaternions: the C core of math/quaternion.hpp and '
         "math/linear_algebra/quaternion.hpp, and of the language's "
         'quaternions, for float, double and long double.'),
        (False,
         'GENERATED by scripts/gen_c_math_float.py from one text for the '
         'three families: edit the generator, not this file.'),
        (True,
         "A quaternion here is a caller's array [x, y, z, w], x i + y j + "
         'z k + w, the order of glTF, Eigen and GLM, so that a renderer '
         "takes one as it is (S275); the product is Hamilton's, "
         "right-handed, and a rotation active, v' = q v q^-1, q v q* for a "
         'unit q (S276).'),
        (True,
         'Accurate by default (S276): the product, the inverse and the two '
         'quotients, the rotation and its matrix, the norm and '
         "normalization, the quaternion of a rotation matrix (Shepperd's "
         'method) and of two vectors, and nlerp are each one long double '
         'kernel, its parts carried as pairs where they cancel - every '
         "product of two parts exact by Dekker's, every sum of products "
         "Ogita, Rump and Oishi's Dot2 - and each family's part the "
         "kernel's rounded once, each factor scaled by a power of 2 where "
         "Dekker's products could overflow or lose their low parts, so that "
         "a small part beside a large one keeps its bits (S812); "
         "float's and double's product, inverse and quotients the same in "
         "double's pairs where double is evaluated in its own type, as SSE "
         "evaluates it, some ten times faster than the x87's long double. "
         "The product's parts are as accurate as their sums computed in "
         "twice the pairs' precision and rounded once. The rotation and "
         'its matrix take any q not 0, its norm cancelling, so that a q a '
         'few steps from unit length names the rotation of q / |q|. What '
         'takes a root and no other real function has two bodies, the pure body '
         'a constant expression from C++14 and the library one on the C '
         "library's root, the two giving the same bits."),
        (True,
         'slerp, exp, log, sqrt and real powers have two bodies, as the '
         'elementary functions do: the pure body one long double kernel, '
         'each of its parts a pair and a power of 2, rounded once to the '
         'family (S811); the library body the same algorithm in '
         "the family's type on the C library's. slerp along the shorter "
         'arc, its angle 2 atan2(|a - b|, |a + b|), accurate near 0 where '
         'acos(a . b) is not, a at t = 0 and b at t = 1 exactly. exp, log, '
         "sqrt and pow are the complex functions in q's plane, principal "
         'values (S275): f(q) = Re f(w + r i) + u Im f(w + r i), r = |v|, '
         "u = v / r; for v along im alone, complex_number.h's function itself, bit "
         'for bit, y and z as they are; log(-1) is pi im. In the pure '
         'kernels r, u and the angle are pairs, and a whole power is q '
         'squared again and again, no root taken (S370).'),
        (True,
         "The former formulas stay, in the family's type, as the _fast "
         'forms of the product, the rotation, its matrices and '
         "normalization (by a reciprocal square root), for a renderer's "
         "inner loops: their bits are the earlier header's, each part's "
         'error unbounded where products cancel. from_axis_angle and '
         'from_unit_axis_angle are as before.'),
        (True,
         'Where a part is infinite or a NaN: the product as written (the '
         "_fast formula); the quotients a times b's inverse, which is the "
         "conjugate's zeros for an infinite q and NaNs for a zero or NaN "
         "one; NaNs from the rotation, its matrix, Shepperd's method, two "
         'vectors, nlerp and slerp; the direction of the infinities from '
         "normalization, +inf from the norm; and in q's plane, an infinite "
         "r along v's infinities, a NaN part giving NaNs, a part of v that "
         'is 0 staying 0.'),
        (True,
         'The bounds, in steps (float_order.h) of each part from the part '
         'correctly rounded, as tests/djinterp/modules/math/c/quaternion/t_quaternion.c checks them '
         'at the points of math_tests_quaternion_refs.h, computed by mpmath: '
         'points exact in float, which every family takes, at the ends of '
         "each family's range, and at double's and long double's full "
         'width. The product within 1 but where its sum cancels, by u^2 '
         "times its terms' magnitudes (measured 0, but 8 for double where "
         'a sum cancels to 2^-50 of its terms); the inverse, the two '
         'quotients, the rotation and its matrix, the norm, normalization, '
         "Shepperd's method, two vectors' quaternion, nlerp and the pure "
         'bodies of slerp, exp, log, sqrt and pow within 1 in every family, '
         "measured 0. slerp's "
         'library body within 4 steps of its largest part (measured 2); the '
         "library bodies of exp, log, sqrt and pow, which take |v| rounded once in the "
         "family's type, within 12, 4, 4 and 12 steps of the largest part "
         'where |v| is below 16 and |p| below 8 (measured 8, 3, 2 and 5): '
         "exp's and pow's grow with |v| and p, as the cosine of a rounded "
         "|v| does."),
        (True,
         'Each of these but the library bodies is good to some 2^-(P + 24) '
         "of itself before its one rounding, P long double's precision, so "
         "that a float's and a double's parts have the same bits whatever "
         "long double is - MSVC's double, the x87's 64 bits, ARM64's 113 - but "
         'where the exact part lies as near a midpoint: one double in some '
         '2^23 where long double is double (S811). '
         'tests/djinterp/modules/math/c/core/t_long_double.c holds them to '
         'it. exp and pow keep it up to an angle of some 2^25 radians where '
         'long double is double and 2^45 on the x87 (S813), slerp for unit '
         "quaternions, and Shepperd's method for a rotation's matrix, or "
         'nearly one.'),
    ]
    lines = []
    for n, (blank, paragraph) in enumerate(paragraphs):
        # each paragraph wrapped, the first flush, the rest indented two
        # spaces as the banners' paragraphs are
        lead = "" if n == 0 else "  "
        lines += ([""] if blank else []) + textwrap.wrap(
            lead + paragraph, 72, break_long_words=False,
            break_on_hyphens=False)
    text = banner("quaternion.h", lines, "2026.10.04", "2026.12.25")
    text += "\n" + QUAT_HEAD
    text += QUAT_KERNELS_PURE
    for sub, ks, kq, root, title, prose in QUAT_ROOT_FORMS:
        text += (QUAT_KERNELS_ROOT.replace("@SUB@", str(sub))
                 .replace("@TITLE@", title).replace("@PROSE@", prose)
                 .replace("@KS@", ks).replace("@KQ@", kq)
                 .replace("@SQRT@", root))
    text += QUAT_KERNELS_FUNCTIONS
    for i, (suffix, ctype, prefix, prose) in enumerate(FAMILIES):
        upper = prose.upper()
        forms = ""
        for f, rt in (("_c", ""), ("", "_RT")):
            forms += QUAT_TRIG.replace("@F@", f).replace("@RT@", rt).replace("@FNQ@", "D_INLINE" if rt else "D_CONSTEXPR_CPP14_INLINE")
        exps = ""
        for fn, doc, params, kargs, cextra, nextra, plain in QUAT_EXP_SPECS:
            exps += (QUAT_EXP.replace("@PLAIN_BODY@", plain.rstrip("\n"))
                     .replace("@FN@", fn).replace("@DOC@", doc)
                     .replace("@PARAMS@", params).replace("@KARGS@", kargs)
                     .replace("@CPLX_EXTRA@", cextra)
                     .replace("@NAN_EXTRA@", nextra))
        body = QUAT_FAMILY.replace("@TRIG_FORMS@", forms)
        body = body.replace("@EXP_FORMS@", exps)
        body = body.replace("@NARROW_D2@",
                            QUAT_NARROW_D2.get(suffix, "").rstrip("\n"))
        body = body.replace("@SECTION@", str(i + 2)).replace("@UPPER@", upper)
        family = quat_d2(instantiate(body, suffix, ctype, prefix, prose),
                         suffix)
        # long double's algebra takes long double's pairs alone: its prose
        # says so where float's and double's names both pairs
        if suffix == "ld":
            for old, new in QUAT_LD_PROSE:
                assert family.count(old) == 1, old
                family = family.replace(old, new)
        text += family
    text += overload_section("5.  ONE NAME FOR EVERY FAMILY (C++)",
                             QUAT_OVERLOADS)
    text += QUAT_TAIL
    return text


QUAT_NARROW_D2 = {"f": r"""// d_internal_quaternion_narrow_d2_f
//   _out = each of _p's _n double pairs rounded once to float, as
// d_internal_math_round_pair_f rounds a long double one: the conversion,
// and where it lands on a midpoint between two floats the low part's sign;
// a finite sum past float's range an infinity, but for the midpoint above
// the largest finite float with the sum below it.
D_CONSTEXPR_CPP14_INLINE void
d_internal_quaternion_narrow_d2_f(
    float*                                _out,
    const struct dj_internal_math_pair_dbl* _p,
    size_t                                _n
)
{
    size_t i = 0u;

    // each pair, rounded once
    for (i = 0u; i < _n; ++i)
    {
        const double hi      = _p[i].high;
        const double lo      = _p[i].low;
        const float  nearest = (float)hi;
        const double rest    = hi - (double)nearest;
        float        value   = nearest;

        // a finite sum the conversion took past the largest finite float
        if ( ( (nearest > FLT_MAX) ||
               (nearest < -FLT_MAX) ) &&
             (hi <= DBL_MAX) &&
             (hi >= -DBL_MAX) )
        {
            const double gap = (double)FLT_MAX -
                               (double)d_math_next_down_f(FLT_MAX);
            const double mid = (nearest > 0.0f) ?
                                   ((double)FLT_MAX + (gap / 2.0)) :
                                   (-(double)FLT_MAX - (gap / 2.0));

            // the midpoint above it, the sum below: the largest float
            if ( (hi == mid) &&
                 ( (nearest > 0.0f) ? (lo < 0.0) : (lo > 0.0) ) )
            {
                value = (nearest > 0.0f) ? FLT_MAX : -FLT_MAX;
            }
        }
        // hi rounded down to nearest, from the midpoint, the sum above it
        else if ( (rest > 0.0) &&
                  (lo > 0.0) )
        {
            const float up = d_math_next_up_f(nearest);

            if ((rest + rest) == ((double)up - (double)nearest))
            {
                value = up;
            }
        }
        // hi rounded up to nearest, from the midpoint, the sum below it
        else if ( (rest < 0.0) &&
                  (lo < 0.0) )
        {
            const float down = d_math_next_down_f(nearest);

            if ((rest + rest) == ((double)down - (double)nearest))
            {
                value = down;
            }
        }

        _out[i] = value;
    }

    return;
}
""", "d": r"""// d_internal_quaternion_narrow_d2_dbl
//   _out = each of _p's _n pairs' high part, the sum rounded once.
D_CONSTEXPR_CPP14_INLINE void
d_internal_quaternion_narrow_d2_dbl(
    double*                               _out,
    const struct dj_internal_math_pair_dbl* _p,
    size_t                                _n
)
{
    size_t i = 0u;

    // each pair's high part
    for (i = 0u; i < _n; ++i)
    {
        _out[i] = _p[i].high;
    }

    return;
}
"""}


QUAT_LD_PROSE = (
    ("// the sum of its four products as Dot2 sums them, rounded once: in "
     "double's\n// pairs where double is evaluated in its own type (section "
     "1.3), long\n// double's otherwise (section 1.2); where an operand has "
     "an infinite or NaN\n// part, the formula as written "
     "(d_quaternion_multiply_fast_ldbl).",
     "// the sum of its four products as Dot2 sums them in long double's "
     "pairs\n// (section 1.2), rounded once; where an operand has an "
     "infinite or NaN\n// part, the formula as written "
     "(d_quaternion_multiply_fast_ldbl)."),
    ("// once, in double's pairs or long double's as d_quaternion_multiply_ldbl "
     "takes\n// them.",
     "// once, in long double's pairs as d_quaternion_multiply_ldbl takes them."),
)


def quat_d2(text, suffix):
    """text with each block "#if @D2@ ... #else  // @D2@ ... #endif  // @D2@"
    made the test of double's evaluation for float and double, whose
    algebra takes double's pairs where double is evaluated in its own type;
    for long double its #else part alone (cplx_wide's way)."""
    keep = suffix in ("f", "d")
    out = []
    state = None
    for line in text.split("\n"):
        if line == "#if @D2@":
            state = "d2"
            if keep:
                out.append("#if !D_MATH_DBL_EVAL_WIDE")
            continue
        if line == "#else  // @D2@":
            state = "else"
            if keep:
                out.append("#else  // !D_MATH_DBL_EVAL_WIDE")
            continue
        if line == "#endif  // @D2@":
            state = None
            if keep:
                out.append("#endif  // !D_MATH_DBL_EVAL_WIDE")
            continue
        if (state == "d2") and (not keep):
            continue
        out.append(line)
    return "\n".join(out)
