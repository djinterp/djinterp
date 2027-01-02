"""gen_c_math.complex_big - complex_number.h's section 2.4 (chunk 113): each
complex function in big_functions.h's 256 bits, by which a part is settled that
its pair of long doubles leaves too near the middle between two values (S816)."""


CPLX_BIG = r"""// @SECTION@.4    The functions in 256 bits
//------------------------------------------------------------------------------
// Each of section 4's functions again, on precision/big_functions.h's numbers:
// what settles a part that its pair of long doubles leaves too near the middle
// between two values of its family (S816). The formulas are those that no
// cancellation touches, or that sum exactly what cancels: Kahan's for the
// inverse functions, tan z's over cos^2 x + sinh^2 y, and |z|^2 - 1 term by
// term. Each part is within 2^-230 of itself, or of a power 2^-250 |w log z|; and
// where a first term that may be a midpoint is all but the whole, on the side of
// the next one (beside, big_functions.h). A part that is 0, infinite or NaN, and
// the sign of one at a branch cut, are the pairs' (section 3.1).

// d_internal_complex_big_of_ldbl
//   _x + _y i, exactly.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_of_ldbl(
    long double _x,
    long double _y
)
{
    struct dj_internal_math_big_two_dbl result = { { { { 0 }, 0, false },
                                                     { { 0 }, 0, false } } };

    result.part[0] = d_internal_math_big_of_ldbl(_x);
    result.part[1] = d_internal_math_big_of_ldbl(_y);

    return result;
}

// d_internal_complex_big_turned_dbl
//   i _z, or -i _z where _back.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_turned_dbl(
    struct dj_internal_math_big_two_dbl _z,
    bool                                _back
)
{
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = _back ? _z.part[1]
                           : d_internal_math_big_neg_dbl(_z.part[1]);
    result.part[1] = _back ? d_internal_math_big_neg_dbl(_z.part[0])
                           : _z.part[0];

    return result;
}

// d_internal_complex_big_mul_dbl
//   _z _w.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_mul_dbl(
    struct dj_internal_math_big_two_dbl _z,
    struct dj_internal_math_big_two_dbl _w
)
{
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = d_internal_math_big_dot_dbl(
        _z.part[0], _w.part[0], d_internal_math_big_neg_dbl(_z.part[1]),
        _w.part[1]);
    result.part[1] = d_internal_math_big_dot_dbl(
        _z.part[0], _w.part[1], _z.part[1], _w.part[0]);

    return result;
}

// d_internal_complex_big_div_dbl
//   _z / _w, _w not 0.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_div_dbl(
    struct dj_internal_math_big_two_dbl _z,
    struct dj_internal_math_big_two_dbl _w
)
{
    const struct dj_internal_math_big_dbl n = d_internal_math_big_dot_dbl(
        _w.part[0], _w.part[0], _w.part[1], _w.part[1]);
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = d_internal_math_big_div_dbl(
        d_internal_math_big_dot_dbl(_z.part[0], _w.part[0], _z.part[1],
                                       _w.part[1]), n);
    result.part[1] = d_internal_math_big_div_dbl(
        d_internal_math_big_dot_dbl(
            _z.part[1], _w.part[0], d_internal_math_big_neg_dbl(_z.part[0]),
            _w.part[1]), n);

    return result;
}

// d_internal_complex_big_abs_dbl
//   |_z|.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_complex_big_abs_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    return d_internal_math_big_sqrt_dbl(d_internal_math_big_dot_dbl(
        _z.part[0], _z.part[0], _z.part[1], _z.part[1]));
}

// d_internal_complex_big_sqrt_dbl
//   the principal square root of _z: t = sqrt((|z| + |x|) / 2) and |y| / 2t,
// the first the real part where x >= 0; y's sign the imaginary part's, a 0's
// taken as from above. The second is |y| / (2 sqrt |x|) less (y / x)^2 / 8 of
// itself where y is the little one, and so nearer 0 than a midpoint that lies on
// (big_below, big_functions.h).
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_sqrt_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const bool left  = _z.part[0].negative;
    const bool below = _z.part[1].negative;
    struct dj_internal_math_big_dbl x = _z.part[0];
    struct dj_internal_math_big_dbl y = _z.part[1];
    struct dj_internal_math_big_two_dbl result = _z;

    x.negative = false;
    y.negative = false;

    {
        const struct dj_internal_math_big_dbl t =
            d_internal_math_big_sqrt_dbl(d_internal_math_big_scale_dbl(
                d_internal_math_big_add_dbl(d_internal_complex_big_abs_dbl(_z),
                                            x), -1));
        const struct dj_internal_math_big_dbl u =
            d_internal_math_big_is_zero_dbl(t)
                ? t
                : d_internal_math_big_below_dbl(
                      d_internal_math_big_div_dbl(
                          y, d_internal_math_big_scale_dbl(t, 1)),
                      d_internal_math_big_less_dbl(
                          d_internal_math_big_scale_dbl(y, 100), x));

        result.part[0] = left ? u : t;
        result.part[1] = left ? t : u;
    }

    if (below)
    {
        result.part[1] = d_internal_math_big_neg_dbl(result.part[1]);
    }

    return result;
}

// d_internal_complex_big_exp_dbl
//   e^_z.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_exp_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const struct dj_internal_math_big_dbl e =
        d_internal_math_big_exp_dbl(_z.part[0]);
    const struct dj_internal_math_big_two_dbl w =
        d_internal_math_big_sin_cos_dbl(_z.part[1]);
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = d_internal_math_big_mul_dbl(e, w.part[1]);
    result.part[1] = d_internal_math_big_mul_dbl(e, w.part[0]);

    return result;
}

// d_internal_complex_big_log_cos_dbl
//   log cos _y + _y^2 / 2 for |_y| < 2^-20, _s its sine: y^2 / 2 taken out of
// -log(1 - s^2) / 2 = s^2 / 2 + s^4 / 4 + s^6 / 6 + ..., exactly, as (y - s)(y +
// s) / 2, y - s = y^3 / 6 (1 - y^2 / 20 (1 - y^2 / 42 (...))).
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_complex_big_log_cos_dbl(
    struct dj_internal_math_big_dbl _y,
    struct dj_internal_math_big_dbl _s
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl yy =
        d_internal_math_big_mul_dbl(_y, _y);
    const struct dj_internal_math_big_dbl ss =
        d_internal_math_big_mul_dbl(_s, _s);
    struct dj_internal_math_big_dbl less = one;
    struct dj_internal_math_big_dbl sum  = d_internal_math_big_div_small_dbl(
        one, 18ul);
    int k = 0;

    for (k = 8; k >= 2; --k)
    {
        less = d_internal_math_big_sub_dbl(
            one, d_internal_math_big_div_small_dbl(
                     d_internal_math_big_mul_dbl(yy, less),
                     (unsigned long)((2 * k) * ((2 * k) + 1))));
        sum  = d_internal_math_big_add_dbl(
            d_internal_math_big_div_small_dbl(one, (unsigned long)(2 * k)),
            d_internal_math_big_mul_dbl(ss, sum));
    }

    // (y - s)(y + s) / 2 - s^4 (1/4 + s^2 (1/6 + ...))
    return d_internal_math_big_sub_dbl(
        d_internal_math_big_scale_dbl(
            d_internal_math_big_mul_dbl(
                d_internal_math_big_div_small_dbl(
                    d_internal_math_big_mul_dbl(
                        d_internal_math_big_mul_dbl(yy, _y), less), 6ul),
                d_internal_math_big_add_dbl(_y, _s)), -1),
        d_internal_math_big_mul_dbl(d_internal_math_big_mul_dbl(ss, ss), sum));
}

// d_internal_complex_big_expm1_dbl
//   e^_z - 1: the imaginary part e^x sin y, and the real one (e^x - 1) cos y - 2
// sin^2(y / 2); where |y| < 2^-20, where x and y^2 / 2 may cancel without a
// bound, e^t - 1 of t = x + log cos y = (x - y^2 / 2) + (log cos y + y^2 / 2),
// the first difference exact where it cancels, and where that is all but the
// whole on the side of what follows, (x^2 - x y^2 + y^4 / 12) / 2.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_expm1_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const struct dj_internal_math_big_dbl y = _z.part[1];
    const struct dj_internal_math_big_two_dbl w =
        d_internal_math_big_sin_cos_dbl(y);
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[1] = d_internal_math_big_mul_dbl(
        d_internal_math_big_exp_dbl(_z.part[0]), w.part[0]);

    if (y.exponent < -19)
    {
        const struct dj_internal_math_big_dbl x  = _z.part[0];
        const struct dj_internal_math_big_dbl yy =
            d_internal_math_big_mul_dbl(y, y);
        const struct dj_internal_math_big_dbl lead =
            d_internal_math_big_sub_dbl(x,
                                        d_internal_math_big_scale_dbl(yy, -1));
        struct dj_internal_math_big_terms_dbl rest =
            d_internal_math_big_no_terms_dbl();

        result.part[0] = d_internal_math_big_expm1_dbl(
            d_internal_math_big_add_dbl(
                lead, d_internal_complex_big_log_cos_dbl(y, w.part[0])));

        // what the first difference leaves, and the terms after it
        d_internal_math_big_put_dbl(&rest, x);
        d_internal_math_big_put_dbl(
            &rest, d_internal_math_big_neg_dbl(
                       d_internal_math_big_scale_dbl(yy, -1)));
        d_internal_math_big_put_dbl(&rest, d_internal_math_big_neg_dbl(lead));

        {
            const struct dj_internal_math_big_dbl tail =
                d_internal_math_big_add_dbl(
                    d_internal_math_big_total_dbl(rest),
                    d_internal_math_big_scale_dbl(
                        d_internal_math_big_add_dbl(
                            d_internal_math_big_mul_dbl(
                                x, d_internal_math_big_sub_dbl(x, yy)),
                            d_internal_math_big_div_small_dbl(
                                d_internal_math_big_mul_dbl(yy, yy), 12ul)),
                        -1));

            if (tail.exponent < (lead.exponent - 100))
            {
                result.part[0] = d_internal_math_big_beside_dbl(
                    result.part[0], d_internal_math_big_side_dbl(lead, tail));
            }
        }

        return result;
    }

    {
        const struct dj_internal_math_big_dbl h =
            d_internal_math_big_sin_cos_dbl(
                d_internal_math_big_scale_dbl(y, -1)).part[0];

        result.part[0] = d_internal_math_big_sub_dbl(
            d_internal_math_big_mul_dbl(
                d_internal_math_big_expm1_dbl(_z.part[0]), w.part[1]),
            d_internal_math_big_scale_dbl(d_internal_math_big_mul_dbl(h, h),
                                          1));
    }

    return result;
}

// d_internal_complex_big_sin_dbl
//   sin _z = sin x cosh y + i cos x sinh y, or cos _z = cos x cosh y - i sin x
// sinh y where _cosine; of a tiny _z that is -x y less (x^2 - y^2) / 6 of itself.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_sin_dbl(
    struct dj_internal_math_big_two_dbl _z,
    bool                                _cosine
)
{
    const struct dj_internal_math_big_two_dbl w =
        d_internal_math_big_sin_cos_dbl(_z.part[0]);
    const struct dj_internal_math_big_two_dbl h =
        d_internal_math_big_sinh_cosh_dbl(_z.part[1]);
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = d_internal_math_big_mul_dbl(w.part[_cosine ? 1 : 0],
                                                 h.part[1]);
    result.part[1] = d_internal_math_big_mul_dbl(w.part[_cosine ? 0 : 1],
                                                 h.part[0]);

    if (_cosine)
    {
        const bool tiny = ( (_z.part[0].exponent < -100)                  &&
                            (_z.part[1].exponent < -100)                  &&
                            (!d_internal_math_big_is_zero_dbl(_z.part[0])) &&
                            (!d_internal_math_big_is_zero_dbl(_z.part[1])) );
        struct dj_internal_math_big_dbl x = _z.part[0];
        struct dj_internal_math_big_dbl y = _z.part[1];

        x.negative     = false;
        y.negative     = false;
        result.part[1] = d_internal_math_big_beside_dbl(
            d_internal_math_big_neg_dbl(result.part[1]),
            tiny ? (d_internal_math_big_less_dbl(x, y) ? 1 : -1) : 0);
    }

    return result;
}

// d_internal_complex_big_tan_dbl
//   tan _z = (sin x cos x + i sinh y cosh y) / (cos^2 x + sinh^2 y).
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_tan_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const struct dj_internal_math_big_two_dbl w =
        d_internal_math_big_sin_cos_dbl(_z.part[0]);
    const struct dj_internal_math_big_two_dbl h =
        d_internal_math_big_sinh_cosh_dbl(_z.part[1]);
    const struct dj_internal_math_big_dbl n = d_internal_math_big_dot_dbl(
        w.part[1], w.part[1], h.part[0], h.part[0]);
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = d_internal_math_big_div_dbl(
        d_internal_math_big_mul_dbl(w.part[0], w.part[1]), n);
    result.part[1] = d_internal_math_big_div_dbl(
        d_internal_math_big_mul_dbl(h.part[0], h.part[1]), n);

    return result;
}

// d_internal_complex_big_log_dbl
//   log _z, or log(1 + _z) where _one, neither argument 0, _z's parts long
// doubles: half the logarithm of 1 and t = |z|^2 - 1, or 2x + x^2 + y^2, summed
// exactly, where that is small; and where it is tiny, t / 2 on the side of what
// its 256 bits leave and of -t^2 / 4.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_log_dbl(
    struct dj_internal_math_big_two_dbl _z,
    bool                                _one
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const struct dj_internal_math_big_dbl x =
        _one ? d_internal_math_big_add_dbl(one, _z.part[0]) : _z.part[0];
    struct dj_internal_math_big_terms_dbl sum =
        d_internal_math_big_no_terms_dbl();
    struct dj_internal_math_big_two_dbl result = _z;

    d_internal_math_big_put_dbl(
        &sum, _one ? d_internal_math_big_scale_dbl(_z.part[0], 1)
                   : d_internal_math_big_neg_dbl(one));
    d_internal_math_big_put_dbl(
        &sum, d_internal_math_big_mul_dbl(_z.part[0], _z.part[0]));
    d_internal_math_big_put_dbl(
        &sum, d_internal_math_big_mul_dbl(_z.part[1], _z.part[1]));

    {
        const struct dj_internal_math_big_dbl t =
            d_internal_math_big_total_dbl(sum);

        result.part[0] = d_internal_math_big_scale_dbl(
            (t.exponent < 0)
                ? d_internal_math_big_log1p_dbl(t)
                : d_internal_math_big_log_dbl(d_internal_math_big_dot_dbl(
                      x, x, _z.part[1], _z.part[1])), -1);

        if (t.exponent < -100)
        {
            d_internal_math_big_put_dbl(&sum, d_internal_math_big_neg_dbl(t));
            result.part[0] = d_internal_math_big_beside_dbl(
                result.part[0],
                d_internal_math_big_side_dbl(
                    t, d_internal_math_big_sub_dbl(
                           d_internal_math_big_total_dbl(sum),
                           d_internal_math_big_scale_dbl(
                               d_internal_math_big_mul_dbl(t, t), -1))));
        }
    }

    result.part[1] = d_internal_math_big_atan2_dbl(_z.part[1], x);
    result.part[1] = d_internal_math_big_below_dbl(
        result.part[1], (result.part[1].exponent < -100));

    return result;
}

// d_internal_complex_big_asin_dbl
//   asin _z, or acos _z where _cosine, by Kahan's formulas, of p = sqrt(1 - x +
// i y), the conjugate of sqrt(1 - z), and q = sqrt(1 + z): atan2(x, Re p* q) + i
// asinh(Im p q), and 2 atan2(Re p, Re q) - i asinh(Im p q). Both parts of p and
// of q have y's sign or none, so that no sum's terms cancel.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_asin_dbl(
    struct dj_internal_math_big_two_dbl _z,
    bool                                _cosine
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    struct dj_internal_math_big_two_dbl p = _z;
    struct dj_internal_math_big_two_dbl q = _z;
    struct dj_internal_math_big_two_dbl result = _z;

    p.part[0] = d_internal_math_big_sub_dbl(one, _z.part[0]);
    q.part[0] = d_internal_math_big_add_dbl(one, _z.part[0]);
    p         = d_internal_complex_big_sqrt_dbl(p);
    q         = d_internal_complex_big_sqrt_dbl(q);

    {
        // Im p q
        const struct dj_internal_math_big_dbl s =
            d_internal_math_big_dot_dbl(p.part[0], q.part[1],
                                           p.part[1], q.part[0]);

        result.part[1] = d_internal_math_big_asinh_dbl(
            _cosine ? d_internal_math_big_neg_dbl(s) : s);
    }

    result.part[0] = _cosine
        ? d_internal_math_big_scale_dbl(
              d_internal_math_big_atan2_dbl(p.part[0], q.part[0]), 1)
        : d_internal_math_big_atan2_dbl(
              _z.part[0], d_internal_math_big_dot_dbl(
                              p.part[0], q.part[0], p.part[1], q.part[1]));

    return result;
}

// d_internal_complex_big_acosh_dbl
//   acosh _z: of p = sqrt(z - 1) and q = sqrt(z + 1), asinh(Re p* q) + 2i
// atan2(Im p, Re q).
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_acosh_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    struct dj_internal_math_big_two_dbl p = _z;
    struct dj_internal_math_big_two_dbl q = _z;
    struct dj_internal_math_big_two_dbl result = _z;

    p.part[0] = d_internal_math_big_sub_dbl(_z.part[0], one);
    q.part[0] = d_internal_math_big_add_dbl(_z.part[0], one);
    p         = d_internal_complex_big_sqrt_dbl(p);
    q         = d_internal_complex_big_sqrt_dbl(q);

    result.part[0] = d_internal_math_big_asinh_dbl(
        d_internal_math_big_dot_dbl(p.part[0], q.part[0], p.part[1],
                                       q.part[1]));
    result.part[1] = d_internal_math_big_scale_dbl(
        d_internal_math_big_atan2_dbl(p.part[1], q.part[0]), 1);

    return result;
}

// d_internal_complex_big_atanh_dbl
//   atanh _z = log(1 + 4x / ((1 - x)^2 + y^2)) / 4 + i atan2(2y, (1 - x)(1 + x)
// - y^2) / 2, x >= 0, and odd. Of a tiny x the first is x / (1 + y^2), nearer 0
// where |y| is 1 or more, by x^2 (3 y^2 - 1) / (3 (1 + y^2)^2) of itself: a whole
// y alone can make that a midpoint.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_atanh_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const struct dj_internal_math_big_dbl one = d_internal_math_big_one_dbl();
    const bool negative = _z.part[0].negative;
    const struct dj_internal_math_big_dbl x =
        negative ? d_internal_math_big_neg_dbl(_z.part[0]) : _z.part[0];
    const struct dj_internal_math_big_dbl y =
        negative ? d_internal_math_big_neg_dbl(_z.part[1]) : _z.part[1];
    const struct dj_internal_math_big_dbl minus =
        d_internal_math_big_sub_dbl(one, x);
    struct dj_internal_math_big_two_dbl result = _z;

    result.part[0] = d_internal_math_big_below_dbl(
        d_internal_math_big_scale_dbl(
            d_internal_math_big_log1p_dbl(d_internal_math_big_div_dbl(
                d_internal_math_big_scale_dbl(x, 2),
                d_internal_math_big_dot_dbl(minus, minus, y, y))), -2),
        ( (x.exponent < -100) &&
          (!d_internal_math_big_less_dbl(d_internal_math_big_mul_dbl(y, y),
                                         one)) ));
    result.part[1] = d_internal_math_big_scale_dbl(
        d_internal_math_big_atan2_dbl(
            d_internal_math_big_scale_dbl(y, 1),
            d_internal_math_big_dot_dbl(
                minus, d_internal_math_big_add_dbl(one, x),
                d_internal_math_big_neg_dbl(y), y)), -1);

    if (negative)
    {
        result.part[0] = d_internal_math_big_neg_dbl(result.part[0]);
        result.part[1] = d_internal_math_big_neg_dbl(result.part[1]);
    }

    return result;
}

// d_internal_complex_pow_is_whole_ldbl
//   whether _z^_w is a whole power taken by repeated squaring: _w a whole
// number from -2^30 to 2^30 and _z finite and not 0.
D_MATH_FN_KERNEL bool
d_internal_complex_pow_is_whole_ldbl(
    struct dj_complex_ldbl _z,
    struct dj_complex_ldbl _w
)
{
    const long double a = _w.part[0];

    return ( (_w.part[1] == 0.0L)                          &&
             (a >= -1073741824.0L)                         &&
             (a <= 1073741824.0L)                          &&
             (d_internal_math_floor_pure_ldbl(a) == a)  &&
             (d_internal_complex_finite_ldbl(_z))          &&
             ( (_z.part[0] != 0.0L) ||
               (_z.part[1] != 0.0L) ) );
}

// d_internal_complex_big_power_dbl
//   _z^_n, _n > 0, by repeated squaring from _n's first bit: exact where the
// power has 256 bits or fewer.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_power_dbl(
    struct dj_internal_math_big_two_dbl _z,
    long                                _n
)
{
    struct dj_internal_math_big_two_dbl result = _z;
    long bit = 1l;

    while (bit <= (_n / 2l))
    {
        bit *= 2l;
    }

    for (bit /= 2l; bit > 0l; bit /= 2l)
    {
        result = d_internal_complex_big_mul_dbl(result, result);

        if (((_n / bit) % 2l) != 0l)
        {
            result = d_internal_complex_big_mul_dbl(result, _z);
        }
    }

    return result;
}

// d_internal_complex_big_quarters_dbl
//   cos + i sin of _t quarter turns and _a radians more, _t exact and at most 64
// either way.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_quarters_dbl(
    struct dj_internal_math_big_dbl _t,
    struct dj_internal_math_big_dbl _a
)
{
    const int near_t = d_internal_math_big_nearest_dbl(_t);
    const int n      = ((near_t % 4) + 4) % 4;
    const struct dj_internal_math_big_two_dbl w =
        d_internal_math_big_sin_cos_dbl(d_internal_math_big_add_dbl(
            d_internal_math_big_mul_dbl(
                d_internal_math_big_sub_dbl(
                    _t, d_internal_math_big_of_ldbl((long double)near_t)),
                d_internal_math_big_half_pi_dbl()), _a));
    struct dj_internal_math_big_two_dbl result = w;

    result.part[0] = w.part[1];
    result.part[1] = w.part[0];

    if (n >= 2)
    {
        result.part[0] = d_internal_math_big_neg_dbl(result.part[0]);
        result.part[1] = d_internal_math_big_neg_dbl(result.part[1]);
    }

    return ((n % 2) != 0) ? d_internal_complex_big_turned_dbl(result, false)
                          : result;
}

// dj_internal_complex_big_angle_dbl
//   struct: an angle as quarter turns, a multiple of 1/2, and radians more.
struct dj_internal_complex_big_angle_dbl
{
    struct dj_internal_math_big_dbl quarters;
    struct dj_internal_math_big_dbl rest;
};

// d_internal_complex_big_angle_of_dbl
//   the angle of _z, not 0, from the nearest of the axes and the diagonals: of
// |x| and |y|, m the larger and n the lesser, atan(n / m) from an axis where n <
// 3 m / 8, and otherwise atan((m - n) / (m + n)) from a diagonal; _below, or y < 0,
// its negative.
D_MATH_FN_COLD struct dj_internal_complex_big_angle_dbl
d_internal_complex_big_angle_of_dbl(
    struct dj_internal_math_big_two_dbl _z,
    bool                                _below
)
{
    const bool left  = _z.part[0].negative;
    const bool below = ( (_below) ||
                         (_z.part[1].negative) );
    struct dj_internal_math_big_dbl x = _z.part[0];
    struct dj_internal_math_big_dbl y = _z.part[1];
    struct dj_internal_complex_big_angle_dbl result = { { { 0 }, 0, false },
                                                        { { 0 }, 0, false } };

    x.negative = false;
    y.negative = false;

    {
        const bool steep = d_internal_math_big_less_dbl(x, y);
        const struct dj_internal_math_big_dbl m = steep ? y : x;
        const struct dj_internal_math_big_dbl n = steep ? x : y;
        const bool diagonal = d_internal_math_big_less_dbl(
            d_internal_math_big_mul_dbl(d_internal_math_big_of_ldbl(0.375L), m),
            n);
        const struct dj_internal_math_big_dbl d =
            diagonal ? d_internal_math_big_atan2_dbl(
                           d_internal_math_big_sub_dbl(m, n),
                           d_internal_math_big_add_dbl(m, n))
                     : d_internal_math_big_atan2_dbl(n, m);
        // in the first quadrant from its own axis: n / m on, or a diagonal less;
        // from the other axis back; and the second quadrant's from pi back
        const bool back = (steep != diagonal) != left;
        const long double q =
            left ? (diagonal ? 1.5L : (steep ? 1.0L : 2.0L))
                 : (diagonal ? 0.5L : (steep ? 1.0L : 0.0L));

        result.quarters = d_internal_math_big_of_ldbl(below ? -q : q);
        result.rest     = (back != below) ? d_internal_math_big_neg_dbl(d) : d;
    }

    return result;
}

// d_internal_complex_big_power_side_ldbl
//   the side that the next term of (1 + i r)^_a lies on of its first, r below
// 2^-100: of the real part, 1 - a (a - 1) r^2 / 2, or _second the imaginary one,
// a r (1 - (a - 1)(a - 2) r^2 / 6).
D_MATH_FN_COLD int
d_internal_complex_big_power_side_ldbl(
    long double _a,
    bool        _second
)
{
    const long double other = _second ? 2.0L : 0.0L;

    // a product of two differences, whose signs alone count
    return ( (_a == 1.0L) ||
             (_a == other) )
               ? 0
               : (((_a > 1.0L) == (_a > other)) ? -1 : 1);
}

// d_internal_complex_big_power_odd_ldbl
//   for a base within 2^-100 of an axis, the imaginary one where _steep and
// otherwise the real, its negative half where _left: 0 where _a times its quarter
// turns is an even number, so that the power's parts are as those above, 1 where
// it is odd and they change places, and -1 where it is none and they mix.
D_MATH_FN_COLD int
d_internal_complex_big_power_odd_ldbl(
    long double _a,
    bool        _steep,
    bool        _left
)
{
    // less a multiple of 16, exactly
    const long double a = _a -
        (16.0L * d_internal_math_big_whole_ldbl(_a / 16.0L));
    const long double q = _steep ? a : (_left ? (2.0L * a) : 0.0L);
    const long double n = d_internal_math_big_whole_ldbl(q);

    if (n != q)
    {
        return -1;
    }

    return ((2.0L * d_internal_math_big_whole_ldbl(n / 2.0L)) == n) ? 0 : 1;
}

// d_internal_complex_big_reach_dbl
//   the larger of the magnitudes of _z's parts' exponents, 0 for a part that is
// 0.
D_MATH_FN_COLD int
d_internal_complex_big_reach_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const int a = d_internal_math_big_is_zero_dbl(_z.part[0])
                      ? 0 : _z.part[0].exponent;
    const int b = d_internal_math_big_is_zero_dbl(_z.part[1])
                      ? 0 : _z.part[1].exponent;
    const int m = (a < 0) ? -a : a;
    const int n = (b < 0) ? -b : b;

    return (m > n) ? m : n;
}

// d_internal_complex_big_pow_raw_ldbl
//   _z^_w, both finite and _z not 0: a whole power by repeated squaring, and
// otherwise exp(w log z), Re w's part of the angle in quarter turns from the
// axis nearest _z and what is left, so that a part near 0 keeps its bits.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_pow_raw_ldbl(
    struct dj_complex_ldbl _z,
    struct dj_complex_ldbl _w
)
{
    const struct dj_internal_math_big_two_dbl z =
        d_internal_complex_big_of_ldbl(_z.part[0], _z.part[1]);
    const struct dj_internal_math_big_two_dbl w =
        d_internal_complex_big_of_ldbl(_w.part[0], _w.part[1]);

    // z^0 is 1
    if ( (_w.part[0] == 0.0L) &&
         (_w.part[1] == 0.0L) )
    {
        return d_internal_complex_big_of_ldbl(1.0L, 0.0L);
    }

    // whole, and not past 2^100000 either way
    if ( (d_internal_complex_pow_is_whole_ldbl(_z, _w)) &&
         ( (d_internal_complex_abs_ldbl(_w.part[0]) *
            (long double)(d_internal_complex_big_reach_dbl(z) + 1)) <
           100000.0L ) )
    {
        const long n = (long)_w.part[0];
        const struct dj_internal_math_big_two_dbl one =
            d_internal_complex_big_of_ldbl(1.0L, 0.0L);
        const struct dj_internal_math_big_two_dbl p =
            d_internal_complex_big_power_dbl((n < 0l) ? one : z,
                                             (n < 0l) ? 1l : n);

        return (n < 0l) ? d_internal_complex_big_div_dbl(
                              one, d_internal_complex_big_power_dbl(z, -n))
                        : p;
    }

    {
        // arg z = q pi/2 + d, q pi/2 the nearest of the axes and the diagonals and
        // d the arc-tangent of what is left, so that a small d keeps its bits;
        // the side of the cut is y's, a zero's too
        const bool below = d_internal_math_negative_ldbl(_z.part[1]);
        const struct dj_internal_complex_big_angle_dbl g =
            d_internal_complex_big_angle_of_dbl(z, below);
        const struct dj_internal_math_big_two_dbl l =
            d_internal_complex_big_log_dbl(z, false);
        // a less a multiple of 16, exactly
        const long double a = _w.part[0] -
            (16.0L * d_internal_math_big_whole_ldbl(_w.part[0] / 16.0L));
        // a log |z| - b arg z, and a q quarter turns and a d + b log |z|
        struct dj_internal_math_big_dbl t = d_internal_math_big_sub_dbl(
            d_internal_math_big_mul_dbl(w.part[0], l.part[0]),
            d_internal_math_big_mul_dbl(
                w.part[1], d_internal_math_big_add_dbl(
                               d_internal_math_big_mul_dbl(
                                   g.quarters,
                                   d_internal_math_big_half_pi_dbl()),
                               g.rest)));
        struct dj_internal_math_big_two_dbl result =
            d_internal_complex_big_quarters_dbl(
                d_internal_math_big_mul_dbl(d_internal_math_big_of_ldbl(a),
                                            g.quarters),
                d_internal_math_big_dot_dbl(w.part[0], g.rest, w.part[1],
                                               l.part[0]));

        t              = d_internal_math_big_exp_far_dbl(t);
        result.part[0] = d_internal_math_big_mul_dbl(t, result.part[0]);
        result.part[1] = d_internal_math_big_mul_dbl(t, result.part[1]);

        return result;
    }
}

// d_internal_complex_big_pow_ldbl
//   the one above, and of a base within 2^-100 of an axis to a real power each
// part on the side of its second term.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_pow_ldbl(
    struct dj_complex_ldbl _z,
    struct dj_complex_ldbl _w
)
{
    struct dj_internal_math_big_two_dbl z =
        d_internal_complex_big_of_ldbl(_z.part[0], _z.part[1]);
    struct dj_internal_math_big_two_dbl result =
        d_internal_complex_big_pow_raw_ldbl(_z, _w);
    const long double a = _w.part[0];

    z.part[0].negative = false;
    z.part[1].negative = false;

    {
        const bool steep = d_internal_math_big_less_dbl(z.part[0], z.part[1]);
        const struct dj_internal_math_big_dbl m = z.part[steep ? 1 : 0];
        const struct dj_internal_math_big_dbl n = z.part[steep ? 0 : 1];
        const int odd = d_internal_complex_big_power_odd_ldbl(
            a, steep, (_z.part[0] < 0.0L));

        if ( (_w.part[1] == 0.0L)                     &&
             (odd >= 0)                               &&
             (!d_internal_math_big_is_zero_dbl(n))    &&
             (d_internal_math_big_less_dbl(
                  d_internal_math_big_scale_dbl(n, 100), m)) )
        {
            result.part[odd]     = d_internal_math_big_beside_dbl(
                result.part[odd],
                d_internal_complex_big_power_side_ldbl(a, false));
            result.part[1 - odd] = d_internal_math_big_beside_dbl(
                result.part[1 - odd],
                d_internal_complex_big_power_side_ldbl(a, true));
        }
    }

    return result;
}

// d_internal_complex_ln2_turns_digit_ldbl
//   2 ln 2 / pi's digit _index, base 2^24, from the binary point, as
// elementary.h's section 1.2 holds 2/pi's - 704 digits, 16,896 bits, as a
// string literal, three bytes a digit, computed by the generator - so that y
// ln 2 = (y 2 ln 2 / pi) pi/2 is reduced as elementary.h reduces x = (x 2 /
// pi) pi/2. 0 for a negative _index, 2 ln 2 / pi having no integer part.
D_MATH_FN_KERNEL long double
d_internal_complex_ln2_turns_digit_ldbl(
    int _index
)
{
    // 2 ln 2 / pi's first 16,896 bits, three bytes a digit, highest first
    const char* const bytes =
@LN2_TURNS@;

    if ( (_index < 0) ||
         (_index >= 704) )
    {
        return 0.0L;
    }

    return ( ((long double)(unsigned char)bytes[3 * _index] * 65536.0L) +
             ((long double)(unsigned char)bytes[(3 * _index) + 1] * 256.0L) ) +
           (long double)(unsigned char)bytes[(3 * _index) + 2];
}

// d_internal_complex_big_ln2_turns_limb_dbl
//   the 16 bits of 2 ln 2 / pi from its bit 16 _j + 1 on, 0 for a negative _j, as
// big_functions.h's d_internal_math_big_two_over_pi_limb_dbl gives 2/pi's.
D_MATH_FN_COLD unsigned long
d_internal_complex_big_ln2_turns_limb_dbl(
    int _j
)
{
    const int           i = (_j < 0) ? -2 : ((2 * _j) / 3);
    const int           o = (2 * _j) - (3 * i);
    const unsigned long a =
        (unsigned long)d_internal_complex_ln2_turns_digit_ldbl(i);
    const unsigned long b =
        (unsigned long)d_internal_complex_ln2_turns_digit_ldbl(i + 1);

    if (_j < 0)
    {
        return 0ul;
    }

    return (o == 0) ? (a >> 8)
                    : ((o == 1) ? (a & 0xFFFFul)
                                : (((a & 0xFFul) << 8) | (b >> 16)));
}

// d_internal_complex_big_exp2_dbl
//   2^_z = e^(x ln 2) (cos + i sin of y ln 2), y ln 2 reduced by the digits of 2
// ln 2 / pi, so that a large y loses nothing.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_exp2_dbl(
    struct dj_internal_math_big_two_dbl _z
)
{
    const struct dj_internal_math_big_dbl ln2 = d_internal_math_big_ln2_dbl();
    const struct dj_internal_math_big_dbl e   =
        d_internal_math_big_exp_dbl(d_internal_math_big_mul_dbl(_z.part[0],
                                                                ln2));
    struct dj_internal_math_big_dbl r =
        d_internal_math_big_mul_dbl(_z.part[1], ln2);
    unsigned long turns[40] = { 0 };
    int           t         = 0;
    int           quadrant  = 0;
    int           i         = 0;
    struct dj_internal_math_big_two_dbl result = _z;

    // past 1/2
    if (_z.part[1].exponent > 0)
    {
        t = d_internal_math_big_turn_dbl(_z.part[1]);

        for (i = 0; i < 40; ++i)
        {
            turns[i] = d_internal_complex_big_ln2_turns_limb_dbl((t - 18) + i);
        }

        quadrant = d_internal_math_big_reduce_dbl(&r, _z.part[1], turns);
    }

    {
        const struct dj_internal_math_big_two_dbl w =
            d_internal_math_big_quadrant_dbl(r, quadrant);

        result.part[0] = d_internal_math_big_mul_dbl(e, w.part[1]);
        result.part[1] = d_internal_math_big_mul_dbl(e, w.part[0]);
    }

    return result;
}

// dj_internal_complex_big
//   enum: the function that d_internal_complex_big_value_ldbl is asked for.
enum dj_internal_complex_big
{
    D_INTERNAL_COMPLEX_BIG_EXP,
    D_INTERNAL_COMPLEX_BIG_LOG,
    D_INTERNAL_COMPLEX_BIG_SQRT,
    D_INTERNAL_COMPLEX_BIG_SIN,
    D_INTERNAL_COMPLEX_BIG_COS,
    D_INTERNAL_COMPLEX_BIG_TAN,
    D_INTERNAL_COMPLEX_BIG_ASIN,
    D_INTERNAL_COMPLEX_BIG_ACOS,
    D_INTERNAL_COMPLEX_BIG_ATAN,
    D_INTERNAL_COMPLEX_BIG_SINH,
    D_INTERNAL_COMPLEX_BIG_COSH,
    D_INTERNAL_COMPLEX_BIG_TANH,
    D_INTERNAL_COMPLEX_BIG_ASINH,
    D_INTERNAL_COMPLEX_BIG_ACOSH,
    D_INTERNAL_COMPLEX_BIG_ATANH,
    D_INTERNAL_COMPLEX_BIG_POW,
    D_INTERNAL_COMPLEX_BIG_EXP2,
    D_INTERNAL_COMPLEX_BIG_LOG2,
    D_INTERNAL_COMPLEX_BIG_LOG10,
    D_INTERNAL_COMPLEX_BIG_LOG1P,
    D_INTERNAL_COMPLEX_BIG_EXPM1
};

// d_internal_complex_big_value_ldbl
//   the function _which of _z, and of _w for a power, both finite, off the axes
// where the real functions' own values stand, _z not 0.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_complex_big_value_ldbl(
    enum dj_internal_complex_big _which,
    struct dj_complex_ldbl       _z,
    struct dj_complex_ldbl       _w
)
{
    const struct dj_internal_math_big_two_dbl z =
        d_internal_complex_big_of_ldbl(_z.part[0], _z.part[1]);
    // i z, whose function each of these is, turned back
    const struct dj_internal_math_big_two_dbl t =
        d_internal_complex_big_turned_dbl(z, false);
    struct dj_internal_math_big_two_dbl result = z;

    switch (_which)
    {
        case D_INTERNAL_COMPLEX_BIG_EXP:
            return d_internal_complex_big_exp_dbl(z);

        case D_INTERNAL_COMPLEX_BIG_LOG:
            return d_internal_complex_big_log_dbl(z, false);

        case D_INTERNAL_COMPLEX_BIG_SQRT:
            return d_internal_complex_big_sqrt_dbl(z);

        case D_INTERNAL_COMPLEX_BIG_SIN:
            return d_internal_complex_big_sin_dbl(z, false);

        case D_INTERNAL_COMPLEX_BIG_COS:
            return d_internal_complex_big_sin_dbl(z, true);

        case D_INTERNAL_COMPLEX_BIG_TAN:
            return d_internal_complex_big_tan_dbl(z);

        case D_INTERNAL_COMPLEX_BIG_ASIN:
            return d_internal_complex_big_asin_dbl(z, false);

        case D_INTERNAL_COMPLEX_BIG_ACOS:
            return d_internal_complex_big_asin_dbl(z, true);

        case D_INTERNAL_COMPLEX_BIG_ATAN:
            return d_internal_complex_big_turned_dbl(
                d_internal_complex_big_atanh_dbl(t), true);

        case D_INTERNAL_COMPLEX_BIG_SINH:
            return d_internal_complex_big_turned_dbl(
                d_internal_complex_big_sin_dbl(t, false), true);

        case D_INTERNAL_COMPLEX_BIG_COSH:
            return d_internal_complex_big_sin_dbl(t, true);

        case D_INTERNAL_COMPLEX_BIG_TANH:
            return d_internal_complex_big_turned_dbl(
                d_internal_complex_big_tan_dbl(t), true);

        case D_INTERNAL_COMPLEX_BIG_ASINH:
            return d_internal_complex_big_turned_dbl(
                d_internal_complex_big_asin_dbl(t, false), true);

        case D_INTERNAL_COMPLEX_BIG_ACOSH:
            return d_internal_complex_big_acosh_dbl(z);

        case D_INTERNAL_COMPLEX_BIG_ATANH:
            return d_internal_complex_big_atanh_dbl(z);

        case D_INTERNAL_COMPLEX_BIG_POW:
            return d_internal_complex_big_pow_ldbl(_z, _w);

        case D_INTERNAL_COMPLEX_BIG_EXP2:
            return d_internal_complex_big_exp2_dbl(z);

        case D_INTERNAL_COMPLEX_BIG_LOG1P:
            return d_internal_complex_big_log_dbl(z, true);

        case D_INTERNAL_COMPLEX_BIG_EXPM1:
            return d_internal_complex_big_expm1_dbl(z);

        default:
            break;
    }

    // log2 and log10: the logarithm over the base's
    {
        const struct dj_internal_math_big_dbl base =
            (_which == D_INTERNAL_COMPLEX_BIG_LOG2)
                ? d_internal_math_big_ln2_dbl()
                : d_internal_math_big_log_dbl(
                      d_internal_math_big_of_ldbl(10.0L));

        result         = d_internal_complex_big_log_dbl(z, false);
        result.part[0] = d_internal_math_big_div_dbl(result.part[0], base);
        result.part[1] = d_internal_math_big_div_dbl(result.part[1], base);
    }

    return result;
}
"""
