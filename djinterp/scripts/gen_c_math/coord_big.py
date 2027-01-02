"""gen_c_math.coord_big - the coordinates' functions in 256 bits (S838).

One module of scripts/gen_c_math_float.py, which runs them all; see it. What
settles a value of coord.h that its pair leaves too near the middle between
two values of its family, on precision/big_functions.h's numbers."""

COORD_BIG = r"""

// 1.4    The functions in 256 bits
//------------------------------------------------------------------------------
// Each function above again, on precision/big_functions.h's numbers: what
// settles a value that its pair leaves too near the middle between two values
// of its family. A sine, a cosine and an arc-tangent of a number that is not 0
// is no quotient of whole numbers, nor the root of one, so that what takes one
// is never that middle, but for a chance of one in some 2^170 far enough from
// it; what is left without one, a distance between points of one direction, the
// norm, or the first term of what a tiny angle gives, may be, and there the
// exact sign of what its terms come to, or of the next term, says on which side
// the value lies.

// dj_internal_coord_big
//   enum: the function that d_internal_coord_big_value_ldbl is asked for: from
// the norm on, the roots of sums of squares.
enum dj_internal_coord_big
{
    D_INTERNAL_COORD_BIG_PLANE,       // r cos t and r sin t of (r, t)
    D_INTERNAL_COORD_BIG_SPACE,       // the cartesian parts of (r, t, f)
    D_INTERNAL_COORD_BIG_JACOBIAN,    // r^2 sin t
    D_INTERNAL_COORD_BIG_INVERSE,     // 1, 1 / r and 1 / (r sin t)
    D_INTERNAL_COORD_BIG_POLAR,       // the polar angle of (x, y, z)
    D_INTERNAL_COORD_BIG_CANONICAL,   // an angle less whole turns
    D_INTERNAL_COORD_BIG_BETWEEN,     // the angle between two directions
    D_INTERNAL_COORD_BIG_NORM,        // |(x, y, z)|
    D_INTERNAL_COORD_BIG_FLAT,        // a cylindrical distance
    D_INTERNAL_COORD_BIG_ROUND        // a spherical distance
};

// dj_internal_coord_big_args_ldbl
//   struct: a function's operands as long doubles.
struct dj_internal_coord_big_args_ldbl
{
    long double a[3];
    long double b[3];
};

@ARGS@

// d_internal_coord_big_tiny_dbl
//   whether _w is 0 or below 2^-100.
D_MATH_FN_COLD bool
d_internal_coord_big_tiny_dbl(
    struct dj_internal_math_big_dbl _w
)
{
    return ( (d_internal_math_big_is_zero_dbl(_w)) ||
             (_w.exponent < -100) );
}

// d_internal_coord_big_turned_dbl
//   the sine and the cosine, in that order, of _x: of a tiny _x a sine a little
// nearer 0 than _x, so that no product takes _x for it.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_coord_big_turned_dbl(
    struct dj_internal_math_big_dbl _x
)
{
    struct dj_internal_math_big_two_dbl result =
        d_internal_math_big_sin_cos_dbl(_x);

    result.part[0] = d_internal_math_big_below_dbl(
        result.part[0], d_internal_coord_big_tiny_dbl(_x));

    return result;
}

// d_internal_coord_big_half_turn_ldbl
//   the sine and the cosine, in that order, of half of _a + _b (turned, above):
// where 256 bits do not hold the sum, by those of either half.
D_MATH_FN_COLD struct dj_internal_math_big_two_dbl
d_internal_coord_big_half_turn_ldbl(
    long double _a,
    long double _b
)
{
    const struct dj_internal_math_big_dbl a = d_internal_math_big_scale_dbl(
        d_internal_math_big_of_ldbl(_a), -1);
    const struct dj_internal_math_big_dbl b = d_internal_math_big_scale_dbl(
        d_internal_math_big_of_ldbl(_b), -1);
    const struct dj_internal_math_big_dbl sum =
        d_internal_math_big_add_dbl(a, b);

    // nothing of the lesser lost
    if ( (d_internal_math_big_is_zero_dbl(d_internal_math_big_sub_dbl(
              d_internal_math_big_sub_dbl(sum, a), b)))  &&
         (d_internal_math_big_is_zero_dbl(d_internal_math_big_sub_dbl(
              d_internal_math_big_sub_dbl(sum, b), a))) )
    {
        return d_internal_coord_big_turned_dbl(sum);
    }

    {
        const struct dj_internal_math_big_two_dbl p =
            d_internal_math_big_sin_cos_dbl(a);
        const struct dj_internal_math_big_two_dbl q =
            d_internal_math_big_sin_cos_dbl(b);
        struct dj_internal_math_big_two_dbl result = p;

        result.part[0] = d_internal_math_big_add_dbl(
            d_internal_math_big_mul_dbl(p.part[0], q.part[1]),
            d_internal_math_big_mul_dbl(p.part[1], q.part[0]));
        result.part[1] = d_internal_math_big_sub_dbl(
            d_internal_math_big_mul_dbl(p.part[1], q.part[1]),
            d_internal_math_big_mul_dbl(p.part[0], q.part[0]));

        return result;
    }
}

// dj_internal_coord_big_arc_dbl
//   struct: of the angle between two directions, sin^2 and cos^2 of its half;
// and what of the first the two thetas' difference has, the sine and the cosine
// of whose half it holds, and what the phis' adds.
struct dj_internal_coord_big_arc_dbl
{
    struct dj_internal_math_big_dbl     sine;
    struct dj_internal_math_big_dbl     cosine;
    struct dj_internal_math_big_two_dbl along;
    struct dj_internal_math_big_dbl     across;
};

// d_internal_coord_big_arc_ldbl
//   that of the directions _a and _b, (theta, phi) each: each square the sum of
// d_internal_coord_haversine_ldbl's two terms, neither negative.
D_MATH_FN_COLD struct dj_internal_coord_big_arc_dbl
d_internal_coord_big_arc_ldbl(
    const long double* _a,
    const long double* _b
)
{
    const struct dj_internal_math_big_dbl p = d_internal_math_big_mul_dbl(
        d_internal_coord_big_turned_dbl(
            d_internal_math_big_of_ldbl(_a[0])).part[0],
        d_internal_coord_big_turned_dbl(
            d_internal_math_big_of_ldbl(_b[0])).part[0]);
    const struct dj_internal_math_big_dbl size =
        p.negative ? d_internal_math_big_neg_dbl(p) : p;
    const struct dj_internal_math_big_two_dbl less =
        d_internal_coord_big_half_turn_ldbl(_a[0], -_b[0]);
    const struct dj_internal_math_big_two_dbl more =
        d_internal_coord_big_half_turn_ldbl(_a[0], _b[0]);
    const struct dj_internal_math_big_two_dbl f =
        d_internal_coord_big_half_turn_ldbl(_a[1], -_b[1]);
    const struct dj_internal_math_big_dbl s =
        p.negative ? more.part[0] : less.part[0];
    const struct dj_internal_math_big_dbl c =
        p.negative ? less.part[1] : more.part[1];
    const struct dj_internal_math_big_dbl u =
        d_internal_math_big_mul_dbl(f.part[0], f.part[0]);
    const struct dj_internal_math_big_dbl v =
        d_internal_math_big_mul_dbl(f.part[1], f.part[1]);
    struct dj_internal_coord_big_arc_dbl result = { p, p, less, p };

    result.sine   = d_internal_math_big_add_dbl(
        d_internal_math_big_mul_dbl(s, s),
        d_internal_math_big_mul_dbl(size, p.negative ? v : u));
    result.cosine = d_internal_math_big_add_dbl(
        d_internal_math_big_mul_dbl(c, c),
        d_internal_math_big_mul_dbl(size, p.negative ? u : v));
    result.across = d_internal_math_big_mul_dbl(p, u);

    return result;
}

// d_internal_coord_big_weight_ldbl
//   for _which, a distance of _a and _b, what 4 r s is by: sin^2 of half the
// angle between, or cos^2 where _other.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_coord_big_weight_ldbl(
    enum dj_internal_coord_big _which,
    const long double*         _a,
    const long double*         _b,
    bool                       _other
)
{
    if (_which == D_INTERNAL_COORD_BIG_ROUND)
    {
        const struct dj_internal_coord_big_arc_dbl arc =
            d_internal_coord_big_arc_ldbl(_a + 1, _b + 1);

        return _other ? arc.cosine : arc.sine;
    }

    {
        const struct dj_internal_math_big_dbl w =
            d_internal_coord_big_half_turn_ldbl(
                _a[1], -_b[1]).part[_other ? 1 : 0];

        return d_internal_math_big_mul_dbl(w, w);
    }
}

// d_internal_coord_big_chord_ldbl
//   the distance _which between _a and _b, as d_internal_coord_chord_ldbl has
// it.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_coord_big_chord_ldbl(
    enum dj_internal_coord_big _which,
    const long double*         _a,
    const long double*         _b
)
{
    const bool one = ((_a[0] < 0.0L) == (_b[0] < 0.0L));
    const struct dj_internal_math_big_dbl r =
        d_internal_math_big_of_ldbl(d_internal_complex_abs_ldbl(_a[0]));
    const struct dj_internal_math_big_dbl s =
        d_internal_math_big_of_ldbl(d_internal_complex_abs_ldbl(_b[0]));
    const struct dj_internal_math_big_dbl radii =
        d_internal_math_big_sub_dbl(r, s);
    struct dj_internal_math_big_dbl sum = d_internal_math_big_add_dbl(
        d_internal_math_big_mul_dbl(radii, radii),
        d_internal_math_big_scale_dbl(
            d_internal_math_big_mul_dbl(
                d_internal_math_big_mul_dbl(r, s),
                d_internal_coord_big_weight_ldbl(_which, _a, _b, (!one))), 2));

    // the heights
    if (_which == D_INTERNAL_COORD_BIG_FLAT)
    {
        const struct dj_internal_math_big_dbl rise =
            d_internal_math_big_sub_dbl(d_internal_math_big_of_ldbl(_a[2]),
                                        d_internal_math_big_of_ldbl(_b[2]));

        sum = d_internal_math_big_add_dbl(
            sum, d_internal_math_big_mul_dbl(rise, rise));
    }

    return d_internal_math_big_sqrt_dbl(sum);
}

// d_internal_coord_big_put_difference_ldbl
//   (_x - _y)^2, exactly, as terms of *_sum.
D_MATH_FN_COLD void
d_internal_coord_big_put_difference_ldbl(
    struct dj_internal_math_big_terms_dbl* _sum,
    long double                            _x,
    long double                            _y
)
{
    const struct dj_internal_math_big_dbl x = d_internal_math_big_of_ldbl(_x);
    const struct dj_internal_math_big_dbl y = d_internal_math_big_of_ldbl(_y);

    d_internal_math_big_put_dbl(_sum, d_internal_math_big_mul_dbl(x, x));
    d_internal_math_big_put_dbl(_sum, d_internal_math_big_mul_dbl(y, y));
    d_internal_math_big_put_dbl(
        _sum, d_internal_math_big_neg_dbl(d_internal_math_big_scale_dbl(
                  d_internal_math_big_mul_dbl(x, y), 1)));

    return;
}

// d_internal_coord_big_left_ldbl
//   the sign, as -1, 0 or 1, of the root _which of _a and _b less _m, a
// midpoint, neither negative: by the squares, those of the norm's three parts,
// or (r - s)^2 + (z - y)^2, whose terms are exact, and 4 r s sin^2 of half the
// angle between, which is no such number unless it is 0.
D_MATH_FN_COLD int
d_internal_coord_big_left_ldbl(
    enum dj_internal_coord_big      _which,
    const long double*              _a,
    const long double*              _b,
    struct dj_internal_math_big_dbl _m
)
{
    struct dj_internal_math_big_terms_dbl sum =
        d_internal_math_big_no_terms_dbl();
    struct dj_internal_math_big_dbl total = { { 0 }, 0, false };
    int i = 0;

    d_internal_math_big_put_square_dbl(&sum, _m, true);

    if (_which == D_INTERNAL_COORD_BIG_NORM)
    {
        for (i = 0; i < 3; ++i)
        {
            d_internal_coord_big_put_difference_ldbl(&sum, _a[i], 0.0L);
        }

        return d_internal_math_big_sign_dbl(sum);
    }

    d_internal_coord_big_put_difference_ldbl(&sum, _a[0], _b[0]);

    if (_which == D_INTERNAL_COORD_BIG_FLAT)
    {
        d_internal_coord_big_put_difference_ldbl(&sum, _a[2], _b[2]);
    }

    total = d_internal_math_big_add_dbl(
        d_internal_math_big_total_dbl(sum),
        d_internal_math_big_scale_dbl(
            d_internal_math_big_mul_dbl(
                d_internal_math_big_mul_dbl(
                    d_internal_math_big_of_ldbl(_a[0]),
                    d_internal_math_big_of_ldbl(_b[0])),
                d_internal_coord_big_weight_ldbl(_which, _a, _b, false)), 2));

    return d_internal_math_big_is_zero_dbl(total) ? 0
                                                  : (total.negative ? -1 : 1);
}

// d_internal_coord_big_polar_ldbl
//   atan2(sqrt(x^2 + y^2), z) of _v, (x, y, z): of a tiny one the quotient and
// the side of its next term, less by its own square over 3 and more by half
// (y / x)^2, y the lesser of the two, where that is too little for 256 bits.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_coord_big_polar_ldbl(
    const long double* _v
)
{
    const struct dj_internal_math_big_dbl z =
        d_internal_math_big_of_ldbl(_v[2]);
    const struct dj_internal_math_big_dbl u =
        d_internal_math_big_of_ldbl(d_internal_complex_abs_ldbl(_v[0]));
    const struct dj_internal_math_big_dbl v =
        d_internal_math_big_of_ldbl(d_internal_complex_abs_ldbl(_v[1]));
    const bool turned = d_internal_math_big_less_dbl(u, v);
    const struct dj_internal_math_big_dbl x = turned ? v : u;
    const struct dj_internal_math_big_dbl y = turned ? u : v;
    const struct dj_internal_math_big_dbl rho = d_internal_math_big_sqrt_dbl(
        d_internal_math_big_add_dbl(d_internal_math_big_mul_dbl(x, x),
                                    d_internal_math_big_mul_dbl(y, y)));
    const struct dj_internal_math_big_dbl angle =
        d_internal_math_big_atan2_dbl(rho, z);
    struct dj_internal_math_big_dbl more = d_internal_math_big_of_ldbl(0.0L);
    struct dj_internal_math_big_dbl less = more;

    if (!d_internal_coord_big_tiny_dbl(angle))
    {
        return angle;
    }

    if ( (!d_internal_math_big_is_zero_dbl(y)) &&
         (y.exponent < (x.exponent - 110)) )
    {
        more = d_internal_math_big_div_dbl(y, x);
        more = d_internal_math_big_scale_dbl(
            d_internal_math_big_mul_dbl(more, more), -1);
    }

    less = d_internal_math_big_div_small_dbl(
        d_internal_math_big_mul_dbl(angle, angle), 3ul);

    return d_internal_math_big_beside_dbl(
        angle, d_internal_math_big_less_dbl(less, more) ? 1 : -1);
}

// d_internal_coord_big_canonical_ldbl
//   d_internal_coord_canonical_ldbl's: _t, or -_t where _back, and _halves half
// turns, less whole turns.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_coord_big_canonical_ldbl(
    long double _t,
    bool        _back,
    int         _halves
)
{
    const struct dj_internal_math_big_dbl t = d_internal_math_big_of_ldbl(_t);
    struct dj_internal_math_big_dbl r = t;
    unsigned long turns[40] = { 0 };
    int           from      = 0;
    int           quarters  = 0;
    int           i         = 0;

    // below 1/2 as it is
    if (t.exponent >= 0)
    {
        from = d_internal_math_big_turn_dbl(t);

        for (i = 0; i < 40; ++i)
        {
            turns[i] = d_internal_math_big_two_over_pi_limb_dbl((from - 18) +
                                                                i);
        }

        quarters = d_internal_math_big_reduce_dbl(&r, t, turns);
    }

    r        = _back ? d_internal_math_big_neg_dbl(r) : r;
    quarters = ((_back ? (4 - quarters) : quarters) + (2 * _halves)) % 4;

    // below a whole number of turns: one turn up
    if ( (quarters == 0) &&
         (r.negative)    &&
         (!d_internal_math_big_is_zero_dbl(r)) )
    {
        quarters = 4;
    }

    return d_internal_math_big_add_dbl(
        d_internal_math_big_mul_dbl(
            d_internal_math_big_half_pi_dbl(),
            d_internal_math_big_of_ldbl((long double)quarters)), r);
}

// d_internal_coord_big_between_ldbl
//   the angle between the directions _a and _b, (theta, phi) each: 2 atan2 of
// its half's sine and cosine; or where the two thetas' difference is all but
// it, that, and to the first order what the phis' adds, on whose side it lies.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_coord_big_between_ldbl(
    const long double* _a,
    const long double* _b
)
{
    const struct dj_internal_coord_big_arc_dbl arc =
        d_internal_coord_big_arc_ldbl(_a, _b);
    const struct dj_internal_math_big_dbl d = d_internal_math_big_sub_dbl(
        d_internal_math_big_of_ldbl(_a[0]), d_internal_math_big_of_ldbl(_b[0]));
    const struct dj_internal_math_big_dbl size =
        d.negative ? d_internal_math_big_neg_dbl(d) : d;
    const struct dj_internal_math_big_dbl half = d_internal_math_big_mul_dbl(
        arc.along.part[0], arc.along.part[1]);

    // of two thetas no more than pi apart: d sin^2(g / 2) = sin(g) / 2 dg
    if ( (!d_internal_math_big_is_zero_dbl(size))                       &&
         (d_internal_math_big_less_dbl(
              size, d_internal_math_big_scale_dbl(
                        d_internal_math_big_half_pi_dbl(), 1)))         &&
         ( (d_internal_math_big_is_zero_dbl(arc.across))  ||
           (arc.across.exponent < ((2 * half.exponent) - 118)) ) )
    {
        const struct dj_internal_math_big_dbl more =
            d_internal_math_big_div_dbl(
                arc.across,
                half.negative ? d_internal_math_big_neg_dbl(half) : half);

        return d_internal_math_big_beside_dbl(
            d_internal_math_big_add_dbl(size, more),
            d_internal_math_big_side_dbl(size, more));
    }

    {
        const struct dj_internal_math_big_dbl g = d_internal_math_big_atan2_dbl(
            d_internal_math_big_sqrt_dbl(arc.sine),
            d_internal_math_big_sqrt_dbl(arc.cosine));

        // of one theta and tiny angles, less than theta f
        return d_internal_math_big_below_dbl(
            d_internal_math_big_scale_dbl(g, 1),
            d_internal_coord_big_tiny_dbl(g));
    }
}

// d_internal_coord_big_value_ldbl
//   the part _i of the function _which of _a and _b, each part finite, within
// some 2^-230 of itself.
D_MATH_FN_COLD struct dj_internal_math_big_dbl
d_internal_coord_big_value_ldbl(
    enum dj_internal_coord_big _which,
    int                        _i,
    const long double*         _a,
    const long double*         _b
)
{
    const struct dj_internal_math_big_dbl r =
        d_internal_math_big_of_ldbl(_a[0]);
    struct dj_internal_math_big_dbl result = r;
    int i = 0;

    if ( (_which == D_INTERNAL_COORD_BIG_INVERSE) &&
         (_i == 1) )
    {
        return d_internal_math_big_div_dbl(d_internal_math_big_one_dbl(), r);
    }

    if (_which < D_INTERNAL_COORD_BIG_POLAR)
    {
        const struct dj_internal_math_big_dbl t =
            d_internal_math_big_of_ldbl(_a[1]);
        const struct dj_internal_math_big_two_dbl w =
            d_internal_coord_big_turned_dbl(t);

        // r cos t
        if ( ( (_which == D_INTERNAL_COORD_BIG_PLANE) && (_i == 0) ) ||
             ( (_which == D_INTERNAL_COORD_BIG_SPACE) && (_i == 2) ) )
        {
            return d_internal_math_big_mul_dbl(r, w.part[1]);
        }

        // r sin t, and what each other has it by
        result = d_internal_math_big_mul_dbl(r, w.part[0]);

        if (_which == D_INTERNAL_COORD_BIG_SPACE)
        {
            result = d_internal_math_big_mul_dbl(
                result, d_internal_coord_big_turned_dbl(
                            d_internal_math_big_of_ldbl(
                                _a[2])).part[(_i == 0) ? 1 : 0]);
        }
        else if (_which == D_INTERNAL_COORD_BIG_JACOBIAN)
        {
            result = d_internal_math_big_mul_dbl(result, r);
        }
        else if (_which == D_INTERNAL_COORD_BIG_INVERSE)
        {
            result = d_internal_math_big_div_dbl(d_internal_math_big_one_dbl(),
                                                 result);
        }

        return result;
    }

    switch (_which)
    {
        case D_INTERNAL_COORD_BIG_POLAR:
            return d_internal_coord_big_polar_ldbl(_a);

        case D_INTERNAL_COORD_BIG_CANONICAL:
            return d_internal_coord_big_canonical_ldbl(_a[0], (_i % 2) != 0,
                                                       _i / 2);

        case D_INTERNAL_COORD_BIG_BETWEEN:
            return d_internal_coord_big_between_ldbl(_a, _b);

        case D_INTERNAL_COORD_BIG_NORM:
            result = d_internal_math_big_of_ldbl(0.0L);

            for (i = 0; i < 3; ++i)
            {
                const struct dj_internal_math_big_dbl x =
                    d_internal_math_big_of_ldbl(_a[i]);

                result = d_internal_math_big_add_dbl(
                    result, d_internal_math_big_mul_dbl(x, x));
            }

            return d_internal_math_big_sqrt_dbl(result);

        default:
            return d_internal_coord_big_chord_ldbl(_which, _a, _b);
    }
}
"""

# the operands, widened: once of long doubles and once of doubles
COORD_BIG_ARGS = r"""// d_internal_coord_args_of_ldbl
//   _a and _b, three long doubles each, or _b NULL, as long doubles, exactly.
D_MATH_FN_COLD struct dj_internal_coord_big_args_ldbl
d_internal_coord_args_of_ldbl(
    const long double* _a,
    const long double* _b
)
{
    struct dj_internal_coord_big_args_ldbl result =
        { { 0.0L, 0.0L, 0.0L }, { 0.0L, 0.0L, 0.0L } };
    int i = 0;

    for (i = 0; i < 3; ++i)
    {
        result.a[i] = _a[i];
        result.b[i] = (_b == NULL) ? 0.0L : _b[i];
    }

    return result;
}
"""
