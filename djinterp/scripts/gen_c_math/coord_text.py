"""gen_c_math.coord_text - the kernels of coord.h: what takes a sine, a root or
an arc-tangent, in pairs and in 256 bits.

One module of scripts/gen_c_math_float.py, which runs them all; see it."""

COORD_KERNELS = r"""
//==============================================================================
// 1.  THE KERNELS (long double and double)
//==============================================================================
// What takes a sine, a root or an arc-tangent. Each part of a point, each
// distance and each angle is a pair and a power of 2, as complex_number.h's
// parts are (its section 3.1), beside how far off it may be; a family rounds it
// once where that tells which of two values is the nearer, and otherwise works
// it out again in 256 bits (section 1.4): so each is the exact value correctly
// rounded, the same bits whatever long double is. Long double's are computed in
// long double, and float's and double's by the same text in double, in the
// sections from 1.5 on, or in long double too where the target evaluates double
// wider (math_common.h, section 4.3; S833).
//
//   No difference of two nearly equal products is taken: what two points share
// goes with the difference of their angles, exact as a pair, before any sine
// is.


// 1.1    Terms
//------------------------------------------------------------------------------

// dj_internal_coord_term_ldbl
//   struct: a value before its one rounding, and what it may be off by, in
// units of 2^-(P + 1) of itself (precision/big_functions.h).
struct dj_internal_coord_term_ldbl
{
    struct dj_internal_complex_part_ldbl part;
    long double                          spare;
};

// dj_internal_coord_turn_ldbl
//   struct: the cosine and the sine of an angle.
struct dj_internal_coord_turn_ldbl
{
    struct dj_internal_coord_term_ldbl cosine;
    struct dj_internal_coord_term_ldbl sine;
};

// d_internal_coord_term_of_ldbl
//   the part _p, off by _spare.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_term_of_ldbl(
    struct dj_internal_complex_part_ldbl _p,
    long double                          _spare
)
{
    struct dj_internal_coord_term_ldbl result =
        { { { 0.0L, 0.0L }, 0 }, 0.0L };

    result.part  = _p;
    result.spare = _spare;

    return result;
}

// d_internal_coord_exact_ldbl
//   _x, finite, itself.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_exact_ldbl(
    long double _x
)
{
    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_scaled_ldbl(_x), 0.0L);
}

// d_internal_coord_spares_ldbl
//   what a product, a quotient or a sum of two terms of one sign may be off by,
// _a and _b theirs: every function's own (d_internal_math_spare_ldbl), which
// has room for some hundred of the pairs' errors, unless either's is more.
D_MATH_FN_KERNEL long double
d_internal_coord_spares_ldbl(
    long double _a,
    long double _b
)
{
    const long double base = d_internal_math_spare_ldbl();

    return ((_a + _b) > (2.0L * base)) ? (_a + _b) : base;
}

// d_internal_coord_snug_ldbl
//   _p with a plain value (d_internal_complex_is_plain_ldbl), so that a product
// or a square loses nothing: as it is where it has one, and otherwise with its
// value's high part in [1, 2); or its zero.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_coord_snug_ldbl(
    struct dj_internal_complex_part_ldbl _p
)
{
    if ( (d_internal_complex_is_plain_ldbl(_p.value.high)) ||
         (_p.value.high == 0.0L) )
    {
        return _p;
    }

    {
        const int e = d_internal_complex_exponent_ldbl(_p.value.high);

        return d_internal_complex_part_of_ldbl(
            d_internal_complex_pair_shifted_ldbl(_p.value, -e),
            _p.exponent + e);
    }
}

// d_internal_coord_product_ldbl
//   _a _b.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_product_ldbl(
    struct dj_internal_coord_term_ldbl _a,
    struct dj_internal_coord_term_ldbl _b
)
{
    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_product_ldbl(
            d_internal_coord_snug_ldbl(_a.part),
            d_internal_coord_snug_ldbl(_b.part)),
        d_internal_coord_spares_ldbl(_a.spare, _b.spare));
}

// d_internal_coord_square_ldbl
//   _a^2.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_square_ldbl(
    struct dj_internal_coord_term_ldbl _a
)
{
    return d_internal_coord_product_ldbl(_a, _a);
}

// d_internal_coord_inverse_ldbl
//   1 / _a, not 0.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_inverse_ldbl(
    struct dj_internal_coord_term_ldbl _a
)
{
    const struct dj_internal_complex_part_ldbl a =
        d_internal_coord_snug_ldbl(_a.part);

    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_of_ldbl(
            d_internal_math_pair_quotient_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, 0.0L), a.value),
            -a.exponent),
        d_internal_coord_spares_ldbl(_a.spare, 0.0L));
}

// d_internal_coord_size_ldbl
//   |_a|.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_size_ldbl(
    struct dj_internal_coord_term_ldbl _a
)
{
    // a zero of either sign: +0
    if (!( (_a.part.value.high < 0.0L) ||
           (_a.part.value.high > 0.0L) ))
    {
        return d_internal_coord_term_of_ldbl(
            d_internal_complex_part_exact_ldbl(0.0L), _a.spare);
    }

    return (_a.part.value.high < 0.0L)
        ? d_internal_coord_term_of_ldbl(
              d_internal_complex_part_negated_ldbl(_a.part), _a.spare)
        : _a;
}

// d_internal_coord_rest_ldbl
//   1 - _a, _a in [0, 1/2].
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_rest_ldbl(
    struct dj_internal_coord_term_ldbl _a
)
{
    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_of_ldbl(
            d_internal_math_pair_sum_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, 0.0L),
                d_internal_math_pair_negated_ldbl(
                    d_internal_complex_pair_shifted_ldbl(
                        _a.part.value, _a.part.exponent))), 0),
        d_internal_coord_spares_ldbl(_a.spare, 0.0L));
}

// d_internal_coord_sum_ldbl
//   _a + _b, neither negative, at the greater of their two powers of 2.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_sum_ldbl(
    struct dj_internal_coord_term_ldbl _a,
    struct dj_internal_coord_term_ldbl _b
)
{
    const struct dj_internal_complex_part_ldbl a =
        d_internal_coord_snug_ldbl(_a.part);
    const struct dj_internal_complex_part_ldbl b =
        d_internal_coord_snug_ldbl(_b.part);
    const int e = (a.exponent > b.exponent) ? a.exponent : b.exponent;

    // nothing to add
    if (b.value.high == 0.0L)
    {
        return _a;
    }

    if (a.value.high == 0.0L)
    {
        return _b;
    }

    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_of_ldbl(
            d_internal_math_pair_sum_ldbl(
                d_internal_complex_pair_shifted_ldbl(a.value, a.exponent - e),
                d_internal_complex_pair_shifted_ldbl(b.value,
                                                     b.exponent - e)), e),
        d_internal_coord_spares_ldbl(_a.spare, _b.spare));
}

// d_internal_coord_root_ldbl
//   the square root of _a, not negative.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_root_ldbl(
    struct dj_internal_coord_term_ldbl _a
)
{
    struct dj_internal_complex_part_ldbl a =
        d_internal_coord_snug_ldbl(_a.part);

    if (a.value.high == 0.0L)
    {
        return _a;
    }

    // an even power of 2
    if ((a.exponent % 2) != 0)
    {
        a.value    = d_internal_complex_pair_shifted_ldbl(a.value, 1);
        a.exponent = a.exponent - 1;
    }

    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_of_ldbl(
            d_internal_math_sqrt_pair_ldbl(a.value), a.exponent / 2),
        d_internal_coord_spares_ldbl(_a.spare, 0.0L));
}

// d_internal_coord_half_sum_ldbl
//   (_a + _b) / 2, both finite, exactly.
D_MATH_FN_KERNEL struct dj_internal_complex_part_ldbl
d_internal_coord_half_sum_ldbl(
    long double _a,
    long double _b
)
{
    const long double most = LDBL_MAX / 4.0L;

    // a sum that would pass the range: the halves'
    if ( (_a > most)  ||
         (_a < -most) ||
         (_b > most)  ||
         (_b < -most) )
    {
        return d_internal_complex_part_of_ldbl(
            d_internal_math_two_sum_ldbl(_a / 2.0L, _b / 2.0L), 0);
    }

    return d_internal_complex_part_of_ldbl(
        d_internal_math_two_sum_ldbl(_a, _b), -1);
}

// d_internal_coord_turn_of_ldbl
//   the cosine and the sine of the exact part _t, finite: of a little one, 1 -
// t^2 / 2 and t (1 - t^2 / 6), t at its own power of 2. Where the pair's high
// part lies near a whole number of quarter turns, its sine or cosine may cancel
// with what the low part turns it by, which is good to the type's precision
// alone, or where it is large to 2^-(P + 24).
D_MATH_FN_KERNEL struct dj_internal_coord_turn_ldbl
d_internal_coord_turn_of_ldbl(
    struct dj_internal_complex_part_ldbl _t
)
{
    const long double little = d_internal_complex_little_ldbl();
    const long double base   = d_internal_math_spare_ldbl();
    const struct dj_internal_math_pair_ldbl t =
        d_internal_complex_pair_shifted_ldbl(_t.value, _t.exponent);
    struct dj_internal_coord_turn_ldbl result =
        { { { { 0.0L, 0.0L }, 0 }, 0.0L }, { { { 0.0L, 0.0L }, 0 }, 0.0L } };

    if ( (t.high < little) &&
         (t.high > -little) )
    {
        const struct dj_internal_complex_part_ldbl s =
            d_internal_coord_snug_ldbl(_t);
        const long double square = t.high * t.high;

        result.cosine = d_internal_coord_term_of_ldbl(
            d_internal_complex_part_of_ldbl(
                d_internal_math_pair_of_ldbl(1.0L, -(square / 2.0L)), 0),
            base);
        result.sine   = d_internal_coord_term_of_ldbl(
            (s.value.high == 0.0L)
                ? s
                : d_internal_complex_part_of_ldbl(
                      d_internal_math_two_sum_ldbl(
                          s.value.high,
                          s.value.low - (s.value.high * (square / 6.0L))),
                      s.exponent),
            base);

        return result;
    }

    {
        const struct dj_internal_complex_parts_ldbl cis =
            d_internal_complex_cis_of_ldbl(t);
        const long double low    = d_internal_complex_abs_ldbl(t.low);
        // 8 |low|, and 2^-20 where its own cosine and sine turn the high's
        const long double off    =
            (8.0L * low) +
            ((low < little) ? 0.0L : 0.00000095367431640625L);
        const long double cosine =
            d_internal_complex_abs_ldbl(cis.part[0].value.high);
        const long double sine   =
            d_internal_complex_abs_ldbl(cis.part[1].value.high);

        result.cosine = d_internal_coord_term_of_ldbl(
            cis.part[0], (cosine > 0.0L) ? (base + (off / cosine)) : 2.0L);
        result.sine   = d_internal_coord_term_of_ldbl(
            cis.part[1], (sine > 0.0L) ? (base + (off / sine)) : 2.0L);
    }

    return result;
}

// 1.2    Points
//------------------------------------------------------------------------------

// d_internal_coord_plane_parts_ldbl
//   *_x = _r cos _t and *_y = _r sin _t, both finite.
D_MATH_FN_KERNEL void
d_internal_coord_plane_parts_ldbl(
    struct dj_internal_coord_term_ldbl* _x,
    struct dj_internal_coord_term_ldbl* _y,
    long double                         _r,
    long double                         _t
)
{
    const struct dj_internal_coord_turn_ldbl t =
        d_internal_coord_turn_of_ldbl(d_internal_complex_part_exact_ldbl(_t));
    const struct dj_internal_coord_term_ldbl r =
        d_internal_coord_exact_ldbl(_r);

    *_x = d_internal_coord_product_ldbl(r, t.cosine);
    *_y = d_internal_coord_product_ldbl(r, t.sine);

    return;
}

// d_internal_coord_space_parts_ldbl
//   _out = (r sin theta cos phi, r sin theta sin phi, r cos theta) of _p, each
// part finite.
D_MATH_FN_KERNEL void
d_internal_coord_space_parts_ldbl(
    struct dj_internal_coord_term_ldbl* _out,
    const long double*                  _p
)
{
    const struct dj_internal_coord_turn_ldbl phi =
        d_internal_coord_turn_of_ldbl(
            d_internal_complex_part_exact_ldbl(_p[2]));
    struct dj_internal_coord_term_ldbl rho =
        { { { 0.0L, 0.0L }, 0 }, 0.0L };

    d_internal_coord_plane_parts_ldbl(&_out[2], &rho, _p[0], _p[1]);
    _out[0] = d_internal_coord_product_ldbl(rho, phi.cosine);
    _out[1] = d_internal_coord_product_ldbl(rho, phi.sine);

    return;
}

// d_internal_coord_across_ldbl
//   1 / (_r sin _t), neither 0 and both finite.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_across_ldbl(
    long double _r,
    long double _t
)
{
    return d_internal_coord_inverse_ldbl(d_internal_coord_product_ldbl(
        d_internal_coord_exact_ldbl(_r),
        d_internal_coord_turn_of_ldbl(
            d_internal_complex_part_exact_ldbl(_t)).sine));
}

// d_internal_coord_element_ldbl
//   _r^2 sin _t, both finite.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_element_ldbl(
    long double _r,
    long double _t
)
{
    return d_internal_coord_product_ldbl(
        d_internal_coord_square_ldbl(d_internal_coord_exact_ldbl(_r)),
        d_internal_coord_turn_of_ldbl(
            d_internal_complex_part_exact_ldbl(_t)).sine);
}

// d_internal_coord_squares_ldbl
//   the sum of the squares of _v's first _n parts, each finite.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_squares_ldbl(
    const long double* _v,
    int                _n
)
{
    struct dj_internal_coord_term_ldbl sum = d_internal_coord_square_ldbl(
        d_internal_coord_exact_ldbl(_v[0]));
    int i = 0;

    for (i = 1; i < _n; ++i)
    {
        sum = d_internal_coord_sum_ldbl(
            sum, d_internal_coord_square_ldbl(
                     d_internal_coord_exact_ldbl(_v[i])));
    }

    return sum;
}

// d_internal_coord_norm_ldbl
//   sqrt(x^2 + y^2 + z^2) of _v, each part finite.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_norm_ldbl(
    const long double* _v
)
{
    return d_internal_coord_root_ldbl(d_internal_coord_squares_ldbl(_v, 3));
}

// d_internal_coord_polar_angle_ldbl
//   atan2(sqrt(x^2 + y^2), z) of _v, each part finite and not all 0: the angle
// from +z.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_polar_angle_ldbl(
    const long double* _v
)
{
    const struct dj_internal_coord_term_ldbl rho = d_internal_coord_root_ldbl(
        d_internal_coord_squares_ldbl(_v, 2));

    return d_internal_coord_term_of_ldbl(
        d_internal_complex_arg_of_ldbl(
            d_internal_complex_part_scaled_ldbl(_v[2]), rho.part, false),
        d_internal_math_spare_ldbl());
}

// d_internal_coord_canonical_ldbl
//   _t, or -_t where _back, and _halves half turns, less whole turns, in [0, 2
// pi): _t's nearest whole number of quarter turns and what it leaves, exact
// however large _t is (elementary.h's reduction, its section 1.3).
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_canonical_ldbl(
    long double _t,
    bool        _back,
    int         _halves
)
{
    const struct dj_internal_math_reduced_ldbl t =
        d_internal_math_reduce_ldbl(_t);
    const struct dj_internal_math_pair_ldbl r =
        d_internal_math_pair_of_ldbl(_back ? -t.r : t.r,
                                     _back ? -t.r_lo : t.r_lo);
    int quarters = ((_back ? (4 - t.quadrant) : t.quadrant) +
                    (2 * _halves)) % 4;

    // below a whole number of turns: one turn up
    if ( (quarters == 0) &&
         (r.high < 0.0L) )
    {
        quarters = 4;
    }

    if (quarters == 0)
    {
        return d_internal_coord_term_of_ldbl(
            d_internal_complex_part_of_ldbl(r, 0),
            d_internal_math_spare_ldbl());
    }

    return d_internal_coord_term_of_ldbl(
        d_internal_complex_part_of_ldbl(
            d_internal_math_pair_sum_ldbl(
                d_internal_complex_quarter_turns_ldbl(quarters), r), 0),
        d_internal_math_spare_ldbl());
}

// 1.3    Distances
//------------------------------------------------------------------------------
// Of two radii r and s of one sign and the angle g between their directions,
// d^2 = (r - s)^2 + 4 r s sin^2(g / 2), and of opposite signs (|r| - |s|)^2 +
// 4 |r| |s| cos^2(g / 2): no term is negative. sin^2(g / 2), h, and cos^2(g /
// 2) are, in a plane, those of half the angles' difference; and on a sphere,
// with p = sin a sin b, a and b the polar angles and f the other angles'
// difference, h = sin^2((a - b) / 2) + p sin^2(f / 2) and 1 - h = cos^2((a + b)
// / 2) + p cos^2(f / 2), or where p is negative sin^2((a + b) / 2) - p cos^2(f
// / 2) and cos^2((a - b) / 2) - p sin^2(f / 2): no term is negative either.

// d_internal_coord_haversine_ldbl
//   sin^2(g / 2), or cos^2(g / 2) where _other, g the angle between the
// directions _a and _b, (theta, phi) each, each part finite (above).
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_haversine_ldbl(
    const long double* _a,
    const long double* _b,
    bool               _other
)
{
    const struct dj_internal_coord_term_ldbl p = d_internal_coord_product_ldbl(
        d_internal_coord_turn_of_ldbl(
            d_internal_complex_part_exact_ldbl(_a[0])).sine,
        d_internal_coord_turn_of_ldbl(
            d_internal_complex_part_exact_ldbl(_b[0])).sine);
    const bool opposite = (p.part.value.high < 0.0L);
    // the difference for sin^2 of points on one side, and for cos^2 of others
    const bool less     = (_other == opposite);
    const struct dj_internal_coord_turn_ldbl along =
        d_internal_coord_turn_of_ldbl(
            d_internal_coord_half_sum_ldbl(_a[0], less ? -_b[0] : _b[0]));
    const struct dj_internal_coord_turn_ldbl across =
        d_internal_coord_turn_of_ldbl(
            d_internal_coord_half_sum_ldbl(_a[1], -_b[1]));

    return d_internal_coord_sum_ldbl(
        d_internal_coord_square_ldbl(_other ? along.cosine : along.sine),
        d_internal_coord_product_ldbl(
            d_internal_coord_size_ldbl(p),
            d_internal_coord_square_ldbl(less ? across.sine
                                              : across.cosine)));
}

// d_internal_coord_chord_ldbl
//   sqrt((|_r| - |_s|)^2 + 4 |_r| |_s| _w + (_z - _y)^2), each finite and _w as
// above.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_chord_ldbl(
    long double                        _r,
    long double                        _s,
    struct dj_internal_coord_term_ldbl _w,
    long double                        _z,
    long double                        _y
)
{
    const long double r = d_internal_complex_abs_ldbl(_r);
    const long double s = d_internal_complex_abs_ldbl(_s);
    // twice the halves of the differences, exact
    struct dj_internal_coord_term_ldbl radii = d_internal_coord_term_of_ldbl(
        d_internal_coord_half_sum_ldbl(r, -s), 0.0L);
    struct dj_internal_coord_term_ldbl rise  = d_internal_coord_term_of_ldbl(
        d_internal_coord_half_sum_ldbl(_z, -_y), 0.0L);
    struct dj_internal_coord_term_ldbl turn  = d_internal_coord_product_ldbl(
        d_internal_coord_product_ldbl(d_internal_coord_exact_ldbl(r),
                                      d_internal_coord_exact_ldbl(s)), _w);

    radii.part.exponent = radii.part.exponent + 1;
    rise.part.exponent  = rise.part.exponent + 1;
    turn.part.exponent  = turn.part.exponent + 2;

    return d_internal_coord_root_ldbl(d_internal_coord_sum_ldbl(
        d_internal_coord_sum_ldbl(d_internal_coord_square_ldbl(radii), turn),
        d_internal_coord_square_ldbl(rise)));
}

// d_internal_coord_flat_ldbl
//   the distance between (_a[0], _a[1], _a[2]) and _b, cylindrical, each part
// finite; polar where both heights are 0.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_flat_ldbl(
    const long double* _a,
    const long double* _b
)
{
    const struct dj_internal_coord_turn_ldbl half =
        d_internal_coord_turn_of_ldbl(
            d_internal_coord_half_sum_ldbl(_a[1], -_b[1]));
    const bool one = ((_a[0] < 0.0L) == (_b[0] < 0.0L));

    return d_internal_coord_chord_ldbl(
        _a[0], _b[0],
        d_internal_coord_square_ldbl(one ? half.sine : half.cosine), _a[2],
        _b[2]);
}

// d_internal_coord_round_ldbl
//   the distance between _a and _b, spherical, each part finite.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_round_ldbl(
    const long double* _a,
    const long double* _b
)
{
    const bool one = ((_a[0] < 0.0L) == (_b[0] < 0.0L));

    return d_internal_coord_chord_ldbl(
        _a[0], _b[0],
        d_internal_coord_haversine_ldbl(_a + 1, _b + 1, (!one)), 0.0L, 0.0L);
}

// d_internal_coord_between_ldbl
//   the angle between the directions _a and _b, (theta, phi) each, each part
// finite: 2 atan2(sqrt h, sqrt(1 - h)), the lesser of h and 1 - h by its own
// two terms, so that it is as good near pi as near 0; of one phi and two theta
// no more than 3 apart, their difference, exactly.
D_MATH_FN_KERNEL struct dj_internal_coord_term_ldbl
d_internal_coord_between_ldbl(
    const long double* _a,
    const long double* _b
)
{
    // half the difference of the polar angles
    struct dj_internal_complex_part_ldbl along =
        d_internal_coord_half_sum_ldbl(_a[0], -_b[0]);

    if ( (_a[1] == _b[1])                                              &&
         (along.exponent < 0)                                          &&
         (d_internal_complex_abs_ldbl(along.value.high) <= 3.0L) )
    {
        along.exponent = 0;

        return d_internal_coord_size_ldbl(
            d_internal_coord_term_of_ldbl(along, 0.0L));
    }

    {
        struct dj_internal_coord_term_ldbl s =
            d_internal_coord_haversine_ldbl(_a, _b, false);
        struct dj_internal_coord_term_ldbl c = s;

        if (d_internal_complex_scale_ldbl(s.part.value.high,
                                          s.part.exponent) <= 0.5L)
        {
            c = d_internal_coord_rest_ldbl(s);
        }
        else
        {
            c = d_internal_coord_haversine_ldbl(_a, _b, true);
            s = d_internal_coord_rest_ldbl(c);
        }

        s = d_internal_coord_term_of_ldbl(
            d_internal_complex_arg_of_ldbl(
                d_internal_coord_root_ldbl(c).part,
                d_internal_coord_root_ldbl(s).part, false),
            d_internal_coord_spares_ldbl(s.spare, c.spare));
        s.part.exponent = s.part.exponent + 1;

        return s;
    }
}
"""
