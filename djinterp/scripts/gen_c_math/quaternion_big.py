"""gen_c_math.quaternion_big - quaternion.h's section 1.8 (chunk 113): each
quaternion function in big_functions.h's 256 bits, by which a part is settled
that its pair of long doubles leaves too near the middle between two values
(S818)."""


QUAT_BIG = r"""

// 1.8    The functions in 256 bits
//------------------------------------------------------------------------------
// Each function above again, on precision/big_functions.h's numbers: what
// settles a part that its pair of long doubles leaves too near the middle
// between two values of its family (S818). The algebra, the rotation and its
// matrix, the norm, normalization and Shepperd's method are sums of products,
// their quotients and roots: where a part lies within 2^-200 of a midpoint, the
// exact sign of what those terms come to there says on which side of it, so that
// each is the exact part rounded once, whatever its operands. The others are
// within 2^-230 of themselves, exp and pow but for an angle past 2^20, which costs
// them as many bits as it is past it where 256 do not hold it: a double's last
// from some 2^190 radians, its first at 2^255. A first term that may be a
// midpoint, where the next is too little for 256 bits, is moved to that one's side
// (beside, precision/big_functions.h).

// dj_internal_quaternion_big
//   enum: the function that d_internal_quaternion_big_value_ldbl is asked for:
// first the quotients of sums of products, then the roots of those.
enum dj_internal_quaternion_big
{
    D_INTERNAL_QUATERNION_BIG_MULTIPLY,
    D_INTERNAL_QUATERNION_BIG_DIVIDE,
    D_INTERNAL_QUATERNION_BIG_LEFT_DIVIDE,
    D_INTERNAL_QUATERNION_BIG_INVERSE,
    D_INTERNAL_QUATERNION_BIG_ROTATE,
    D_INTERNAL_QUATERNION_BIG_TO_MATRIX3,
    D_INTERNAL_QUATERNION_BIG_NORM,
    D_INTERNAL_QUATERNION_BIG_NORMALIZE,
    D_INTERNAL_QUATERNION_BIG_FROM_MATRIX3,
    D_INTERNAL_QUATERNION_BIG_FROM_TWO_VECTORS,
    D_INTERNAL_QUATERNION_BIG_FROM_AXIS,
    D_INTERNAL_QUATERNION_BIG_FROM_UNIT_AXIS,
    D_INTERNAL_QUATERNION_BIG_NLERP,
    D_INTERNAL_QUATERNION_BIG_SLERP,
    D_INTERNAL_QUATERNION_BIG_EXP,
    D_INTERNAL_QUATERNION_BIG_LOG,
    D_INTERNAL_QUATERNION_BIG_SQRT,
    D_INTERNAL_QUATERNION_BIG_POW
};

// dj_internal_quaternion_big_args_ldbl
//   struct: a function's operands as long doubles.
struct dj_internal_quaternion_big_args_ldbl
{
    long double a[9];
    long double b[9];
};

@ARGS@
// d_internal_quaternion_big_of_ldbl
//   _out = _v's _n parts, exactly; where any is infinite, the direction of the
// infinities instead: +-1 for each of those and 0 for the others.
D_MATH_FN_COLD void
d_internal_quaternion_big_of_ldbl(
    struct dj_internal_math_big_dbl* _out,
    const long double*               _v,
    size_t                           _n
)
{
    const bool directed = d_internal_quaternion_has_inf_ldbl(_v, _n);
    size_t     i        = 0u;

    for (i = 0u; i < _n; ++i)
    {
        const long double along =
            (!d_internal_complex_is_inf_ldbl(_v[i]))
                ? 0.0L
                : ((_v[i] < 0.0L) ? -1.0L : 1.0L);

        _out[i] = d_internal_math_big_of_ldbl(directed ? along : _v[i]);
    }

    return;
}

// d_internal_quaternion_big_entry_dbl
//   the terms of _by times the entry _row, _column of _q's rotation matrix times
// |q|^2, into *_sum: on the diagonal w^2 and that part's square less the other
// two's, and off it 2 x y less 2 w z, x and y the row's and the column's parts
// and z the third, or both where the column is the one before the row.
D_MATH_FN_COLD void
d_internal_quaternion_big_entry_dbl(
    struct dj_internal_math_big_terms_dbl* _sum,
    const struct dj_internal_math_big_dbl* _q,
    int                                    _row,
    int                                    _column,
    struct dj_internal_math_big_dbl        _by
)
{
    const struct dj_internal_math_big_dbl minus =
        d_internal_math_big_neg_dbl(_by);
    int i = 0;

    if (_row == _column)
    {
        for (i = 0; i < 4; ++i)
        {
            d_internal_math_big_put_product_dbl(
                _sum, d_internal_math_big_mul_dbl(_q[i], _q[i]),
                ( (i == 3) ||
                  (i == _row) ) ? _by : minus);
        }

        return;
    }

    d_internal_math_big_put_product_dbl(
        _sum, d_internal_math_big_scale_dbl(
                  d_internal_math_big_mul_dbl(_q[_row], _q[_column]), 1), _by);
    d_internal_math_big_put_product_dbl(
        _sum, d_internal_math_big_scale_dbl(
                  d_internal_math_big_mul_dbl(_q[3], _q[(3 - _row) - _column]),
                  1),
        ((((_column - _row) + 3) % 3) == 1) ? minus : _by);

    return;
}

// d_internal_quaternion_big_terms_ldbl
//   the terms of the part _i of _which, one of the first six, times |_b|^2 but
// for a product: _a _b, _a _b*, _b* _a, _b*, and _b's rotation of _a and its
// matrix, its entries by rows.
D_MATH_FN_COLD struct dj_internal_math_big_terms_dbl
d_internal_quaternion_big_terms_ldbl(
    enum dj_internal_quaternion_big _which,
    int                             _i,
    const long double*              _a,
    const long double*              _b
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    struct dj_internal_math_big_terms_dbl result =
        d_internal_math_big_no_terms_dbl();
    struct dj_internal_math_big_dbl a[4] = { zero, zero, zero, zero };
    struct dj_internal_math_big_dbl b[4] = { zero, zero, zero, zero };
    int k = 0;

    d_internal_quaternion_big_of_ldbl(b, _b, 4u);

    if (_which == D_INTERNAL_QUATERNION_BIG_TO_MATRIX3)
    {
        d_internal_quaternion_big_entry_dbl(&result, b, _i / 3, _i % 3,
                                            d_internal_math_big_one_dbl());

        return result;
    }

    if (_which == D_INTERNAL_QUATERNION_BIG_ROTATE)
    {
        d_internal_quaternion_big_of_ldbl(a, _a, 3u);

        for (k = 0; k < 3; ++k)
        {
            d_internal_quaternion_big_entry_dbl(&result, b, _i, k, a[k]);
        }

        return result;
    }

    // but for a product, b's conjugate
    for (k = 0; ( (_which != D_INTERNAL_QUATERNION_BIG_MULTIPLY) &&
                  (k < 3) ); ++k)
    {
        b[k] = d_internal_math_big_neg_dbl(b[k]);
    }

    if (_which == D_INTERNAL_QUATERNION_BIG_INVERSE)
    {
        d_internal_math_big_put_dbl(&result, b[_i]);

        return result;
    }

    d_internal_quaternion_big_of_ldbl(a, _a, 4u);

    // b* a: the two in the other order
    if (_which == D_INTERNAL_QUATERNION_BIG_LEFT_DIVIDE)
    {
        for (k = 0; k < 4; ++k)
        {
            const struct dj_internal_math_big_dbl t = a[k];

            a[k] = b[k];
            b[k] = t;
        }
    }

    // w w' less the vectors' dot product, or w v' + w' v + v x v'
    if (_i == 3)
    {
        for (k = 0; k < 4; ++k)
        {
            const struct dj_internal_math_big_dbl t =
                d_internal_math_big_mul_dbl(a[k], b[k]);

            d_internal_math_big_put_dbl(
                &result, (k == 3) ? t : d_internal_math_big_neg_dbl(t));
        }

        return result;
    }

    {
        const int j = (_i + 1) % 3;
        const int l = (_i + 2) % 3;

        d_internal_math_big_put_dbl(
            &result, d_internal_math_big_mul_dbl(a[3], b[_i]));
        d_internal_math_big_put_dbl(
            &result, d_internal_math_big_mul_dbl(a[_i], b[3]));
        d_internal_math_big_put_dbl(
            &result, d_internal_math_big_mul_dbl(a[j], b[l]));
        d_internal_math_big_put_dbl(
            &result, d_internal_math_big_neg_dbl(
                         d_internal_math_big_mul_dbl(a[l], b[j])));
    }

    return result;
}

// d_internal_quaternion_big_square_dbl
//   the sum of the squares of _v's _n parts.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_quaternion_big_square_dbl(
    const struct dj_internal_math_big_dbl* _v,
    size_t                                 _n
)
{
    struct dj_internal_math_big_dbl result = { { 0 }, 0, false };
    size_t                          i      = 0u;

    for (i = 0u; i < _n; ++i)
    {
        result = d_internal_math_big_add_dbl(
            result, d_internal_math_big_mul_dbl(_v[i], _v[i]));
    }

    return result;
}

// d_internal_quaternion_big_unit_dbl
//   _out = _v / |_v|, _v's _n parts not all 0; as they are where they are. Where
// the others are below 2^-100 of the largest, |_v| is a little more than that
// one, and the rest are a little nearer 0 than their quotients by it.
D_MATH_FN_COLD void
d_internal_quaternion_big_unit_dbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _v,
    size_t                                 _n
)
{
    const struct dj_internal_math_big_dbl n = d_internal_math_big_sqrt_dbl(
        d_internal_quaternion_big_square_dbl(_v, _n));
    struct dj_internal_math_big_terms_dbl sum =
        d_internal_math_big_no_terms_dbl();
    size_t most = 0u;
    size_t i    = 0u;

    for (i = 1u; i < _n; ++i)
    {
        struct dj_internal_math_big_dbl a = _v[most];
        struct dj_internal_math_big_dbl b = _v[i];

        a.negative = false;
        b.negative = false;
        most       = d_internal_math_big_less_dbl(a, b) ? i : most;
    }

    for (i = 0u; i < _n; ++i)
    {
        if (i != most)
        {
            d_internal_math_big_put_dbl(
                &sum, d_internal_math_big_mul_dbl(_v[i], _v[i]));
        }
    }

    {
        const struct dj_internal_math_big_dbl rest =
            d_internal_math_big_total_dbl(sum);
        const bool tiny = ( (!d_internal_math_big_is_zero_dbl(rest)) &&
                            (d_internal_math_big_less_dbl(
                                 d_internal_math_big_scale_dbl(rest, 200),
                                 d_internal_math_big_mul_dbl(_v[most],
                                                             _v[most]))) );

        for (i = 0u; i < _n; ++i)
        {
            _out[i] = ( (d_internal_math_big_is_zero_dbl(n)) ||
                        (d_internal_math_big_is_zero_dbl(_v[i])) )
                          ? _v[i]
                          : d_internal_math_big_below_dbl(
                                d_internal_math_big_div_dbl(_v[i], n), tiny);
        }
    }

    return;
}

// d_internal_quaternion_big_candidate_ldbl
//   the terms of Shepperd's candidate _k for the rotation matrix _m: 4 x^2 = 1 +
// m00 - m11 - m22 and so on, 4 w^2 their sum.
D_MATH_FN_COLD struct dj_internal_math_big_terms_dbl
d_internal_quaternion_big_candidate_ldbl(
    const long double* _m,
    size_t             _k
)
{
    struct dj_internal_math_big_terms_dbl result =
        d_internal_math_big_no_terms_dbl();
    size_t i = 0u;

    d_internal_math_big_put_dbl(&result, d_internal_math_big_one_dbl());

    for (i = 0u; i < 3u; ++i)
    {
        d_internal_math_big_put_dbl(
            &result, d_internal_math_big_of_ldbl(
                         ( (_k == 3u) ||
                           (_k == i) ) ? _m[4u * i] : -_m[4u * i]));
    }

    return result;
}

// d_internal_quaternion_big_off_ldbl
//   the two entries of the rotation matrix _m, the second with its sign, whose
// sum is 4 times the product of the parts _k and _i, not the same, of its
// quaternion: m01 + m10 for x and y, and m21 - m12 for w and x, each other two
// in the same order.
D_MATH_FN_COLD long double
d_internal_quaternion_big_off_ldbl(
    const long double* _m,
    size_t             _k,
    size_t             _i,
    bool               _second
)
{
    const size_t a = (_k < _i) ? _k : _i;
    const size_t b = (_k < _i) ? _i : _k;

    // w and a: the entry a + 2, a + 1, less its transposed
    if (b == 3u)
    {
        const size_t r = (a + 2u) % 3u;
        const size_t c = (a + 1u) % 3u;

        return _second ? -_m[(3u * c) + r]
                       : _m[(3u * r) + c];
    }

    return _second ? _m[(3u * b) + a]
                   : _m[(3u * a) + b];
}

// d_internal_quaternion_big_left_ldbl
//   the sign, as -1, 0 or 1, of the part _i of _which, one of the roots, less
// _m, a midpoint, exact: by the squares, of |q|, of a part of q over it, and of
// Shepperd's, the root of a candidate over 2 or an entry's sum over twice it.
D_MATH_FN_COLD int
d_internal_quaternion_big_left_ldbl(
    enum dj_internal_quaternion_big _which,
    size_t                          _i,
    const long double*              _b,
    struct dj_internal_math_big_dbl _m
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    struct dj_internal_math_big_terms_dbl sum  =
        d_internal_math_big_no_terms_dbl();
    struct dj_internal_math_big_dbl b[4] = { zero, zero, zero, zero };
    size_t k = 0u;
    int    i = 0;

    if (_which == D_INTERNAL_QUATERNION_BIG_FROM_MATRIX3)
    {
        const struct dj_internal_math_big_dbl twice =
            d_internal_math_big_scale_dbl(_m, 1);

        k = d_internal_quaternion_matrix3_largest_ldbl(_b);
        sum = d_internal_quaternion_big_candidate_ldbl(_b, k);

        if (k == _i)
        {
            d_internal_math_big_put_square_dbl(&sum, twice, true);
        }
        else
        {
            const struct dj_internal_math_big_terms_dbl c = sum;
            const struct dj_internal_math_big_dbl square  =
                d_internal_math_big_mul_dbl(twice, twice);
            const struct dj_internal_math_big_dbl x =
                d_internal_math_big_of_ldbl(
                    d_internal_quaternion_big_off_ldbl(_b, k, _i, false));
            const struct dj_internal_math_big_dbl y =
                d_internal_math_big_of_ldbl(
                    d_internal_quaternion_big_off_ldbl(_b, k, _i, true));

            // (x + y)^2 less 4 m^2 times the candidate
            sum = d_internal_math_big_no_terms_dbl();
            d_internal_math_big_put_dbl(&sum,
                                        d_internal_math_big_mul_dbl(x, x));
            d_internal_math_big_put_dbl(
                &sum, d_internal_math_big_scale_dbl(
                          d_internal_math_big_mul_dbl(x, y), 1));
            d_internal_math_big_put_dbl(&sum,
                                        d_internal_math_big_mul_dbl(y, y));

            for (i = 0; i < 4; ++i)
            {
                d_internal_math_big_put_product_dbl(
                    &sum, square, d_internal_math_big_neg_dbl(c.term[i]));
            }
        }
    }
    else
    {
        d_internal_quaternion_big_of_ldbl(b, _b, 4u);

        if (_which == D_INTERNAL_QUATERNION_BIG_NORMALIZE)
        {
            d_internal_math_big_put_square_dbl(&sum, b[_i], false);
        }

        // the squares of q's parts, or of those by the midpoint
        for (k = 0u; k < 4u; ++k)
        {
            if (_which == D_INTERNAL_QUATERNION_BIG_NORMALIZE)
            {
                d_internal_math_big_put_square_dbl(
                    &sum, d_internal_math_big_mul_dbl(_m, b[k]), true);
            }
            else
            {
                d_internal_math_big_put_square_dbl(&sum, b[k], false);
            }
        }

        if (_which == D_INTERNAL_QUATERNION_BIG_NORM)
        {
            d_internal_math_big_put_square_dbl(&sum, _m, true);
        }
    }

    i = d_internal_math_big_sign_dbl(sum);

    // the magnitudes' difference, by the midpoint's sign
    return _m.negative ? -i : i;
}

// dj_internal_quaternion_big_angle_dbl
//   struct: an angle as units of pi/6, a multiple of 1/2, and radians more.
struct dj_internal_quaternion_big_angle_dbl
{
    struct dj_internal_math_big_dbl units;
    struct dj_internal_math_big_dbl rest;
};

// d_internal_quaternion_big_angle_of_dbl
//   the angle of x + y i, y^2 = _yy and x^2 = _xx, not both 0, _more their
// difference, y >= 0, and x < 0 where _left: exactly units alone where it is a
// multiple of pi/6 or of pi/4, which the squares tell, and otherwise from the
// nearest axis or diagonal, there by tan(a - pi/4) = (y^2 - x^2) / (y + x)^2, so
// that what is left keeps its bits.
D_MATH_FN_COLD struct dj_internal_quaternion_big_angle_dbl
d_internal_quaternion_big_angle_of_dbl(
    struct dj_internal_math_big_dbl _yy,
    struct dj_internal_math_big_dbl _xx,
    struct dj_internal_math_big_dbl _more,
    bool                            _left
)
{
    const struct dj_internal_math_big_dbl zero  = { { 0 }, 0, false };
    const struct dj_internal_math_big_dbl three =
        d_internal_math_big_of_ldbl(3.0L);
    struct dj_internal_quaternion_big_angle_dbl result = { zero, zero };
    long double units = 0.0L;

    if (d_internal_math_big_is_zero_dbl(_yy))
    {
        units = 0.0L;
    }
    else if (d_internal_math_big_is_zero_dbl(_xx))
    {
        units = 3.0L;
    }
    else if (d_internal_math_big_is_zero_dbl(_more))
    {
        units = 1.5L;
    }
    else if (d_internal_math_big_is_zero_dbl(d_internal_math_big_sub_dbl(
                 _yy, d_internal_math_big_mul_dbl(three, _xx))))
    {
        units = 2.0L;
    }
    else if (d_internal_math_big_is_zero_dbl(d_internal_math_big_sub_dbl(
                 d_internal_math_big_mul_dbl(three, _yy), _xx)))
    {
        units = 1.0L;
    }
    else
    {
        const struct dj_internal_math_big_dbl x =
            d_internal_math_big_sqrt_dbl(_xx);
        const struct dj_internal_math_big_dbl y =
            d_internal_math_big_sqrt_dbl(_yy);
        const struct dj_internal_math_big_dbl sum =
            d_internal_math_big_add_dbl(x, y);

        // y below x / 2, x below y / 2, or neither
        if (d_internal_math_big_less_dbl(d_internal_math_big_scale_dbl(y, 1),
                                         x))
        {
            units       = 0.0L;
            result.rest = d_internal_math_big_atan2_dbl(y, x);
        }
        else if (d_internal_math_big_less_dbl(
                     d_internal_math_big_scale_dbl(x, 1), y))
        {
            units       = 3.0L;
            result.rest = d_internal_math_big_neg_dbl(
                d_internal_math_big_atan2_dbl(x, y));
        }
        else
        {
            units       = 1.5L;
            result.rest = d_internal_math_big_atan2_dbl(
                _more, d_internal_math_big_mul_dbl(sum, sum));
        }
    }

    // pi less it
    if (_left)
    {
        units       = 6.0L - units;
        result.rest = d_internal_math_big_neg_dbl(result.rest);
    }

    result.units = d_internal_math_big_of_ldbl(units);

    return result;
}

// d_internal_quaternion_big_radians_dbl
//   the angle _a in radians.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_quaternion_big_radians_dbl(
    struct dj_internal_quaternion_big_angle_dbl _a
)
{
    return d_internal_math_big_add_dbl(
        d_internal_math_big_div_small_dbl(
            d_internal_math_big_mul_dbl(_a.units,
                                        d_internal_math_big_half_pi_dbl()),
            3ul), _a.rest);
}

// d_internal_quaternion_big_modulo_dbl
//   _x less a multiple of 24, exactly, from -24 to 24: its integer part bit by
// bit by 24, and its fraction as it is.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_quaternion_big_modulo_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    struct dj_internal_math_big_dbl whole = _x;
    unsigned long                   sum   = 0ul;
    int                             k     = 0;

    // no integer part
    if ( (d_internal_math_big_is_zero_dbl(_x)) ||
         (_x.exponent <= 0) )
    {
        return _x;
    }

    for (k = 0; ( (k < _x.exponent) &&
                  (k < 256) ); ++k)
    {
        sum = ((2ul * sum) + d_internal_math_big_bit_dbl(_x, 255 - k)) % 24ul;
    }

    // past its significand, whose last bits are 0: 0, or 8 and 16 in turn
    for (k = 0; ( (_x.exponent > 256) &&
                  (k < (2 - (_x.exponent % 2))) ); ++k)
    {
        sum = (2ul * sum) % 24ul;
    }

    // the integer part, the bits below the point cleared
    for (k = 0; k < 16; ++k)
    {
        const int keep = (16 * (k + 1)) - (256 - _x.exponent);

        if (keep <= 0)
        {
            whole.limb[k] = 0ul;
        }
        else if (keep < 16)
        {
            whole.limb[k] = (_x.limb[k] >> (16 - keep)) << (16 - keep);
        }
    }

    return d_internal_math_big_add_dbl(
        d_internal_math_big_of_ldbl(_x.negative ? -(long double)sum
                                                : (long double)sum),
        d_internal_math_big_sub_dbl(_x, whole));
}

// d_internal_quaternion_big_turned_dbl
//   cos + i sin of _t times the angle _a: _a's units by _t less any multiple of
// 24, and those less the nearest multiple of 3, by quarter turns, 1/2 and the
// root of 3 over 2 exactly at pi/6 from an axis.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_quaternion_big_turned_dbl(
    struct dj_internal_quaternion_big_angle_dbl _a,
    struct dj_internal_math_big_dbl             _t
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    const struct dj_internal_math_big_dbl units = d_internal_math_big_mul_dbl(
        d_internal_quaternion_big_modulo_dbl(_t), _a.units);
    const struct dj_internal_math_big_dbl rest =
        d_internal_math_big_mul_dbl(_t, _a.rest);
    // units / 3, 144 / 3 at most, to the nearest
    const int quarters = d_internal_math_big_nearest_dbl(
        d_internal_math_big_div_small_dbl(units, 3ul));
    const int quadrant = ((quarters % 4) + 4) % 4;
    const struct dj_internal_math_big_dbl left = d_internal_math_big_sub_dbl(
        units, d_internal_math_big_of_ldbl(3.0L * (long double)quarters));
    struct dj_internal_math_big_two_dbl w = { { zero, zero } };
    struct dj_internal_math_big_two_dbl result = { { zero, zero } };
    struct dj_internal_math_big_dbl one = left;

    one.negative = false;

    // pi/6 either way: 1/2, and the root of 3 over 2
    if ( (d_internal_math_big_is_zero_dbl(rest)) &&
         (d_internal_math_big_is_zero_dbl(d_internal_math_big_sub_dbl(
              one, d_internal_math_big_one_dbl()))) )
    {
        w.part[0] = d_internal_math_big_of_ldbl(left.negative ? -0.5L : 0.5L);
        w.part[1] = d_internal_math_big_scale_dbl(
            d_internal_math_big_sqrt_dbl(d_internal_math_big_of_ldbl(3.0L)),
            -1);
    }
    else
    {
        w = d_internal_math_big_sin_cos_dbl(d_internal_math_big_add_dbl(
            d_internal_math_big_div_small_dbl(
                d_internal_math_big_mul_dbl(
                    left, d_internal_math_big_half_pi_dbl()), 3ul), rest));
    }

    // by the quarter turns, the cosine first
    result.part[0] = ((quadrant % 2) == 0) ? w.part[1] : w.part[0];
    result.part[1] = ((quadrant % 2) == 0) ? w.part[0] : w.part[1];

    if ( (quadrant == 1) ||
         (quadrant == 2) )
    {
        result.part[0] = d_internal_math_big_neg_dbl(result.part[0]);
    }

    if (quadrant >= 2)
    {
        result.part[1] = d_internal_math_big_neg_dbl(result.part[1]);
    }

    return result;
}

// d_internal_quaternion_big_flipped_dbl
//   _out = _b, or -_b where _a . _b < 0, four parts each: the end of the shorter
// arc from _a, a zero's sign turned too. _out may be _b.
D_MATH_FN_COLD void
d_internal_quaternion_big_flipped_dbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _a,
    const struct dj_internal_math_big_dbl* _b
)
{
    struct dj_internal_math_big_terms_dbl dot =
        d_internal_math_big_no_terms_dbl();
    size_t i = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        d_internal_math_big_put_dbl(&dot,
                                    d_internal_math_big_mul_dbl(_a[i], _b[i]));
    }

    {
        const bool flip = (d_internal_math_big_sign_dbl(dot) < 0);

        for (i = 0u; i < 4u; ++i)
        {
            _out[i]          = _b[i];
            _out[i].negative = (_b[i].negative != flip);
        }
    }

    return;
}

// d_internal_quaternion_big_line_dbl
//   _out = (1 - _t) _a + _t _b, four parts each: a - t a + t b, summed exactly.
D_MATH_FN_COLD void
d_internal_quaternion_big_line_dbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _a,
    const struct dj_internal_math_big_dbl* _b,
    struct dj_internal_math_big_dbl        _t
)
{
    size_t i = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        struct dj_internal_math_big_terms_dbl sum =
            d_internal_math_big_no_terms_dbl();

        d_internal_math_big_put_dbl(&sum, _a[i]);
        d_internal_math_big_put_dbl(
            &sum, d_internal_math_big_neg_dbl(
                      d_internal_math_big_mul_dbl(_t, _a[i])));
        d_internal_math_big_put_dbl(&sum,
                                    d_internal_math_big_mul_dbl(_t, _b[i]));
        _out[i] = d_internal_math_big_total_dbl(sum);
    }

    return;
}

// d_internal_quaternion_big_slerp_dbl
//   _out = sin((1 - _t) theta) / sin theta _a + sin(_t theta) / sin theta _b,
// theta twice the angle whose tangent is |a - b| / |a + b|, and at theta = 0 the
// line; _b the shorter arc's end. Two terms that cancel to 2^-200 of themselves
// are taken to cancel altogether, as they do for a whole t, whose sines over sin
// theta are polynomials in cos theta, a quotient of the parts' own products. Where
// theta and t theta are below 2^-100, the line and theta^2 t (1 - t) (a (2 - t) + b
// (1 + t)) / 6 after it: that alone where the line is 0, and otherwise the line on
// its side. A zero here has the sign of its part.
D_MATH_FN_COLD void
d_internal_quaternion_big_slerp_dbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _a,
    const struct dj_internal_math_big_dbl* _b,
    struct dj_internal_math_big_dbl        _t
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    const struct dj_internal_math_big_dbl one  = d_internal_math_big_one_dbl();
    struct dj_internal_math_big_dbl d[4]       = { zero, zero, zero, zero };
    struct dj_internal_math_big_dbl s[4]       = { zero, zero, zero, zero };
    struct dj_internal_math_big_terms_dbl dot  =
        d_internal_math_big_no_terms_dbl();
    size_t i = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        d[i] = d_internal_math_big_sub_dbl(_a[i], _b[i]);
        s[i] = d_internal_math_big_add_dbl(_a[i], _b[i]);
    }

    {
        const struct dj_internal_math_big_dbl dd =
            d_internal_quaternion_big_square_dbl(d, 4u);

        // no angle: the line
        if (d_internal_math_big_is_zero_dbl(dd))
        {
            d_internal_quaternion_big_line_dbl(_out, _a, _b, _t);

            return;
        }

        // a tiny angle
        {
            const struct dj_internal_math_big_dbl ss =
                d_internal_quaternion_big_square_dbl(s, 4u);
            const struct dj_internal_math_big_dbl far_dd =
                d_internal_math_big_scale_dbl(
                    d_internal_math_big_mul_dbl(
                        dd, (_t.exponent > 0)
                                ? d_internal_math_big_mul_dbl(_t, _t) : one),
                    200);

            if (d_internal_math_big_less_dbl(far_dd, ss))
            {
                // theta^2 t (1 - t) / 6, theta^2 four times |a - b|^2 / |a + b|^2
                const struct dj_internal_math_big_dbl c =
                    d_internal_math_big_div_small_dbl(
                        d_internal_math_big_mul_dbl(
                            d_internal_math_big_scale_dbl(
                                d_internal_math_big_div_dbl(dd, ss), 2),
                            d_internal_math_big_mul_dbl(
                                _t, d_internal_math_big_sub_dbl(one, _t))),
                        6ul);
                const struct dj_internal_math_big_dbl two =
                    d_internal_math_big_scale_dbl(one, 1);

                d_internal_quaternion_big_line_dbl(_out, _a, _b, _t);

                for (i = 0u; i < 4u; ++i)
                {
                    const struct dj_internal_math_big_dbl tail =
                        d_internal_math_big_mul_dbl(
                            c, d_internal_math_big_dot_dbl(
                                   _a[i],
                                   d_internal_math_big_sub_dbl(two, _t),
                                   _b[i],
                                   d_internal_math_big_add_dbl(one, _t)));

                    _out[i] = d_internal_math_big_is_zero_dbl(_out[i])
                                  ? tail
                                  : d_internal_math_big_beside_dbl(
                                        _out[i], d_internal_math_big_side_dbl(
                                                     _out[i], tail));

                    // two zeros' sum, -0 where each is
                    if ( (d_internal_math_big_is_zero_dbl(_a[i])) &&
                         (d_internal_math_big_is_zero_dbl(_b[i])) )
                    {
                        _out[i].negative =
                            ( (d_internal_math_big_less_dbl(one, _t) !=
                                   _a[i].negative) &&
                              (_t.negative != _b[i].negative) );
                    }
                }

                return;
            }
        }

        // |a - b|^2 - |a + b|^2 is -4 a . b
        for (i = 0u; i < 4u; ++i)
        {
            d_internal_math_big_put_dbl(
                &dot, d_internal_math_big_scale_dbl(
                          d_internal_math_big_mul_dbl(
                              d_internal_math_big_neg_dbl(_a[i]), _b[i]), 2));
        }

        {
            struct dj_internal_quaternion_big_angle_dbl theta =
                d_internal_quaternion_big_angle_of_dbl(
                    dd, d_internal_quaternion_big_square_dbl(s, 4u),
                    d_internal_math_big_total_dbl(dot), false);

            theta.units = d_internal_math_big_scale_dbl(theta.units, 1);
            theta.rest  = d_internal_math_big_scale_dbl(theta.rest, 1);

            {
                const struct dj_internal_math_big_dbl sine =
                    d_internal_quaternion_big_turned_dbl(theta, one).part[1];
                const struct dj_internal_math_big_dbl u =
                    d_internal_quaternion_big_turned_dbl(
                        theta, d_internal_math_big_sub_dbl(one, _t)).part[1];
                const struct dj_internal_math_big_dbl v =
                    d_internal_quaternion_big_turned_dbl(theta, _t).part[1];

                for (i = 0u; i < 4u; ++i)
                {
                    const struct dj_internal_math_big_dbl p =
                        d_internal_math_big_mul_dbl(u, _a[i]);
                    const struct dj_internal_math_big_dbl sum =
                        d_internal_math_big_add_dbl(
                            p, d_internal_math_big_mul_dbl(v, _b[i]));

                    // 2^-200 of its terms is nothing: the two are the same
                    _out[i] = ( (d_internal_math_big_is_zero_dbl(sum)) ||
                                ( (!d_internal_math_big_is_zero_dbl(p)) &&
                                  (sum.exponent < (p.exponent - 200)) ) )
                                  ? zero
                                  : d_internal_math_big_div_dbl(sum, sine);

                    // two zeros' sum, -0 where each is
                    if ( (d_internal_math_big_is_zero_dbl(_a[i])) &&
                         (d_internal_math_big_is_zero_dbl(_b[i])) )
                    {
                        _out[i].negative =
                            ( (u.negative != _a[i].negative) &&
                              (v.negative != _b[i].negative) );
                    }
                }
            }
        }
    }

    return;
}

// d_internal_quaternion_big_two_vectors_ldbl
//   _out = the unit quaternion of the shortest rotation from _a's direction to
// _b's, 3-vectors, finite: (a x b, |a| |b| + a . b), the last |a x b|^2 / (|a|
// |b| - a . b) where a . b < 0, over its norm; the half turn about a x e_k where
// the two are exactly opposed; 1 where either is 0. Within 2^-100 of one direction
// the first three are a x b / (2 a . b) less 3 |a x b|^2 / (8 (a . b)^2) of
// themselves, and of opposed ones w is |a x b| / (2 |a . b|) less as much.
D_MATH_FN_COLD void
d_internal_quaternion_big_two_vectors_ldbl(
    struct dj_internal_math_big_dbl* _out,
    const long double*               _a,
    const long double*               _b
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    struct dj_internal_math_big_dbl a[3] = { zero, zero, zero };
    struct dj_internal_math_big_dbl b[3] = { zero, zero, zero };
    struct dj_internal_math_big_dbl c[3] = { zero, zero, zero };
    struct dj_internal_math_big_dbl q[4] = { zero, zero, zero, zero };
    struct dj_internal_math_big_dbl along = zero;
    struct dj_internal_math_big_terms_dbl dot =
        d_internal_math_big_no_terms_dbl();
    bool   tiny    = false;
    bool   opposed = false;
    size_t i       = 0u;

    d_internal_quaternion_big_of_ldbl(a, _a, 3u);
    d_internal_quaternion_big_of_ldbl(b, _b, 3u);

    for (i = 0u; i < 3u; ++i)
    {
        const size_t j = (i + 1u) % 3u;
        const size_t k = (i + 2u) % 3u;

        c[i] = d_internal_math_big_dot_dbl(
            a[j], b[k], d_internal_math_big_neg_dbl(a[k]), b[j]);
        q[i] = c[i];
        d_internal_math_big_put_dbl(&dot,
                                    d_internal_math_big_mul_dbl(a[i], b[i]));
    }

    {
        const struct dj_internal_math_big_dbl d =
            d_internal_math_big_total_dbl(dot);
        const struct dj_internal_math_big_dbl cc =
            d_internal_quaternion_big_square_dbl(c, 3u);
        // |a| |b|
        const struct dj_internal_math_big_dbl m = d_internal_math_big_sqrt_dbl(
            d_internal_math_big_mul_dbl(
                d_internal_quaternion_big_square_dbl(a, 3u),
                d_internal_quaternion_big_square_dbl(b, 3u)));

        along   = d;
        opposed = d.negative;
        tiny    = ( (!d_internal_math_big_is_zero_dbl(cc)) &&
                    (d_internal_math_big_less_dbl(
                         d_internal_math_big_scale_dbl(cc, 200),
                         d_internal_math_big_mul_dbl(d, d))) );

        if (d_internal_math_big_is_zero_dbl(m))
        {
            q[3] = d_internal_math_big_one_dbl();
        }
        else if (!d.negative)
        {
            q[3] = d_internal_math_big_add_dbl(m, d);
        }
        else if (!d_internal_math_big_is_zero_dbl(cc))
        {
            q[3] = d_internal_math_big_div_dbl(
                cc, d_internal_math_big_sub_dbl(m, d));
        }
        else
        {
            // a x e_k, e_k along a's smallest part
            const size_t k = d_internal_quaternion_smallest_ldbl(_a);

            q[(k + 1u) % 3u] = a[(k + 2u) % 3u];
            q[(k + 2u) % 3u] = d_internal_math_big_neg_dbl(a[(k + 1u) % 3u]);
        }
    }

    d_internal_quaternion_big_unit_dbl(_out, q, 4u);

    if (tiny)
    {
        const struct dj_internal_math_big_dbl one =
            d_internal_math_big_one_dbl();

        d_internal_quaternion_big_unit_dbl(q, c, 3u);

        for (i = 0u; i < 3u; ++i)
        {
            _out[i] = d_internal_math_big_below_dbl(
                opposed ? q[i]
                        : d_internal_math_big_div_dbl(
                              c[i], d_internal_math_big_scale_dbl(along, 1)),
                (!d_internal_math_big_is_zero_dbl(c[i])));
        }

        _out[3] = opposed
                      ? d_internal_math_big_below_dbl(
                            d_internal_math_big_div_dbl(
                                d_internal_math_big_sqrt_dbl(
                                    d_internal_quaternion_big_square_dbl(c,
                                                                         3u)),
                                d_internal_math_big_neg_dbl(
                                    d_internal_math_big_scale_dbl(along, 1))),
                            true)
                      : one;
    }

    return;
}

// d_internal_quaternion_big_dot_dbl
//   _a _b + _c _d, a 0 with the sign IEEE's arithmetic gives one, each zero among
// the four having its own: -0 where both products are -0.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_quaternion_big_dot_dbl(
    struct dj_internal_math_big_dbl _a,
    struct dj_internal_math_big_dbl _b,
    struct dj_internal_math_big_dbl _c,
    struct dj_internal_math_big_dbl _d
)
{
    const struct dj_internal_math_big_dbl p =
        d_internal_math_big_mul_dbl(_a, _b);
    const struct dj_internal_math_big_dbl q =
        d_internal_math_big_mul_dbl(_c, _d);
    struct dj_internal_math_big_dbl result = d_internal_math_big_add_dbl(p, q);

    if (d_internal_math_big_is_zero_dbl(result))
    {
        result.negative = ( (d_internal_math_big_is_zero_dbl(p)) &&
                            (_a.negative != _b.negative)         &&
                            (_c.negative != _d.negative) );
    }

    return result;
}

// d_internal_quaternion_big_whole_ldbl
//   _out = q^_n, q = w + v by _q's four numbers and _square = |v|^2, _n not 0: q^k
// = a + b v, (a + b v)(c + d v) = (a c - b d |v|^2) + (a d + b c) v, by repeated
// squaring from _n's first bit, no root taken, so that what is exact in 256 bits
// stays so, a zero of the formula's sign; and (a - b v) / (a^2 + b^2 |v|^2) for an
// _n < 0.
D_MATH_FN_COLD void
d_internal_quaternion_big_whole_ldbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _q,
    struct dj_internal_math_big_dbl        _square,
    long                                   _n
)
{
    const struct dj_internal_math_big_dbl minus =
        d_internal_math_big_neg_dbl(_square);
    const long                      count = (_n < 0l) ? -_n : _n;
    struct dj_internal_math_big_dbl a     = _q[3];
    struct dj_internal_math_big_dbl b     = d_internal_math_big_one_dbl();
    long                            bit   = 1l;
    size_t                          i     = 0u;

    while (bit <= (count / 2l))
    {
        bit *= 2l;
    }

    for (bit /= 2l; bit > 0l; bit /= 2l)
    {
        int pass = 0;

        // squared, and where the bit is set times q
        for (pass = 0; pass < ((((count / bit) % 2l) != 0l) ? 2 : 1); ++pass)
        {
            const struct dj_internal_math_big_dbl c =
                (pass == 0) ? a : _q[3];
            const struct dj_internal_math_big_dbl d =
                (pass == 0) ? b : d_internal_math_big_one_dbl();
            struct dj_internal_math_big_dbl bd =
                d_internal_math_big_mul_dbl(b, d);

            // a zero's sign
            bd.negative = (b.negative != d.negative);

            {
                const struct dj_internal_math_big_dbl re =
                    d_internal_quaternion_big_dot_dbl(a, c, bd, minus);

                b = d_internal_quaternion_big_dot_dbl(a, d, b, c);
                a = re;
            }
        }
    }

    // the inverse's
    if (_n < 0l)
    {
        const struct dj_internal_math_big_dbl n = d_internal_math_big_dot_dbl(
            a, a, d_internal_math_big_mul_dbl(b, b), _square);

        a          = d_internal_math_big_is_zero_dbl(a)
                         ? a : d_internal_math_big_div_dbl(a, n);
        b          = d_internal_math_big_is_zero_dbl(b)
                         ? b : d_internal_math_big_div_dbl(b, n);
        b.negative = (!b.negative);
    }

    for (i = 0u; i < 3u; ++i)
    {
        _out[i]          = d_internal_math_big_mul_dbl(b, _q[i]);
        _out[i].negative = (b.negative != _q[i].negative);
    }

    _out[3] = a;

    return;
}

// d_internal_quaternion_big_more_dbl
//   |q|^2 less twice w^2, |v|^2 - w^2, or less _one, exactly summed, _q the four
// numbers of q = w + v.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_quaternion_big_more_dbl(
    const struct dj_internal_math_big_dbl* _q,
    bool                                   _one
)
{
    struct dj_internal_math_big_terms_dbl sum =
        d_internal_math_big_no_terms_dbl();
    size_t i = 0u;

    for (i = 0u; i < 4u; ++i)
    {
        const struct dj_internal_math_big_dbl t =
            d_internal_math_big_mul_dbl(_q[i], _q[i]);

        d_internal_math_big_put_dbl(
            &sum, ( (i == 3u) &&
                    (!_one) ) ? d_internal_math_big_neg_dbl(t) : t);
    }

    if (_one)
    {
        d_internal_math_big_put_dbl(
            &sum, d_internal_math_big_neg_dbl(d_internal_math_big_one_dbl()));
    }

    return d_internal_math_big_total_dbl(sum);
}

// d_internal_quaternion_big_log_abs_dbl
//   log |q|, _q its four numbers, not all 0: half the logarithm of |q|^2, or of 1
// and |q|^2 - 1, summed exactly, where that is small.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_quaternion_big_log_abs_dbl(
    const struct dj_internal_math_big_dbl* _q
)
{
    const struct dj_internal_math_big_dbl more =
        d_internal_quaternion_big_more_dbl(_q, true);

    return d_internal_math_big_scale_dbl(
        (more.exponent < 0)
            ? d_internal_math_big_log1p_dbl(more)
            : d_internal_math_big_log_dbl(
                  d_internal_quaternion_big_square_dbl(_q, 4u)), -1);
}

// d_internal_quaternion_big_pow_raw_ldbl
//   _out = q^_p, _q q's four numbers, v not 0, _p finite: 1 for 0, a whole
// power by repeated squaring, but where |v| and |w| are so near one another that
// the products would cancel, and otherwise |q|^p (cos + u sin)(p arg q), q's
// angle in units that a multiple of pi/6 or of pi/4 is exactly.
D_MATH_FN_COLD void
d_internal_quaternion_big_pow_raw_ldbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _q,
    long double                            _p
)
{
    const struct dj_internal_math_big_dbl yy =
        d_internal_quaternion_big_square_dbl(_q, 3u);
    const struct dj_internal_math_big_dbl xx =
        d_internal_math_big_mul_dbl(_q[3], _q[3]);
    const struct dj_internal_math_big_dbl more =
        d_internal_quaternion_big_more_dbl(_q, false);
    int    reach = 0;
    size_t i     = 0u;

    // q^0 is 1
    if (_p == 0.0L)
    {
        for (i = 0u; i < 4u; ++i)
        {
            _out[i] = d_internal_math_big_of_ldbl((i == 3u) ? 1.0L : 0.0L);
        }

        return;
    }

    // the furthest of the parts' exponents from 0
    for (i = 0u; i < 4u; ++i)
    {
        const int e = (_q[i].exponent < 0) ? -_q[i].exponent : _q[i].exponent;

        reach = (e > reach) ? e : reach;
    }

    // whole, and nowhere past 2^(2^28) either way
    if ( (_p >= -1073741824.0L)                      &&
         (_p <= 1073741824.0L)                       &&
         (d_internal_math_floor_pure_ldbl(_p) == _p) &&
         ( (d_internal_complex_abs_ldbl(_p) * (long double)(reach + 1)) <
           268435456.0L )                            &&
         ( (d_internal_math_big_is_zero_dbl(more)) ||
           (d_internal_math_big_is_zero_dbl(xx))   ||
           (more.exponent > (xx.exponent - 64)) ) )
    {
        d_internal_quaternion_big_whole_ldbl(_out, _q, yy, (long)_p);

        return;
    }

    {
        const struct dj_internal_math_big_dbl p =
            d_internal_math_big_of_ldbl(_p);
        const struct dj_internal_math_big_two_dbl w =
            d_internal_quaternion_big_turned_dbl(
                d_internal_quaternion_big_angle_of_dbl(yy, xx, more,
                                                       _q[3].negative), p);
        struct dj_internal_math_big_dbl t = d_internal_math_big_mul_dbl(
            p, d_internal_quaternion_big_log_abs_dbl(_q));
        struct dj_internal_math_big_dbl u[3] = { _q[0], _q[1], _q[2] };

        t = d_internal_math_big_exp_far_dbl(t);
        d_internal_quaternion_big_unit_dbl(u, u, 3u);

        for (i = 0u; i < 3u; ++i)
        {
            _out[i]          = d_internal_math_big_mul_dbl(
                d_internal_math_big_mul_dbl(t, w.part[1]), u[i]);
            _out[i].negative = (w.part[1].negative != _q[i].negative);
        }

        _out[3] = d_internal_math_big_mul_dbl(t, w.part[0]);
    }

    return;
}

// d_internal_quaternion_big_pow_ldbl
//   the one above, and where |v| or |w| is below 2^-100 of the other each part on
// the side of its second term, as a complex number's (complex/complex_big.h);
// but v's beside a negative w to half an odd number, whose first term is v / |v|,
// only where that is one of the axes.
D_MATH_FN_COLD void
d_internal_quaternion_big_pow_ldbl(
    struct dj_internal_math_big_dbl*       _out,
    const struct dj_internal_math_big_dbl* _q,
    long double                            _p
)
{
    const struct dj_internal_math_big_dbl yy =
        d_internal_quaternion_big_square_dbl(_q, 3u);
    const struct dj_internal_math_big_dbl xx =
        d_internal_math_big_mul_dbl(_q[3], _q[3]);
    const bool steep = d_internal_math_big_less_dbl(xx, yy);
    const int  odd   =
        d_internal_complex_big_power_odd_ldbl(_p, steep, _q[3].negative);
    int    parts = 0;
    size_t i     = 0u;

    d_internal_quaternion_big_pow_raw_ldbl(_out, _q, _p);

    if ( (odd < 0)                                                      ||
         (d_internal_math_big_is_zero_dbl(steep ? xx : yy))             ||
         (!d_internal_math_big_less_dbl(
               d_internal_math_big_scale_dbl(steep ? xx : yy, 200),
               steep ? yy : xx)) )
    {
        return;
    }

    for (i = 0u; i < 3u; ++i)
    {
        parts += d_internal_math_big_is_zero_dbl(_q[i]) ? 0 : 1;
    }

    {
        const int first  = d_internal_complex_big_power_side_ldbl(_p, false);
        const int second = d_internal_complex_big_power_side_ldbl(_p, true);
        const int along  = (odd == 0)
                               ? second
                               : ( ( (steep) ||
                                     (parts == 1) ) ? first : 0 );

        for (i = 0u; i < 3u; ++i)
        {
            _out[i] = d_internal_math_big_beside_dbl(_out[i], along);
        }

        _out[3] = d_internal_math_big_beside_dbl(
            _out[3], (odd == 0) ? first : second);
    }

    return;
}

// d_internal_quaternion_big_plane_ldbl
//   _out = the exponential, the logarithm or the square root, by _which, of q,
// _q its four parts, v not 0: e^w (cos |v| + v / |v| sin |v|), log |q| + v / |v|
// arg q, and t + v / 2t or |v| / 2t + v / |v| t, t = sqrt((|w| + |q|) / 2). Where
// a part is infinite, the logarithm's angle alone, by the infinities.
D_MATH_FN_COLD void
d_internal_quaternion_big_plane_ldbl(
    struct dj_internal_math_big_dbl* _out,
    enum dj_internal_quaternion_big  _which,
    const long double*               _q
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    const struct dj_internal_math_big_dbl one  = d_internal_math_big_one_dbl();
    // q, v / |v|, along the infinities where there are any, and w so
    struct dj_internal_math_big_dbl q[4] = { zero, zero, zero, zero };
    struct dj_internal_math_big_dbl u[3] = { zero, zero, zero };
    struct dj_internal_math_big_dbl w[1] = { zero };
    size_t i = 0u;

    d_internal_quaternion_big_of_ldbl(u, _q, 3u);
    d_internal_quaternion_big_of_ldbl(w, &_q[3], 1u);

    // an infinity: its direction's angle, and no finite logarithm
    if (!d_internal_quaternion_finite_ldbl(_q, 4u))
    {
        const bool far_v = d_internal_quaternion_has_inf_ldbl(_q, 3u);
        const bool far_w = d_internal_complex_is_inf_ldbl(_q[3]);

        d_internal_quaternion_big_unit_dbl(u, u, 3u);

        {
            const struct dj_internal_math_big_dbl angle =
                d_internal_quaternion_big_radians_dbl(
                    d_internal_quaternion_big_angle_of_dbl(
                        far_v ? one : zero, far_w ? one : zero,
                        (far_v && far_w) ? zero : one, w[0].negative));

            for (i = 0u; i < 3u; ++i)
            {
                _out[i] = d_internal_math_big_mul_dbl(u[i], angle);
            }
        }

        _out[3] = zero;

        return;
    }

    q[0] = u[0];
    q[1] = u[1];
    q[2] = u[2];
    q[3] = w[0];

    {
        const struct dj_internal_math_big_dbl yy =
            d_internal_quaternion_big_square_dbl(q, 3u);
        const struct dj_internal_math_big_dbl xx =
            d_internal_math_big_mul_dbl(q[3], q[3]);

        d_internal_quaternion_big_unit_dbl(u, u, 3u);

        if (_which == D_INTERNAL_QUATERNION_BIG_EXP)
        {
            const struct dj_internal_math_big_two_dbl c =
                d_internal_math_big_sin_cos_dbl(
                    d_internal_math_big_sqrt_dbl(yy));
            const struct dj_internal_math_big_dbl e =
                d_internal_math_big_exp_far_dbl(q[3]);

            for (i = 0u; i < 3u; ++i)
            {
                _out[i] = d_internal_math_big_mul_dbl(
                    d_internal_math_big_mul_dbl(e, c.part[0]), u[i]);
            }

            _out[3] = d_internal_math_big_mul_dbl(e, c.part[1]);
        }
        else if (_which == D_INTERNAL_QUATERNION_BIG_LOG)
        {
            const struct dj_internal_math_big_dbl angle =
                d_internal_quaternion_big_radians_dbl(
                    d_internal_quaternion_big_angle_of_dbl(
                        yy, xx, d_internal_quaternion_big_more_dbl(q, false),
                        q[3].negative));

            // of a tiny angle v / w, all but
            const bool tiny = ( (!q[3].negative) &&
                                (angle.exponent < -100) );

            for (i = 0u; i < 3u; ++i)
            {
                _out[i] = tiny ? d_internal_math_big_below_dbl(
                                     d_internal_math_big_div_dbl(q[i], q[3]),
                                     true)
                               : d_internal_math_big_mul_dbl(u[i], angle);
            }

            _out[3] = d_internal_quaternion_big_log_abs_dbl(q);
        }
        else
        {
            struct dj_internal_math_big_dbl size = q[3];

            size.negative = false;

            {
                const struct dj_internal_math_big_dbl t =
                    d_internal_math_big_sqrt_dbl(d_internal_math_big_scale_dbl(
                        d_internal_math_big_add_dbl(
                            size, d_internal_math_big_sqrt_dbl(
                                      d_internal_math_big_add_dbl(xx, yy))),
                        -1));
                const struct dj_internal_math_big_dbl twice =
                    d_internal_math_big_scale_dbl(t, 1);
                // over 2 sqrt |w|, less (|v| / w)^2 / 8 of itself, all but
                const bool tiny = d_internal_math_big_less_dbl(
                    d_internal_math_big_scale_dbl(yy, 200), xx);

                for (i = 0u; i < 3u; ++i)
                {
                    _out[i] =
                        q[3].negative
                            ? d_internal_math_big_mul_dbl(u[i], t)
                            : (d_internal_math_big_is_zero_dbl(q[i])
                                   ? q[i]
                                   : d_internal_math_big_below_dbl(
                                         d_internal_math_big_div_dbl(q[i],
                                                                     twice),
                                         tiny));
                }

                _out[3] = q[3].negative
                              ? d_internal_math_big_below_dbl(
                                    d_internal_math_big_div_dbl(
                                        d_internal_math_big_sqrt_dbl(yy),
                                        twice), tiny)
                              : t;
            }
        }
    }

    return;
}

// d_internal_quaternion_big_value_ldbl
//   _out = the parts of the function _which, one of the roots or of those that
// take an elementary function, of _a, _b and _t: of _b its norm, one part, its
// direction and the quaternion of the matrix; from the vector _a to _b; about the
// axis _a by the angle _t; from _a to _b by _t; and of _b, and _b to the power _t.
D_MATH_FN_COLD void
d_internal_quaternion_big_value_ldbl(
    struct dj_internal_math_big_dbl* _out,
    enum dj_internal_quaternion_big  _which,
    const long double*               _a,
    const long double*               _b,
    long double                      _t
)
{
    const struct dj_internal_math_big_dbl zero = { { 0 }, 0, false };
    const struct dj_internal_math_big_dbl t = d_internal_math_big_of_ldbl(
        (_which == D_INTERNAL_QUATERNION_BIG_POW) ? 0.0L : _t);
    struct dj_internal_math_big_dbl a[4] = { zero, zero, zero, zero };
    struct dj_internal_math_big_dbl b[4] = { zero, zero, zero, zero };
    size_t i = 0u;

    switch (_which)
    {
        case D_INTERNAL_QUATERNION_BIG_NORM:
        case D_INTERNAL_QUATERNION_BIG_NORMALIZE:
            d_internal_quaternion_big_of_ldbl(b, _b, 4u);

            if (_which == D_INTERNAL_QUATERNION_BIG_NORM)
            {
                _out[0] = d_internal_math_big_sqrt_dbl(
                    d_internal_quaternion_big_square_dbl(b, 4u));
            }
            else
            {
                d_internal_quaternion_big_unit_dbl(_out, b, 4u);
            }

            return;

        case D_INTERNAL_QUATERNION_BIG_FROM_MATRIX3:
        {
            const size_t k = d_internal_quaternion_matrix3_largest_ldbl(_b);
            // the root of the candidate, twice the part
            const struct dj_internal_math_big_dbl s =
                d_internal_math_big_sqrt_dbl(d_internal_math_big_total_dbl(
                    d_internal_quaternion_big_candidate_ldbl(_b, k)));

            for (i = 0u; i < 4u; ++i)
            {
                const struct dj_internal_math_big_dbl sum =
                    (i == k)
                        ? s
                        : d_internal_math_big_add_dbl(
                              d_internal_math_big_of_ldbl(
                                  d_internal_quaternion_big_off_ldbl(
                                      _b, k, i, false)),
                              d_internal_math_big_of_ldbl(
                                  d_internal_quaternion_big_off_ldbl(
                                      _b, k, i, true)));

                _out[i] = d_internal_math_big_scale_dbl(
                    ( (i == k) ||
                      (d_internal_math_big_is_zero_dbl(sum)) )
                        ? sum : d_internal_math_big_div_dbl(sum, s), -1);
            }

            // q or -q: the one with w >= 0, w last
            for (i = 0u; ( (_out[3].negative) &&
                           (i < 4u) ); ++i)
            {
                _out[i] = d_internal_math_big_neg_dbl(_out[i]);
            }

            return;
        }

        case D_INTERNAL_QUATERNION_BIG_FROM_TWO_VECTORS:
            d_internal_quaternion_big_two_vectors_ldbl(_out, _a, _b);

            return;

        case D_INTERNAL_QUATERNION_BIG_FROM_AXIS:
        case D_INTERNAL_QUATERNION_BIG_FROM_UNIT_AXIS:
        {
            const struct dj_internal_math_big_two_dbl c =
                d_internal_math_big_sin_cos_dbl(
                    d_internal_math_big_scale_dbl(t, -1));

            d_internal_quaternion_big_of_ldbl(a, _a, 3u);

            if (_which == D_INTERNAL_QUATERNION_BIG_FROM_AXIS)
            {
                d_internal_quaternion_big_unit_dbl(a, a, 3u);
            }

            for (i = 0u; i < 3u; ++i)
            {
                _out[i] = d_internal_math_big_below_dbl(
                    d_internal_math_big_mul_dbl(a[i], c.part[0]),
                    (t.exponent < -99));
            }

            _out[3] = c.part[1];

            return;
        }

        case D_INTERNAL_QUATERNION_BIG_NLERP:
        case D_INTERNAL_QUATERNION_BIG_SLERP:
            d_internal_quaternion_big_of_ldbl(a, _a, 4u);
            d_internal_quaternion_big_of_ldbl(b, _b, 4u);

            // a zero's sign too
            for (i = 0u; i < 4u; ++i)
            {
                a[i].negative = d_internal_math_negative_ldbl(_a[i]);
                b[i].negative = d_internal_math_negative_ldbl(_b[i]);
            }

            d_internal_quaternion_big_flipped_dbl(b, a, b);

            if (_which == D_INTERNAL_QUATERNION_BIG_SLERP)
            {
                d_internal_quaternion_big_slerp_dbl(_out, a, b, t);
            }
            else
            {
                d_internal_quaternion_big_line_dbl(a, a, b, t);
                d_internal_quaternion_big_unit_dbl(_out, a, 4u);
            }

            return;

        case D_INTERNAL_QUATERNION_BIG_POW:
            d_internal_quaternion_big_of_ldbl(b, _b, 4u);

            // a zero's sign too
            for (i = 0u; i < 4u; ++i)
            {
                b[i].negative = d_internal_math_negative_ldbl(_b[i]);
            }

            d_internal_quaternion_big_pow_ldbl(_out, b, _t);

            return;

        default:
            break;
    }

    d_internal_quaternion_big_plane_ldbl(_out, _which, _b);

    return;
}
"""


# the operands of a function, from the type its kernel has them in
QUAT_BIG_ARGS = r"""// d_internal_quaternion_args_of_ldbl
//   _a and _b, the operands of _which, as long doubles, exactly: a matrix's 9
// parts, a vector's 3 or a quaternion's 4 each.
D_MATH_FN_COLD struct dj_internal_quaternion_big_args_ldbl
d_internal_quaternion_args_of_ldbl(
    enum dj_internal_quaternion_big _which,
    const long double*              _a,
    const long double*              _b
)
{
    const bool   vectors =
        ( (_which == D_INTERNAL_QUATERNION_BIG_FROM_TWO_VECTORS) ||
          (_which == D_INTERNAL_QUATERNION_BIG_FROM_AXIS)        ||
          (_which == D_INTERNAL_QUATERNION_BIG_FROM_UNIT_AXIS) );
    const size_t whole   =
        (_which == D_INTERNAL_QUATERNION_BIG_FROM_MATRIX3) ? 9u
                                                           : 4u;
    const size_t left    =
        ( (vectors) ||
          (_which == D_INTERNAL_QUATERNION_BIG_ROTATE) ) ? 3u
                                                         : whole;
    const size_t right   = vectors ? 3u : whole;
    struct dj_internal_quaternion_big_args_ldbl result = {
        { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L },
        { 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L, 0.0L } };
    size_t       i       = 0u;

    for (i = 0u; i < left; ++i)
    {
        result.a[i] = _a[i];
    }

    for (i = 0u; i < right; ++i)
    {
        result.b[i] = _b[i];
    }

    return result;
}

"""
